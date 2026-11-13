#pragma once
#include <stdint.h>
namespace Rede {
void iniciar();
void atualizar();
bool conectada();
bool retirarReconexao();
bool publicar(float cm, int ocupado);
}
