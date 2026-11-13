#include <Arduino.h>
#include <WiFi.h>
#include <AsyncMqttClient.h>
#include <ArduinoJson.h>
#include "configuracao.h"
#include "logica.h"
#include "rede.h"
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

namespace {
AsyncMqttClient mqtt;
char dispositivo[64], usuario[64], dados[96], status[96];
IPAddress endereco;
bool habilitada = false, conectando = false, reconectou = false;
bool statusPendente = false;
// Callbacks AsyncTCP executam em outra tarefa. Apenas entregam o ultimo evento;
// temporizadores e estado de reconexao pertencem exclusivamente ao loop.
portMUX_TYPE eventoMux = portMUX_INITIALIZER_UNLOCKED;
int8_t eventoConexao = 0;
void registrarConexao(int8_t evento) {
  portENTER_CRITICAL(&eventoMux);
  eventoConexao = evento;
  portEXIT_CRITICAL(&eventoMux);
}
uint32_t ultimoWifi = 0, ultimoMqtt = 0, inicioMqtt = 0, ultimoStatus = 0;
}

void Rede::iniciar() {
  // Sem identificadores arbitrarios em topicos/JSON e sem truncamentos silenciosos.
  const size_t tamanho = strlen(Config::ALUNO);
  bool idValido = tamanho > 0 && tamanho <= 40;
  for (size_t i = 0; i < tamanho; ++i)
    idValido &= (Config::ALUNO[i] >= 'a' && Config::ALUNO[i] <= 'z') ||
                (Config::ALUNO[i] >= '0' && Config::ALUNO[i] <= '9');
  habilitada = REDE_CONFIGURADA && idValido && endereco.fromString(MQTT_IPV4);
  if (!habilitada) { Serial.println(F("Rede desabilitada: conferir configuracao local.")); return; }
  snprintf(dispositivo, sizeof(dispositivo), "esp32-%s", Config::ALUNO);
#if defined(MQTT_USERNAME)
  snprintf(usuario, sizeof(usuario), "%s", MQTT_USERNAME);
#else
  snprintf(usuario, sizeof(usuario), "esp-%s", Config::ALUNO);
#endif
  snprintf(dados, sizeof(dados), "inatel/%s/dados", Config::ALUNO);
  snprintf(status, sizeof(status), "inatel/%s/status", Config::ALUNO);
  WiFi.persistent(false); WiFi.mode(WIFI_STA); WiFi.setAutoReconnect(true);
  mqtt.setServer(endereco, Config::MQTT_PORT);
  mqtt.setClientId(dispositivo);
  mqtt.setCredentials(usuario, MQTT_PASSWORD);
  mqtt.setKeepAlive(15);
  mqtt.setCleanSession(true);
  mqtt.setWill(status, 0, true, "offline");
  mqtt.onConnect([](bool) { registrarConexao(1); });
  mqtt.onDisconnect([](AsyncMqttClientDisconnectReason) { registrarConexao(-1); });
  ultimoWifi = millis() - Config::WIFI_RETRY_MS;
  ultimoMqtt = millis() - Config::MQTT_RETRY_MS;
}

void Rede::atualizar() {
  if (!habilitada) return;
  const uint32_t agora = millis();
  portENTER_CRITICAL(&eventoMux);
  const int8_t evento = eventoConexao;
  eventoConexao = 0;
  portEXIT_CRITICAL(&eventoMux);
  if (evento != 0) {
    conectando = false;
    statusPendente = evento > 0;
    if (evento > 0) {
      reconectou = true; ultimoStatus = agora - 1000;
      Serial.println(F("MQTT conectado."));
    } else {
      ultimoMqtt = agora;
      Serial.println(F("MQTT desconectado; nova tentativa agendada."));
    }
  }
  if (WiFi.status() != WL_CONNECTED) {
    if (mqtt.connected() || conectando) mqtt.disconnect(true);
    if (Logica::decorreu(agora, ultimoWifi, Config::WIFI_RETRY_MS)) {
      ultimoWifi = agora; WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
      Serial.println(F("Tentando Wi-Fi (sem exibir credenciais)."));
    }
    return;
  }
  if (conectando && Logica::decorreu(agora, inicioMqtt, Config::MQTT_TIMEOUT_MS)) {
    mqtt.disconnect(true); conectando = false; ultimoMqtt = agora;
  }
  if (!mqtt.connected() && !conectando && Logica::decorreu(agora, ultimoMqtt, Config::MQTT_RETRY_MS)) {
    ultimoMqtt = inicioMqtt = agora; conectando = true; mqtt.connect();
  }
  if (mqtt.connected() && statusPendente && Logica::decorreu(agora, ultimoStatus, 1000)) {
    ultimoStatus = agora;
    if (mqtt.publish(status, 0, true, "online") != 0) statusPendente = false;
  }
}

bool Rede::conectada() { return habilitada && mqtt.connected(); }
bool Rede::retirarReconexao() { bool valor = reconectou; reconectou = false; return valor; }

bool Rede::publicar(float cm, int ocupado) {
  if (!conectada() || !Logica::distanciaValida(cm) || (ocupado != 0 && ocupado != 1)) return false;
  StaticJsonDocument<256> doc;
  doc["dispositivo"] = dispositivo; doc["projeto"] = "ocupacao";
  JsonObject leituras = doc.createNestedObject("leituras");
  leituras["distancia_cm"] = roundf(cm * 10.0f) / 10.0f;
  leituras["ocupado"] = ocupado;
  char payload[256];
  if (doc.overflowed() || measureJson(doc) >= sizeof(payload)) return false;
  size_t n = serializeJson(doc, payload, sizeof(payload));
  // QoS 0: aceito na fila local nao significa entrega confirmada pelo broker.
  return mqtt.publish(dados, 0, false, payload, n) != 0;
}
