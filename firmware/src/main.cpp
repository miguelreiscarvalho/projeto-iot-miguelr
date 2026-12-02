#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <math.h>

// Apenas as credenciais continuam em um arquivo local, ignorado pelo Git.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

// 1. CONFIGURACOES: pinos, intervalos e limites de ocupacao.
// Identificador usado nos topicos e nas mensagens MQTT.
constexpr char ALUNO[] = "miguelr";
constexpr uint8_t TRIG = 18;  // GPIO18 no ESP32 DEVKIT V1
constexpr uint8_t ECHO = 19;  // GPIO19, SOMENTE depois do divisor de tensao
constexpr uint32_t MEDICAO_MS = 500;
constexpr uint32_t ENTRE_DISPAROS_US = 65000;
constexpr uint32_t ECO_TIMEOUT_US = 25000;
constexpr uint32_t PUBLICACAO_MS = 10000;
constexpr uint32_t WIFI_RETRY_MS = 15000;
constexpr uint32_t MQTT_RETRY_MS = 5000;
constexpr uint16_t MQTT_PORT = 1883;
// Hipoteses para desenvolver a logica; precisam de calibracao na montagem final.
constexpr float OCUPAR_CM = 30.0f;
constexpr float LIBERAR_CM = 40.0f;
constexpr uint8_t CONFIRMACOES = 3;
static_assert(OCUPAR_CM < LIBERAR_CM, "Histerese exige dois limiares ordenados");
static_assert(4 * ENTRE_DISPAROS_US + ECO_TIMEOUT_US < MEDICAO_MS * 1000,
              "As cinco tentativas precisam caber na janela");

// 2. MEDIDA: resultado de uma janela de cinco leituras.
struct Medida {
  bool valida = false;
  float cm = 0;
  uint32_t instanteMs = 0;
};

// 3. FUNCOES AUXILIARES: tempo, distancia e mediana.
// Subtracao sem sinal continua funcionando quando millis()/micros() transbordam.
bool decorreu(uint32_t agora, uint32_t antes, uint32_t intervalo) {
  return uint32_t(agora - antes) >= intervalo;
}

// Medida valida se for finita e estiver dentro do alcance do sensor.
bool distanciaValida(float cm) {
  return isfinite(cm) && cm >= 2.0f && cm <= 400.0f;
}

// Calcula a mediana de cinco valores validos; retorna false se algum for invalido.
bool mediana5(const float* valores, size_t n, float& resultado) {
  if (n != 5) return false;
  float copia[5];
  for (size_t i = 0; i < 5; ++i) {
    if (!distanciaValida(valores[i])) return false;
    copia[i] = valores[i];
  }
  for (size_t i = 1; i < 5; ++i) {
    float v = copia[i]; size_t j = i;
    while (j > 0 && copia[j - 1] > v) { copia[j] = copia[j - 1]; --j; }
    copia[j] = v;
  }
  resultado = copia[2];
  return true;
}

// 4. OCUPACAO: histerese e confirmacoes consecutivas.
bool ocupacaoConhecida = false;
int8_t estadoOcupacao = 0, candidatoOcupacao = -1;
uint8_t contagemOcupacao = 0;


// Atualiza o estado de ocupacao com base na mediana da distancia.
// Retorna true se houve mudanca de estado; false caso contrario.
// Se a mediana estiver dentro da banda de histerese, o estado nao muda.
bool atualizarOcupacao(bool valida, float cm) {
  if (!valida || !distanciaValida(cm)) { contagemOcupacao = 0; candidatoOcupacao = -1; return false; }
  int8_t alvo = cm <= OCUPAR_CM ? 1 : (cm >= LIBERAR_CM ? 0 : -1);
  // Dentro da banda mantem estado; interrompe confirmacoes consecutivas.
  if (alvo < 0 || (ocupacaoConhecida && alvo == estadoOcupacao)) {
    contagemOcupacao = 0; candidatoOcupacao = -1; return false;
  }
  if (alvo != candidatoOcupacao) { candidatoOcupacao = alvo; contagemOcupacao = 0; }
  if (++contagemOcupacao < CONFIRMACOES) return false;
  estadoOcupacao = alvo; ocupacaoConhecida = true; contagemOcupacao = 0; candidatoOcupacao = -1;
  return true;
}

// 5. SENSOR: disparo e leitura do ECHO sem bloquear o loop.
enum FaseSensor { INTERVALO, TRIGGER, ESPERANDO_ECO };
FaseSensor faseSensor = INTERVALO;
uint32_t janelaMs = 0, disparoUs = 0;
bool janelaAtiva = false, medidaPronta = false;
uint8_t tentativas = 0, leiturasValidas = 0;
float valores[5] = {};
Medida resultadoSensor;

// Declaracoes para funcoes chamadas antes de sua definicao neste arquivo.
void concluirTentativa(bool valida, float cm);
void concluirJanela();

portMUX_TYPE ecoMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool armado = false, subiu = false, terminou = false;
volatile uint32_t subidaUs = 0, larguraUs = 0;
void IRAM_ATTR ecoMudou() {
  portENTER_CRITICAL_ISR(&ecoMux);
  if (armado) {
    const uint32_t agora = micros();
    if (digitalRead(ECHO)) {
      if (!subiu) { subidaUs = agora; subiu = true; }
    } else if (subiu) {
      larguraUs = agora - subidaUs; terminou = true; armado = false;
    }
  }
  portEXIT_CRITICAL_ISR(&ecoMux);
}

void iniciarSensor() {
  janelaMs = millis() - MEDICAO_MS;
  pinMode(TRIG, OUTPUT); digitalWrite(TRIG, LOW);
  pinMode(ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(ECHO), ecoMudou, CHANGE);
}

void disparar(uint32_t agoraUs) {
  disparoUs = agoraUs;
  // Se ECHO ja esta alto, rejeita a tentativa em vez de medir pulso velho.
  if (digitalRead(ECHO)) { concluirTentativa(false, 0); return; }
  faseSensor = TRIGGER;
  digitalWrite(TRIG, HIGH);
}

void concluirTentativa(bool valida, float cm) {
  if (valida && distanciaValida(cm)) valores[leiturasValidas++] = cm;
  ++tentativas;
  faseSensor = INTERVALO;
  if (tentativas == 5) concluirJanela();
}

void concluirJanela() {
  portENTER_CRITICAL(&ecoMux); armado = false; portEXIT_CRITICAL(&ecoMux);
  digitalWrite(TRIG, LOW);
  resultadoSensor.valida = mediana5(valores, leiturasValidas, resultadoSensor.cm);
  resultadoSensor.instanteMs = millis();
  medidaPronta = true; janelaAtiva = false; faseSensor = INTERVALO;
}

void atualizarSensor() {
  const uint32_t agoraMs = millis(), agoraUs = micros();
  if (janelaAtiva && decorreu(agoraMs, janelaMs, MEDICAO_MS)) {
    // Janela estourou: nunca reutiliza mediana parcial ou atrasada.
    leiturasValidas = 0; concluirJanela(); return;
  }
  if (!janelaAtiva && decorreu(agoraMs, janelaMs, MEDICAO_MS)) {
    janelaMs = agoraMs; janelaAtiva = true; tentativas = leiturasValidas = 0;
    disparar(agoraUs); return;
  }
  if (!janelaAtiva) return;
  if (faseSensor == TRIGGER && decorreu(agoraUs, disparoUs, 10)) {
    portENTER_CRITICAL(&ecoMux);
    subiu = terminou = false; armado = true;
    portEXIT_CRITICAL(&ecoMux);
    digitalWrite(TRIG, LOW); faseSensor = ESPERANDO_ECO;
  }
  if (faseSensor == ESPERANDO_ECO) {
    portENTER_CRITICAL(&ecoMux);
    const bool completo = terminou;
    const uint32_t largura = larguraUs;
    if (completo || decorreu(agoraUs, disparoUs, ECO_TIMEOUT_US)) armado = false;
    portEXIT_CRITICAL(&ecoMux);
    if (completo) {
      // d = v*t/2; 343 m/s = 0.0343 cm/us.
      concluirTentativa(largura <= ECO_TIMEOUT_US, largura * 0.0343f / 2.0f);
    } else if (decorreu(agoraUs, disparoUs, ECO_TIMEOUT_US)) {
      concluirTentativa(false, 0);
    }
  }
  if (janelaAtiva && faseSensor == INTERVALO &&
      decorreu(agoraUs, disparoUs, ENTRE_DISPAROS_US)) disparar(agoraUs);
}

bool retirarMedida(Medida& medida) {
  if (!medidaPronta) return false;
  medida = resultadoSensor; medidaPronta = false; return true;
}

// 6. REDE: Wi-Fi, MQTT (PubSubClient) e publicacao de mensagens.
// O PubSubClient e sincrono: connect() espera a resposta do broker. Por isso a
// conexao so e tentada a cada MQTT_RETRY_MS. Se o broker recusar (porta fechada,
// senha errada), a falha e rapida; se a VM estiver inacessivel, o loop pode
// ficar alguns segundos parado nessa tentativa e as janelas do sensor desse
// periodo sao descartadas.
WiFiClient wifiCliente;
PubSubClient mqtt(wifiCliente);
char dispositivo[64], usuario[64], dados[96], status[96];
IPAddress endereco;
bool habilitada = false, mqttEstavaConectado = false;
bool reconectou = false, statusPendente = false;
uint32_t ultimoWifi = 0, ultimoMqtt = 0, ultimoStatus = 0;

void iniciarRede() {
  // Sem identificadores arbitrarios em topicos/JSON e sem truncamentos silenciosos.
  const size_t tamanho = strlen(ALUNO);
  bool idValido = tamanho > 0 && tamanho <= 40;
  for (size_t i = 0; i < tamanho; ++i)
    idValido &= (ALUNO[i] >= 'a' && ALUNO[i] <= 'z') ||
                (ALUNO[i] >= '0' && ALUNO[i] <= '9');
  habilitada = REDE_CONFIGURADA && idValido && endereco.fromString(MQTT_IPV4);
  if (!habilitada) { Serial.println(F("Rede desabilitada: conferir configuracao local.")); return; }
  // Padrao do projeto: client ID esp32-<id> e usuario no broker esp-<id>.
  snprintf(dispositivo, sizeof(dispositivo), "esp32-%s", ALUNO);
  snprintf(usuario, sizeof(usuario), "esp-%s", ALUNO);
  snprintf(dados, sizeof(dados), "inatel/%s/dados", ALUNO);
  snprintf(status, sizeof(status), "inatel/%s/status", ALUNO);
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
  mqtt.setServer(endereco, MQTT_PORT);
  mqtt.setKeepAlive(15);       // o broker declara o ESP perdido apos ~1,5 x 15 s
  mqtt.setSocketTimeout(2);    // espera maxima pela resposta do broker, em segundos
  mqtt.setBufferSize(256);     // cabe o JSON e o topico
  ultimoWifi = millis() - WIFI_RETRY_MS;
  ultimoMqtt = millis() - MQTT_RETRY_MS;
}

// Uma tentativa de conexao MQTT, ja com o Last Will "offline" retido.
bool conectarMqtt() {
  Serial.println(F("Tentando MQTT..."));
  const bool ok = mqtt.connect(dispositivo, usuario, MQTT_PASSWORD,
                               status, 0, true, "offline", true);
  if (!ok) Serial.printf("MQTT falhou (estado %d); nova tentativa em %lu s.\n",
                         mqtt.state(), (unsigned long)(MQTT_RETRY_MS / 1000));
  return ok;
}

void atualizarRede() {
  if (!habilitada) return;
  const uint32_t agora = millis();
  if (WiFi.status() != WL_CONNECTED) {
    if (mqttEstavaConectado) {
      // Fecha so o socket. mqtt.disconnect() mandaria DISCONNECT ao broker,
      // que entenderia uma saida normal e NAO publicaria o Last Will.
      wifiCliente.stop(); mqttEstavaConectado = false;
      Serial.println(F("Wi-Fi caiu; MQTT interrompido."));
    }
    if (decorreu(agora, ultimoWifi, WIFI_RETRY_MS)) {
      ultimoWifi = agora; WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      Serial.println(F("Tentando Wi-Fi (sem exibir credenciais)."));
    }
    return;
  }
  if (mqtt.connected()) {
    mqtt.loop();  // mantem o keep-alive e processa respostas do broker
  } else {
    if (mqttEstavaConectado) {
      mqttEstavaConectado = false; ultimoMqtt = agora;
      Serial.println(F("MQTT desconectado; nova tentativa agendada."));
    }
    if (decorreu(agora, ultimoMqtt, MQTT_RETRY_MS)) {
      ultimoMqtt = agora;
      if (conectarMqtt()) {
        mqttEstavaConectado = true; reconectou = true;
        statusPendente = true; ultimoStatus = agora - 1000;
        Serial.println(F("MQTT conectado."));
      }
    }
  }
  if (mqtt.connected() && statusPendente && decorreu(agora, ultimoStatus, 1000)) {
    ultimoStatus = agora;
    if (mqtt.publish(status, "online", true)) statusPendente = false;
  }
}

bool redeConectada() { return habilitada && mqtt.connected(); }
bool retirarReconexao() { bool valor = reconectou; reconectou = false; return valor; }

bool publicarDados(float cm, int ocupado) {
  if (!redeConectada() || !distanciaValida(cm) || (ocupado != 0 && ocupado != 1)) return false;
  StaticJsonDocument<256> doc;
  doc["dispositivo"] = dispositivo; doc["projeto"] = "ocupacao";
  JsonObject leituras = doc.createNestedObject("leituras");
  leituras["distancia_cm"] = roundf(cm * 10.0f) / 10.0f;
  leituras["ocupado"] = ocupado;
  char payload[200];
  if (doc.overflowed() || measureJson(doc) >= sizeof(payload)) return false;
  size_t n = serializeJson(doc, payload, sizeof(payload));
  // QoS 0, sem retencao. true = enviado pelo socket; nao ha confirmacao do broker.
  return mqtt.publish(dados, reinterpret_cast<const uint8_t*>(payload), n, false);
}

// 7. PROGRAMA PRINCIPAL: inicializacao e repeticao das tarefas.
Medida ultima;
bool publicarPendente = false, jaTentou = false;
uint32_t ultimaPublicacao = 0, ultimaTentativa = 0;

void setup() {
  Serial.begin(115200);
  Serial.println(F("Monitor de ocupacao: sensor HC-SR04."));
  iniciarSensor();
  iniciarRede();
}

void loop() {
  atualizarSensor();
  Medida nova;
  if (retirarMedida(nova)) {
    ultima = nova;
    const bool mudou = atualizarOcupacao(nova.valida, nova.cm);
    if (mudou) { publicarPendente = true; jaTentou = false; }
    if (!nova.valida) Serial.println(F("Janela invalida: telemetria suspensa."));
    else Serial.printf("Mediana: %.1f cm | estado: %s\n", nova.cm,
      !ocupacaoConhecida ? "INDEFINIDO" : (estadoOcupacao ? "OCUPADO" : "LIVRE"));
  }
  atualizarRede();
  if (retirarReconexao()) { publicarPendente = true; jaTentou = false; }
  const uint32_t agora = millis();
  const bool recente = ultima.valida && !decorreu(agora, ultima.instanteMs, MEDICAO_MS);
  if (recente && ocupacaoConhecida && redeConectada() &&
      (publicarPendente || decorreu(agora, ultimaPublicacao, PUBLICACAO_MS)) &&
      (!jaTentou || decorreu(agora, ultimaTentativa, 1000))) {
    jaTentou = true; ultimaTentativa = agora;
    if (publicarDados(ultima.cm, estadoOcupacao)) {
      ultimaPublicacao = agora; publicarPendente = false;
      Serial.println(F("Telemetria enviada (QoS 0)."));
    }
  }
  // Devolve tempo ao core Wi-Fi; nao espera eco, conexao ou proxima medicao.
  yield();
}
