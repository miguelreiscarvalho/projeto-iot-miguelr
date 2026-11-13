#pragma once
#include <stdint.h>

namespace Config {
// Identificador de exemplo. Troque pelo primeiro nome + inicial do sobrenome.
constexpr char ALUNO[] = "aluno1";
constexpr uint8_t TRIG = 18;  // GPIO18 no ESP32 DEVKIT V1
constexpr uint8_t ECHO = 19;  // GPIO19, SOMENTE depois do divisor de tensao
constexpr uint32_t MEDICAO_MS = 500;
constexpr uint32_t ENTRE_DISPAROS_US = 65000;
constexpr uint32_t ECO_TIMEOUT_US = 25000;
constexpr uint32_t PUBLICACAO_MS = 10000;
constexpr uint32_t WIFI_RETRY_MS = 15000;
constexpr uint32_t MQTT_RETRY_MS = 5000;
constexpr uint32_t MQTT_TIMEOUT_MS = 10000;
constexpr uint16_t MQTT_PORT = 1883;
// Hipoteses para desenvolver a logica; precisam de calibracao na montagem final.
constexpr float OCUPAR_CM = 30.0f;
constexpr float LIBERAR_CM = 40.0f;
constexpr uint8_t CONFIRMACOES = 5;
static_assert(OCUPAR_CM < LIBERAR_CM, "Histerese exige dois limiares ordenados");
static_assert(4 * ENTRE_DISPAROS_US + ECO_TIMEOUT_US < MEDICAO_MS * 1000,
              "As cinco tentativas precisam caber na janela");
}
