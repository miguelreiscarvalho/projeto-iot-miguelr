#pragma once
// Copie para secrets.h SOMENTE na sua maquina. Nunca versione secrets.h.
// A compilacao sem secrets.h funciona, mas a rede fica desabilitada.
#define REDE_CONFIGURADA false
#define WIFI_SSID "PREENCHER_LOCALMENTE"
#define WIFI_PASSWORD "PREENCHER_LOCALMENTE"
// Use IPv4 da VM para evitar resolucao DNS sincrona no loop.
#define MQTT_IPV4 "192.0.2.1"
#define MQTT_PASSWORD "PREENCHER_LOCALMENTE"
// Senha do usuario esp-<ALUNO> no broker. O usuario (esp-<ALUNO>) e o client ID
// (esp32-<ALUNO>) sao montados no main.cpp a partir de ALUNO.
// Depois de preencher os valores locais, altere REDE_CONFIGURADA para true.
