# Registro historico ESP8266 - 09/11/2026

Este registro descreve a entrega anterior. Para o firmware atual ESP32, consulte
[validacao-esp32.md](validacao-esp32.md).

## Executado com sucesso

1. Build PlatformIO para nodemcuv2: SUCCESS (primeiro build: 48.932 s).
2. Build PlatformIO para simulado: SUCCESS (primeiro build: 15.131 s).
3. `python test/run_host.py`: codigo de saida 0. O teste compila a logica e o
   proprio src/sensor.cpp com substitutos de tempo/GPIO no computador.
4. `git check-ignore --no-index`: secrets.h, .env, broker/passwd, dados do broker,
   dados do Grafana e firmware.bin reconhecidos como ignorados.
5. Repositorio Git local inicializado na branch main. Sem commit, remoto ou push.

Ferramentas: PlatformIO Core 6.2.0; plataforma espressif8266 4.2.1;
Arduino ESP8266 core 3.1.2; compilador Xtensa GCC 10.3.0.
Bibliotecas: AsyncMqttClient 0.9.0, ESPAsyncTCP 2.0.0 e ArduinoJson 6.21.5.
Teste host: MinGW-w64 GCC 5.1.0, instalado pelo PlatformIO, C++11,
com -Wall -Wextra -Werror.

## Cobertura dos testes host

- Mediana rejeita janela incompleta, NaN e valores fora da faixa; resiste a pico isolado.
- Limites de 2 e 400 cm; subtracao de tempo passando pelo rollover de uint32_t.
- Boot indefinido, banda de histerese, tres confirmacoes, retorno ao estado livre.
- Leitura invalida ou na banda interrompe a sequencia de confirmacao.
- Cinco disparos separados por pelo menos 65000 us e inicio da segunda janela
  em 500 ms, com relogio/GPIOs falsos.
- Falta de um eco invalida toda a janela; nao calcula mediana de quatro valores.
- Distancia alem de 400 cm, recuperacao posterior e ECHO preso alto.
- Atendimento atrasado por 500 ms descarta a janela incompleta.

O teste inclui sensor.cpp de producao. Nao inclui o driver de interrupcao do
ESP8266 real, radio, TCP, broker ou main.cpp completo; nao prova tempo real.
Os dois builds foram feitos sem secrets.h: rede desabilitada intencionalmente.

## Pendente

Upload, execucao em placa, medicao dos tempos reais de TRIG/ECHO, tensoes,
comparacao com regua, calibracao, passagem rapida, superficies, rede e broker
reais, captura do payload, periodicidade de publicacao e Last Will.
O ambiente simulado foi compilado, mas nao executado numa placa.
O marco M1 completo ainda NAO esta concluido.
