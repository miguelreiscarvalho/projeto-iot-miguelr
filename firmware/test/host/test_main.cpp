#include <assert.h>
#include <stdio.h>
#include <limits>
#include <vector>
#include "configuracao.h"
#include "logica.h"
#include "sensor.h"

uint32_t relogio = 0, pulsoFim = 0, ecoInicio = 0, ecoFim = 0;
int nivelEco = 0, nivelTrig = 0;
unsigned tentativa = 0, semEcoEm = 999;
float distancia = 60;
void (*isr)() = nullptr;
std::vector<uint32_t> disparos;
uint32_t millis() { return relogio / 1000; }
uint32_t micros() { return relogio; }
void pinMode(uint8_t, int) {}
int digitalRead(uint8_t) { return nivelEco; }
int digitalPinToInterrupt(uint8_t p) { return p; }
void attachInterrupt(int, void (*f)(), int) { isr = f; }
void noInterrupts() {}
void interrupts() {}
void digitalWrite(uint8_t, int nivel) {
  if (nivel == 1 && nivelTrig == 0) disparos.push_back(relogio);
  if (nivel == 0 && nivelTrig == 1) {
    pulsoFim = relogio;
    if (tentativa++ != semEcoEm) {
      ecoInicio = relogio + 200;
      ecoFim = ecoInicio + uint32_t(distancia * 2 / 0.0343f);
    } else ecoInicio = ecoFim = 0;
  }
  nivelTrig = nivel;
}

Medida executarJanela(Sensor& sensor) {
  Medida medida;
  const uint32_t fim = relogio + 600000;
  while (relogio < fim) {
    if (ecoInicio && relogio >= ecoInicio) { ecoInicio = 0; nivelEco = 1; isr(); }
    if (ecoFim && relogio >= ecoFim) { ecoFim = 0; nivelEco = 0; isr(); }
    sensor.atualizar();
    if (sensor.retirar(medida)) return medida;
    relogio += 5;
  }
  assert(false && "Janela nao terminou"); return medida;
}

int main() {
  float saida = 0;
  const float ruido[] = {21, 20, 300, 19, 22};
  assert(Logica::mediana5(ruido, 5, saida) && saida == 21);
  assert(!Logica::mediana5(ruido, 4, saida));
  const float ruim[] = {20, 30, 40, 50, std::numeric_limits<float>::quiet_NaN()};
  assert(!Logica::mediana5(ruim, 5, saida));
  assert(!Logica::distanciaValida(1.9f) && !Logica::distanciaValida(401));
  assert(Logica::distanciaValida(2) && Logica::distanciaValida(400));
  assert(Logica::decorreu(20, UINT32_MAX - 20, 40));
  assert(!Logica::decorreu(20, UINT32_MAX - 20, 42));
  Logica::Ocupacao o(30, 40, 3);
  assert(!o.conhecido());
  for (int i = 0; i < 6; ++i) assert(!o.atualizar(true, 35));
  assert(!o.conhecido());
  assert(!o.atualizar(true, 60)); assert(!o.atualizar(true, 60));
  assert(o.atualizar(true, 60) && o.estado() == 0);
  assert(!o.atualizar(true, 20)); assert(!o.atualizar(true, 20));
  assert(!o.atualizar(false, 0)); // Falha interrompe a sequencia.
  assert(!o.atualizar(true, 20)); assert(!o.atualizar(true, 35));
  assert(!o.atualizar(true, 30)); assert(!o.atualizar(true, 30));
  assert(o.atualizar(true, 30) && o.estado() == 1);
  for (int i = 0; i < 10; ++i) assert(!o.atualizar(true, 39));
  assert(o.estado() == 1);
  assert(!o.atualizar(true, 40)); assert(!o.atualizar(true, 40));
  assert(o.atualizar(true, 40) && o.estado() == 0);
  puts("OK: mediana, faixa, NaN, rollover, estado inicial, histerese, tres confirmacoes, falhas.");

  Sensor sensor; sensor.iniciar();
  Medida m = executarJanela(sensor);
  assert(m.valida && m.cm > 59 && m.cm < 61);
  assert(disparos.size() == 5);
  for (size_t i = 1; i < disparos.size(); ++i) assert(disparos[i] - disparos[i-1] >= 65000);
  assert(relogio < 500000);
  semEcoEm = tentativa + 2;
  m = executarJanela(sensor);
  assert(!m.valida); // Quatro valores nao viram mediana de cinco.
  assert(disparos[5] == 500000);
  semEcoEm = 999; distancia = 450;
  m = executarJanela(sensor); assert(!m.valida);
  distancia = 20;
  m = executarJanela(sensor); assert(m.valida && m.cm > 19 && m.cm < 21);
  // ECHO permanentemente alto: rejeita as cinco tentativas sem aguardar.
  nivelEco = 1;
  m = executarJanela(sensor); assert(!m.valida);
  nivelEco = 0;
  while (relogio % 500000 != 0) relogio += 5;
  sensor.atualizar(); // Inicia janela, mas deixamos de atender o loop por 500 ms.
  relogio += 500000;
  sensor.atualizar();
  assert(sensor.retirar(m) && !m.valida);
  puts("OK: sensor.cpp real com GPIO/tempo falsos: 500 ms, 65 ms, eco, timeout, faixa, recuperacao, ECHO preso.");
}
