#include <Arduino.h>
#include "configuracao.h"
#include "logica.h"
#include "sensor.h"

namespace {
portMUX_TYPE ecoMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool armado = false, subiu = false, terminou = false;
volatile uint32_t subidaUs = 0, larguraUs = 0;
void IRAM_ATTR ecoMudou() {
  portENTER_CRITICAL_ISR(&ecoMux);
  if (armado) {
    const uint32_t agora = micros();
    if (digitalRead(Config::ECHO)) {
      if (!subiu) { subidaUs = agora; subiu = true; }
    } else if (subiu) {
      larguraUs = agora - subidaUs; terminou = true; armado = false;
    }
  }
  portEXIT_CRITICAL_ISR(&ecoMux);
}
}

void Sensor::iniciar() {
  janelaMs_ = millis() - Config::MEDICAO_MS;
  pinMode(Config::TRIG, OUTPUT); digitalWrite(Config::TRIG, LOW);
  pinMode(Config::ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(Config::ECHO), ecoMudou, CHANGE);
}

void Sensor::disparar(uint32_t agoraUs) {
  disparoUs_ = agoraUs;
  // Se ECHO ja esta alto, rejeita a tentativa em vez de medir pulso velho.
  if (digitalRead(Config::ECHO)) { concluirTentativa(false, 0); return; }
  fase_ = Fase::Trigger;
  digitalWrite(Config::TRIG, HIGH);
}

void Sensor::concluirTentativa(bool valida, float cm) {
  if (valida && Logica::distanciaValida(cm)) valores_[validas_++] = cm;
  ++tentativas_;
  fase_ = Fase::Intervalo;
  if (tentativas_ == 5) concluirJanela();
}

void Sensor::concluirJanela() {
  portENTER_CRITICAL(&ecoMux); armado = false; portEXIT_CRITICAL(&ecoMux);
  digitalWrite(Config::TRIG, LOW);
  resultado_.valida = Logica::mediana5(valores_, validas_, resultado_.cm);
  resultado_.instanteMs = millis();
  pronta_ = true; ativa_ = false; fase_ = Fase::Intervalo;
}

void Sensor::atualizar() {
  const uint32_t agoraMs = millis(), agoraUs = micros();
  if (ativa_ && Logica::decorreu(agoraMs, janelaMs_, Config::MEDICAO_MS)) {
    // Janela estourou: nunca reutiliza mediana parcial ou atrasada.
    validas_ = 0; concluirJanela(); return;
  }
  if (!ativa_ && Logica::decorreu(agoraMs, janelaMs_, Config::MEDICAO_MS)) {
    janelaMs_ = agoraMs; ativa_ = true; tentativas_ = validas_ = 0;
    disparar(agoraUs); return;
  }
  if (!ativa_) return;
  if (fase_ == Fase::Trigger && Logica::decorreu(agoraUs, disparoUs_, 10)) {
    portENTER_CRITICAL(&ecoMux);
    subiu = terminou = false; armado = true;
    portEXIT_CRITICAL(&ecoMux);
    digitalWrite(Config::TRIG, LOW); fase_ = Fase::Eco;
  }
  if (fase_ == Fase::Eco) {
    portENTER_CRITICAL(&ecoMux);
    const bool completo = terminou;
    const uint32_t largura = larguraUs;
    if (completo || Logica::decorreu(agoraUs, disparoUs_, Config::ECO_TIMEOUT_US)) armado = false;
    portEXIT_CRITICAL(&ecoMux);
    if (completo) {
      // d = v*t/2; 343 m/s = 0.0343 cm/us.
      concluirTentativa(largura <= Config::ECO_TIMEOUT_US, largura * 0.0343f / 2.0f);
    } else if (Logica::decorreu(agoraUs, disparoUs_, Config::ECO_TIMEOUT_US)) {
      concluirTentativa(false, 0);
    }
  }
  if (ativa_ && fase_ == Fase::Intervalo &&
      Logica::decorreu(agoraUs, disparoUs_, Config::ENTRE_DISPAROS_US)) disparar(agoraUs);
}

bool Sensor::retirar(Medida& medida) {
  if (!pronta_) return false;
  medida = resultado_; pronta_ = false; return true;
}
