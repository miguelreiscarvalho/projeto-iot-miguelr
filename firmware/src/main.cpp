#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// Credenciais ficam em secrets.h.
// Sem esse arquivo, é usado o secrets.example.h, que nao conecta a nada.
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

// =====================================================================
// 1. CONFIGURACOES
// =====================================================================
const char* ALUNO = "miguelr";   // usado nos topicos, no client ID e no usuario

// Um HC-SR04 por vaga. Posicao 0 = vaga 1, posicao 1 = vaga 2, posicao 2 = vaga 3.
const int NUM_VAGAS = 3;
const int PINO_TRIG[NUM_VAGAS] = {18, 21, 15};
const int PINO_ECHO[NUM_VAGAS] = {19, 22, 23};   // ECHO SEMPRE passando pelo divisor!

// Medicao: os 3 sensores disparam em rodizio, um a cada 33 ms.
// 3 sensores x 5 leituras x 33 ms = cerca de 500 ms por medida completa.
// Cada sensor dispara de novo so depois de ~100 ms (proximo do valor passado no datasheet de 60 ms).
const int LEITURAS_POR_MEDIDA = 5;
const int INTERVALO_DISPARO_MS = 33;
const int TIMEOUT_ECO_US = 25000;   // sem eco em 25 ms (~4 m): leitura invalida

// Ocupacao com histerese: ocupa com <= 30 cm, libera com >= 40 cm.
// Entre 30 e 40 cm o estado nao muda. Limiares ainda nao calibrados na instalacao.
const float OCUPAR_CM = 30;
const float LIBERAR_CM = 40;
const int CONFIRMACOES = 3;          // medidas seguidas para trocar de estado

// Rede
const int PUBLICACAO_MS = 10000;     // publica a cada 10 s (e na hora, se mudar)
const int WIFI_TENTATIVA_MS = 15000;
const int MQTT_TENTATIVA_MS = 5000;
const int MQTT_PORTA = 1883;

// =====================================================================
// 2. SENSOR: uma leitura e a mediana
// =====================================================================

// Dispara um sensor e mede o eco. Retorna a distancia em cm, ou -1 se invalida.
float medirDistancia(int vaga) {
  digitalWrite(PINO_TRIG[vaga], LOW);
  delayMicroseconds(2);
  digitalWrite(PINO_TRIG[vaga], HIGH);    // pulso de 10 us inicia a medicao
  delayMicroseconds(10);
  digitalWrite(PINO_TRIG[vaga], LOW);

  // pulseIn devolve a duracao do pulso do ECHO em us, ou 0 se nao houve eco.
  long duracao = pulseIn(PINO_ECHO[vaga], HIGH, TIMEOUT_ECO_US);
  if (duracao == 0) return -1;

  // Som a 343 m/s = 0,0343 cm por us. Divide por 2 porque o som vai e volta.
  float cm = duracao * 0.0343 / 2;
  if (cm < 2 || cm > 400) return -1;      // fora da faixa do sensor
  return cm;
}

// Mediana de 5 leituras. Se alguma for invalida (-1), a medida inteira e invalida.
float calcularMediana(float valores[]) {
  float ordenados[LEITURAS_POR_MEDIDA];
  for (int i = 0; i < LEITURAS_POR_MEDIDA; i++) {
    if (valores[i] < 0) return -1;
    ordenados[i] = valores[i];
  }
  // Ordena do menor para o maior (bubble sort; para 5 numeros e suficiente).
  for (int i = 0; i < LEITURAS_POR_MEDIDA - 1; i++) {
    for (int j = 0; j < LEITURAS_POR_MEDIDA - 1 - i; j++) {
      if (ordenados[j] > ordenados[j + 1]) {
        float troca = ordenados[j];
        ordenados[j] = ordenados[j + 1];
        ordenados[j + 1] = troca;
      }
    }
  }
  return ordenados[LEITURAS_POR_MEDIDA / 2];   // o valor do meio
}

// =====================================================================
// 3. OCUPACAO: histerese e confirmacoes, separadas por vaga
// =====================================================================
float distancia[NUM_VAGAS];   // ultima mediana de cada vaga (-1 = invalida)
int estado[NUM_VAGAS];        // 1 = ocupado, 0 = livre, -1 = ainda desconhecido
int candidato[NUM_VAGAS];     // estado que esta sendo confirmado (-1 = nenhum)
int contagem[NUM_VAGAS];      // quantas medidas seguidas confirmam o candidato

// Atualiza o estado de uma vaga. Retorna true quando o estado muda.
bool atualizarOcupacao(int vaga, float cm) {
  int alvo = -1;                              // -1: invalida ou dentro da banda
  if (cm >= 0 && cm <= OCUPAR_CM) alvo = 1;
  if (cm >= LIBERAR_CM) alvo = 0;

  // Nada novo a confirmar: medida invalida, dentro da banda ou igual ao estado atual.
  // A sequencia de confirmacoes recomeca do zero.
  if (alvo == -1 || alvo == estado[vaga]) {
    candidato[vaga] = -1;
    contagem[vaga] = 0;
    return false;
  }

  if (alvo != candidato[vaga]) {              // comecou a apontar outro estado
    candidato[vaga] = alvo;
    contagem[vaga] = 0;
  }
  contagem[vaga]++;
  if (contagem[vaga] < CONFIRMACOES) return false;

  estado[vaga] = alvo;                        // confirmado
  candidato[vaga] = -1;
  contagem[vaga] = 0;
  return true;
}

// =====================================================================
// 4. REDE: Wi-Fi, MQTT (PubSubClient) e publicacao
// =====================================================================
WiFiClient wifiCliente;
PubSubClient mqtt(wifiCliente);
String dispositivo, usuario, topicoDados, topicoStatus;
unsigned long ultimaTentativaWifi = 0;    // millis() devolve unsigned long
unsigned long ultimaTentativaMqtt = 0;

void iniciarRede() {
  dispositivo = String("esp32-") + ALUNO;               // client ID
  usuario = String("esp-") + ALUNO;                     // usuario no broker
  topicoDados = String("inatel/") + ALUNO + "/dados";
  topicoStatus = String("inatel/") + ALUNO + "/status";

  // Verifica se o secrets.h foi preenchido. Se nao, nao tenta conectar a nada.
  if (!REDE_CONFIGURADA) {
    Serial.println("Rede desabilitada: preencha o secrets.h.");
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  // Converte o texto do IP (MQTT_IPV4) em IPAddress. Usar o IP direto, e nao
  // um nome, evita consulta DNS, que pode travar o ESP32 por alguns segundos.
  IPAddress ipBroker;
  ipBroker.fromString(MQTT_IPV4);
  mqtt.setServer(ipBroker, MQTT_PORTA);
  mqtt.setKeepAlive(15);      // sem sinal por ~22 s, o broker publica o Last Will
  mqtt.setSocketTimeout(2);   // espera no maximo 2 s pela resposta do broker
  mqtt.setBufferSize(512);    // cabe o JSON com as 3 vagas
}

// Cuida do Wi-Fi e do MQTT. Retorna true no momento em que o MQTT conecta.
bool atualizarRede() {
  if (!REDE_CONFIGURADA) return false;
  unsigned long agora = millis();

  // Reconecta Wi-Fi se cair. Nao precisa chamar WiFi.begin() a cada loop.
  if (WiFi.status() != WL_CONNECTED) {
    // Tenta de novo so a cada 15 s; enquanto isso, nao faz nada.
    if (agora - ultimaTentativaWifi >= WIFI_TENTATIVA_MS) {
      ultimaTentativaWifi = agora;
      Serial.println("Wi-Fi fora; tentando reconectar.");
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
    return false;
  }

  // Wi-Fi conectado. Se o MQTT tambem esta, so mantem a conexao viva.
  if (mqtt.connected()) {
    mqtt.loop();              // mantem a conexao viva (keep-alive)
    return false;
  }

  // MQTT desconectado: tenta de novo, no maximo a cada 5 s.
  if (agora - ultimaTentativaMqtt < MQTT_TENTATIVA_MS) return false;
  ultimaTentativaMqtt = agora;
  Serial.println("Tentando MQTT...");

  // Conecta ja registrando o Last Will: se o ESP sumir sem avisar,
  // o broker publica "offline" (retido) no topico de status.
  bool ok = mqtt.connect(dispositivo.c_str(), usuario.c_str(), MQTT_PASSWORD,
                         topicoStatus.c_str(), 0, true, "offline");
  if (!ok) {
    Serial.print("MQTT falhou, estado ");
    Serial.println(mqtt.state());
    return false;
  }
  mqtt.publish(topicoStatus.c_str(), "online", true);   // retido
  Serial.println("MQTT conectado.");
  return true;
}

// Monta o JSON com as vagas validas e publica. Retorna true se enviou.
bool publicarDados() {
  StaticJsonDocument<384> doc;
  doc["dispositivo"] = dispositivo;
  doc["projeto"] = "ocupacao";
  JsonObject leituras = doc.createNestedObject("leituras");

  int vagasNoJson = 0;
  for (int v = 0; v < NUM_VAGAS; v++) {

    // Nunca publica distancia invalida nem estado ainda desconhecido.
    if (distancia[v] < 0 || estado[v] == -1) continue;
    String chaveDistancia = "distancia_cm_" + String(v + 1);   // ex.: distancia_cm_1
    String chaveOcupado = "ocupado_" + String(v + 1);           // ex.: ocupado_1

    // Arredonda para 1 casa decimal.
    leituras[chaveDistancia] = round(distancia[v] * 10.0) / 10.0;
    leituras[chaveOcupado] = estado[v];
    vagasNoJson++;
  }
  
  if (vagasNoJson == 0) return false;

  char payload[384];
  serializeJson(doc, payload);
  // QoS 0 e sem retencao. true so significa que saiu pelo socket.
  return mqtt.publish(topicoDados.c_str(), payload);
}

// =====================================================================
// 5. PROGRAMA PRINCIPAL
// =====================================================================
float leituras[NUM_VAGAS][LEITURAS_POR_MEDIDA];   // leituras da medida em andamento
int vagaDaVez = 0;          // qual sensor dispara agora
int leituraDaVez = 0;       // qual das 5 leituras esta sendo feita
unsigned long ultimoDisparo = 0;
unsigned long ultimaPublicacao = 0;
bool publicarJa = false;    // mudanca de estado ou reconexao: publica sem esperar 10 s

void mostrarNoSerial() {
  for (int v = 0; v < NUM_VAGAS; v++) {
    Serial.print("Vaga ");
    Serial.print(v + 1);
    Serial.print(": ");
    if (distancia[v] < 0) {
      Serial.print("invalida");
    } else {
      Serial.print(distancia[v], 1);
      Serial.print(" cm ");
      if (estado[v] == 1) Serial.print("OCUPADO");
      else if (estado[v] == 0) Serial.print("LIVRE");
      else Serial.print("INDEFINIDO");
    }
    if (v < NUM_VAGAS - 1) Serial.print(" | ");
  }
  Serial.println();
}

// Chamada quando as 5 leituras de cada sensor terminam (~a cada 500 ms).
void concluirMedida() {
  for (int v = 0; v < NUM_VAGAS; v++) {
    distancia[v] = calcularMediana(leituras[v]);
    if (atualizarOcupacao(v, distancia[v])) publicarJa = true;
  }
  mostrarNoSerial();

  bool horaDePublicar = millis() - ultimaPublicacao >= PUBLICACAO_MS;
  if (mqtt.connected() && (publicarJa || horaDePublicar)) {
    if (publicarDados()) {
      ultimaPublicacao = millis();
      publicarJa = false;
      Serial.println("Telemetria enviada (QoS 0).");
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("Monitor de ocupacao: 3 vagas com HC-SR04.");
  for (int v = 0; v < NUM_VAGAS; v++) {
    pinMode(PINO_TRIG[v], OUTPUT);
    digitalWrite(PINO_TRIG[v], LOW);
    pinMode(PINO_ECHO[v], INPUT);
    distancia[v] = -1;
    estado[v] = -1;
    candidato[v] = -1;
    contagem[v] = 0;
  }
  iniciarRede();
}

void loop() {
  if (millis() - ultimoDisparo >= INTERVALO_DISPARO_MS) {
    ultimoDisparo = millis();
    leituras[vagaDaVez][leituraDaVez] = medirDistancia(vagaDaVez);

    vagaDaVez++;                       // Realiza o rodizio dos sensores, um a cada 33 ms.
    if (vagaDaVez == NUM_VAGAS) {
      vagaDaVez = 0;
      leituraDaVez++;
    }
    if (leituraDaVez == LEITURAS_POR_MEDIDA) {
      leituraDaVez = 0;
      concluirMedida();
    }
  }

  if (atualizarRede()) publicarJa = true;   // acabou de conectar: publica logo
}
