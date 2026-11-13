#include <Arduino.h>
#include "configuracao.h"
#include "logica.h"
#include "sensor.h"
#include "rede.h"

namespace {
Sensor sensor;
Logica::Ocupacao ocupacao(Config::OCUPAR_CM, Config::LIBERAR_CM, Config::CONFIRMACOES);
Medida ultima;
bool publicarPendente = false, jaTentou = false;
uint32_t ultimaPublicacao = 0, ultimaTentativa = 0;
}

void setup() {
  Serial.begin(115200);
  Serial.println(SENSOR_SIMULADO ? F("MODO SIMULADO: dados sinteticos.") : F("MODO SENSOR: requer montagem e calibracao."));
  sensor.iniciar(); Rede::iniciar();
}

void loop() {
  sensor.atualizar();
  Medida nova;
  if (sensor.retirar(nova)) {
    ultima = nova;
    const bool mudou = ocupacao.atualizar(nova.valida, nova.cm);
    if (mudou) { publicarPendente = true; jaTentou = false; }
    if (!nova.valida) Serial.println(F("Janela invalida: telemetria suspensa."));
    else Serial.printf("Mediana: %.1f cm | estado: %s\n", nova.cm,
      !ocupacao.conhecido() ? "INDEFINIDO" : (ocupacao.estado() ? "OCUPADO" : "LIVRE"));
  }
  Rede::atualizar();
  if (Rede::retirarReconexao()) { publicarPendente = true; jaTentou = false; }
  const uint32_t agora = millis();
  const bool recente = ultima.valida && !Logica::decorreu(agora, ultima.instanteMs, Config::MEDICAO_MS);
  if (recente && ocupacao.conhecido() && Rede::conectada() &&
      (publicarPendente || Logica::decorreu(agora, ultimaPublicacao, Config::PUBLICACAO_MS)) &&
      (!jaTentou || Logica::decorreu(agora, ultimaTentativa, 1000))) {
    jaTentou = true; ultimaTentativa = agora;
    if (Rede::publicar(ultima.cm, ocupacao.estado())) {
      ultimaPublicacao = agora; publicarPendente = false;
      Serial.println(F("Telemetria aceita na fila MQTT (QoS 0)."));
    }
  }
  // Devolve tempo ao core Wi-Fi; nao espera eco, conexao ou proxima medicao.
  yield();
}
