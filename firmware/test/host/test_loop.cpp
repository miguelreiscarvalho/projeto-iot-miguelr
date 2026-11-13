#include <Arduino.h>
#include <assert.h>
#include <stdio.h>
#include "sensor.h"
#include "rede.h"
#include "configuracao.h"

void setup();
void loop();
SerialHost Serial;
uint32_t agora = 0;
bool disponivel = false, online = true, reconexao = false, aceitar = true;
unsigned tentativas = 0, envios = 0;
int estadoEnviado = -1;
Medida entrada;
uint32_t millis() { return agora; }
void yield() {}
void Sensor::iniciar() {}
void Sensor::atualizar() {}
bool Sensor::retirar(Medida& m) {
  if (!disponivel) return false;
  m = entrada; disponivel = false; return true;
}
void Rede::iniciar() {}
void Rede::atualizar() {}
bool Rede::conectada() { return online; }
bool Rede::retirarReconexao() {
  const bool resultado = reconexao; reconexao = false; return resultado;
}
bool Rede::publicar(float, int ocupado) {
  ++tentativas;
  if (!aceitar) return false;
  ++envios; estadoEnviado = ocupado; return true;
}
void medir(uint32_t instante, float cm, bool valida = true) {
  agora = instante;
  entrada.valida = valida; entrada.cm = cm; entrada.instanteMs = agora;
  disponivel = true; loop();
}
// Exercita o numero de confirmacoes efetivamente compilado no firmware.
void confirmar(float cm, unsigned esperadoAntes) {
  for (unsigned i = 0; i < Config::CONFIRMACOES; ++i) {
    medir(agora + Config::MEDICAO_MS, cm);
    if (i + 1 < Config::CONFIRMACOES) assert(envios == esperadoAntes);
  }
}
int main() {
  setup();
  confirmar(60, 0); assert(envios == 1 && estadoEnviado == 0);
  const uint32_t primeiroEnvio = agora;
  medir(primeiroEnvio + Config::PUBLICACAO_MS - 1, 60); assert(envios == 1);
  medir(primeiroEnvio + Config::PUBLICACAO_MS, 60); assert(envios == 2);
  confirmar(20, 2); assert(envios == 3 && estadoEnviado == 1);
  medir(agora + Config::PUBLICACAO_MS, 0, false); assert(envios == 3);
  medir(agora + Config::MEDICAO_MS, 20); assert(envios == 4);
  agora += Config::MEDICAO_MS; reconexao = true; loop();
  assert(envios == 4); // Medida com 500 ms nao e recente.
  medir(agora + 1, 20); assert(envios == 5);
  aceitar = false;
  confirmar(60, 5);
  const unsigned antes = tentativas;
  assert(envios == 5);
  aceitar = true;
  medir(agora + 500, 60); assert(tentativas == antes);
  medir(agora + 500, 60); assert(envios == 6 && estadoEnviado == 0);
  online = false;
  confirmar(20, 6);
  assert(envios == 6);
  online = true; reconexao = true; medir(agora + 500, 20);
  assert(envios == 7 && estadoEnviado == 1);
  printf("OK: main.cpp: %u confirmacoes, 10 s, mudanca, invalida/antiga, reconexao, retry e queda.\n",
         unsigned(Config::CONFIRMACOES));
}
