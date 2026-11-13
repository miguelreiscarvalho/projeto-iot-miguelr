#pragma once
// Copie para secrets.h SOMENTE na sua maquina. Nunca versione secrets.h.
// A compilacao sem secrets.h funciona, mas a rede fica desabilitada.
#define REDE_CONFIGURADA false
#define WIFI_SSID "PREENCHER_LOCALMENTE"
#define WIFI_PASSWORD "PREENCHER_LOCALMENTE"
// Use IPv4 da VM para evitar resolucao DNS sincrona no loop.
#define MQTT_IPV4 "192.0.2.1"
#define MQTT_PASSWORD "PREENCHER_LOCALMENTE"
// Opcional: usuario ja existente no broker. Sem esta definicao usa esp-<ALUNO>.
// #define MQTT_USERNAME "esp-seuidentificador"
// Depois de preencher os valores locais, altere REDE_CONFIGURADA para true.
