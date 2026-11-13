#include <Arduino.h>
#include "configuracao.h"
#include "logica.h"
#include "sensor.h"

#if !SENSOR_SIMULADO
namespace {
#if defined(ARDUINO_ARCH_ESP32)
portMUX_TYPE ecoMux = portMUX_INITIALIZER_UNLOCKED;
#define ECO_LOCK() portENTER_CRITICAL(&ecoMux)
#define ECO_UNLOCK() portEXIT_CRITICAL(&ecoMux)
#else
// Substitutos no teste host, sem FreeRTOS.
#define ECO_LOCK() noInterrupts()
#define ECO_UNLOCK() interrupts()
#endif
volatile bool armado = false, subiu = false, terminou = false;
volatile uint32_t subidaUs = 0, larguraUs = 0;
void IRAM_ATTR ecoMudou() {
#if defined(ARDUINO_ARCH_ESP32)
  portENTER_CRITICAL_ISR(&ecoMux);
#endif
  if (armado) {
    const uint32_t agora = micros();
    if (digitalRead(Config::ECHO)) {
      if (!subiu) { subidaUs = agora; subiu = true; }
    } else if (subiu) {
      larguraUs = agora - subidaUs; terminou = true; armado = false;
    }
  }
#if defined(ARDUINO_ARCH_ESP32)
  portEXIT_CRITICAL_ISR(&ecoMux);
#endif
}
}
#endif

void Sensor::iniciar() {
  janelaMs_ = millis() - Config::MEDICAO_MS;
#if !SENSOR_SIMULADO
  pinMode(Config::TRIG, OUTPUT); digitalWrite(Config::TRIG, LOW);
  pinMode(Config::ECHO, INPUT);
  attachInterrupt(digitalPinToInterrupt(Config::ECHO), ecoMudou, CHANGE);
#endif
}

void Sensor::disparar(uint32_t agoraUs) {
  disparoUs_ = agoraUs;
#if SENSOR_SIMULADO
  // Dados sinteticos, sem tocar nos GPIOs e sem depender do circuito.
  const uint32_t segundo = millis() / 1000;
  if (segundo % 30 >= 25) { concluirTentativa(false, 0); return; }
  const float base = segundo % 20 < 10 ? 60.0f : 20.0f;
  const float ruido[5] = {0.0f, 0.4f, -0.3f, 100.0f, 0.1f};
  concluirTentativa(true, base + ruido[tentativas_]);
#else
  // Se ECHO ja esta alto, rejeita a tentativa em vez de medir pulso velho.
  if (digitalRead(Config::ECHO)) { concluirTentativa(false, 0); return; }
  fase_ = Fase::Trigger;
  digitalWrite(Config::TRIG, HIGH);
#endif
}

void Sensor::concluirTentativa(bool valida, float cm) {
  if (valida && Logica::distanciaValida(cm)) valores_[validas_++] = cm;
  ++tentativas_;
  fase_ = Fase::Intervalo;
  if (tentativas_ == 5) concluirJanela();
}

void Sensor::concluirJanela() {
#if !SENSOR_SIMULADO
  ECO_LOCK(); armado = false; ECO_UNLOCK();
  digitalWrite(Config::TRIG, LOW);
#endif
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
#if !SENSOR_SIMULADO
  if (fase_ == Fase::Trigger && Logica::decorreu(agoraUs, disparoUs_, 10)) {
    ECO_LOCK();
    subiu = terminou = false; armado = true;
    ECO_UNLOCK();
    digitalWrite(Config::TRIG, LOW); fase_ = Fase::Eco;
  }
  if (fase_ == Fase::Eco) {
    ECO_LOCK();
    const bool completo = terminou;
    const uint32_t largura = larguraUs;
    if (completo || Logica::decorreu(agoraUs, disparoUs_, Config::ECO_TIMEOUT_US)) armado = false;
    ECO_UNLOCK();
    if (completo) {
      // d = v*t/2; 343 m/s = 0.0343 cm/us.
      concluirTentativa(largura <= Config::ECO_TIMEOUT_US, largura * 0.0343f / 2.0f);
    } else if (Logica::decorreu(agoraUs, disparoUs_, Config::ECO_TIMEOUT_US)) {
      concluirTentativa(false, 0);
    }
  }
#endif
  if (ativa_ && fase_ == Fase::Intervalo &&
      Logica::decorreu(agoraUs, disparoUs_, Config::ENTRE_DISPAROS_US)) disparar(agoraUs);
}

bool Sensor::retirar(Medida& medida) {
  if (!pronta_) return false;
  medida = resultado_; pronta_ = false; return true;
}
