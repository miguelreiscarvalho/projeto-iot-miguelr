#pragma once
#include <stdint.h>
#include <stddef.h>
#include <math.h>

namespace Logica {
// Subtracao sem sinal continua funcionando quando millis()/micros() transbordam.
inline bool decorreu(uint32_t agora, uint32_t antes, uint32_t intervalo) {
  return uint32_t(agora - antes) >= intervalo;
}
inline bool distanciaValida(float cm) {
  return isfinite(cm) && cm >= 2.0f && cm <= 400.0f;
}
inline bool mediana5(const float* valores, size_t n, float& resultado) {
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

class Ocupacao {
 public:
  Ocupacao(float ocupar, float liberar, uint8_t confirmacoes)
      : ocupar_(ocupar), liberar_(liberar), confirmacoes_(confirmacoes) {}
  // true = estado confirmado pela primeira vez ou transicao confirmada.
  bool atualizar(bool valida, float cm) {
    if (!valida || !distanciaValida(cm)) { contagem_ = 0; candidato_ = -1; return false; }
    int8_t alvo = cm <= ocupar_ ? 1 : (cm >= liberar_ ? 0 : -1);
    // Dentro da banda mantem estado; interrompe confirmacoes consecutivas.
    if (alvo < 0 || (conhecido_ && alvo == estado_)) {
      contagem_ = 0; candidato_ = -1; return false;
    }
    if (alvo != candidato_) { candidato_ = alvo; contagem_ = 0; }
    if (++contagem_ < confirmacoes_) return false;
    estado_ = alvo; conhecido_ = true; contagem_ = 0; candidato_ = -1;
    return true;
  }
  bool conhecido() const { return conhecido_; }
  int estado() const { return estado_; }
 private:
  float ocupar_, liberar_;
  uint8_t confirmacoes_, contagem_ = 0;
  int8_t estado_ = 0, candidato_ = -1;
  bool conhecido_ = false;
};
}
