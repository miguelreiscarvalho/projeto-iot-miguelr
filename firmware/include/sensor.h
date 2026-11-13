#pragma once
#include <stdint.h>

struct Medida {
  bool valida = false;
  float cm = 0;
  uint32_t instanteMs = 0;
};

class Sensor {
 public:
  void iniciar();
  void atualizar();
  bool retirar(Medida& medida);
 private:
  void disparar(uint32_t agoraUs);
  void concluirTentativa(bool valida, float cm);
  void concluirJanela();
  enum class Fase { Intervalo, Trigger, Eco };
  Fase fase_ = Fase::Intervalo;
  uint32_t janelaMs_ = 0, disparoUs_ = 0;
  bool ativa_ = false, pronta_ = false;
  uint8_t tentativas_ = 0, validas_ = 0;
  float valores_[5] = {};
  Medida resultado_;
};
