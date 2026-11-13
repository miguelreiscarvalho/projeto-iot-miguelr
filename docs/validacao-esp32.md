# Validacao ESP32 - 13/11/2026

## Contexto e escopo

Inspecionados os arquivos locais, o estado do Git (branch main sem commits,
indice vazio, sem remoto), a conversa Projeto Final IoT e a entrega modular
anterior no espelho local do projeto ChatGPT. Os PDFs originais foram lidos em
D:/INATEL/Treinamento Iot/Projeto Final: Manual do projeto monitor de ocupacao
(R1-R4, pp. 1-3) e CTIoT - Escopo geral (pp. 5-6, 9-10, 15).

O main.cpp local era um teste simples com pulseIn nos GPIO18/19; platformio.ini
ja apontava para ESP32 generico. sensor.cpp estava vazio e rede.cpp tinha apenas
WiFi.h. Recuperada a base modular anterior, mantendo os GPIOs e o ambiente
esp32dev; selecionada a placa esp32doit-devkit-v1. Apenas um HC-SR04 e usado.

Os arquivos iniciais foram preservados em backup local temporario.
Este registro e historico; consulte [estado-atual.md](estado-atual.md) para os
ensaios e alteracoes posteriores.

## Verificacoes

- `pio run -e esp32dev -e simulado`: ambos SUCCESS, codigo de saida 0.
  Com a configuracao final: esp32dev 53.191 s, simulado 49.013 s.
  Sensor real: RAM 46204/327680 bytes, flash 774645/1310720 bytes.
  Simulado: RAM 45708/327680 bytes, flash 770245/1310720 bytes.
- `python test/run_host.py`: PASSOU, codigo de saida 0.
- Logica: mediana de cinco, faixa 2-400 cm, NaN, rollover, estado inicialmente
  indefinido, banda de histerese, tres confirmacoes e interrupcao por falha.
- sensor.cpp de producao com tempo/GPIO falsos: cinco disparos separados por
  pelo menos 65 ms, inicio da janela seguinte em 500 ms, timeout, janela
  incompleta, recuperacao, ECHO preso alto e descarte por atraso.
- main.cpp de producao com sensor/rede falsos: periodo de 10 s desde o ultimo
  envio aceito, mudanca apos tres confirmacoes, supressao de medida invalida
  ou antiga, envio apos reconexao, retry de fila e estado atual apos queda.
- `git check-ignore --no-index`: secrets.h, .env, broker/passwd, dados de broker
  e Grafana e firmware.bin sao ignorados. Nenhum arquivo esta no indice Git.
- Nao existe secrets.h: a compilacao usa secrets.example.h e desabilita a rede.
  Nao foram criadas, copiadas nem exibidas credenciais reais.

## Versoes e decisoes

PlatformIO: espressif32 7.1.3; Arduino ESP32 2.0.17
(pacote 4.20017.260907+sha.dcc1105b); Xtensa GCC 8.4.0+2021r2-patch5.
AsyncMqttClient 0.9.0; ESP32Async/AsyncTCP 3.3.2; ArduinoJson 6.21.5.

O primeiro build do ambiente simulado encontrou ESPAsyncTCP antigo no cache e
falhou por incompatibilidade com ESP32. Configurado lib_compat_mode=strict e
lib_ignore=ESPAsyncTCP, usando AsyncTCP fixado para evitar esse reaproveitamento.

A ISR e a copia do ECHO usam portMUX compartilhado. Callbacks AsyncTCP entregam
eventos por secao critica; temporizadores de reconexao sao geridos no loop.
Mantido MQTT assincrono da entrega anterior, divergencia explicita em relacao ao
PubSubClient indicado pelo PDF geral. Os topicos, JSON e QoS 0 sao preservados.

## Limites e pendencias

Os testes host nao executam rede.cpp, FreeRTOS, radio ou driver de interrupcao
real. Compilar o modo simulado nao significa executa-lo numa placa.
Sem upload, execucao em ESP32 ou teste fisico nesta adaptacao.

Pendentes: conferir divisor e pulsos TRIG/ECHO, comparar com regua, calibrar os
limiares provisórios 30/40 cm, medir tempos reais, testar passagem rapida e
superficies, autenticar no broker, capturar payloads e validar Wi-Fi/MQTT,
periodicidade e Last Will reais. ALUNO continua aluno1, a preencher localmente
com o identificador correto, junto das credenciais em secrets.h ignorado.

Uma janela com menos de cinco leituras validas e descartada; nao se publica
distancia antiga nem estado inicial inventado. Online significa sessao MQTT,
nao sensor saudavel. QoS 0 nao confirma entrega; nao ha historico offline e
reconexao publica o estado atual. Os timers nao garantem tempo real sob carga.
O marco M1 fisico continua pendente.
