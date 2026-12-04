# Verificação do firmware ESP32

## Configuração

ESP32 DEVKIT V1 (ESP-WROOM-32), placa PlatformIO esp32doit-devkit-v1,
framework Arduino e três HC-SR04, um por vaga:

| Vaga | TRIG | ECHO (após o divisor) |
| --- | --- | --- |
| 1 | GPIO18 | GPIO19 |
| 2 | GPIO21 | GPIO22 |
| 3 | GPIO15 | GPIO23 |

A compilação é feita no ambiente esp32dev, sem credenciais reais na cópia usada
para verificação. Compilar verifica sintaxe, dependências e ligação do
programa; não substitui o teste físico.

## Comportamento implementado (firmware de 3 vagas)

- Leitura com `pulseIn()` (espera máxima de 25 ms) e rodízio entre os
  sensores, um disparo a cada 33 ms; cada sensor dispara de novo após ~100 ms.
- Mediana de 5 leituras por vaga, a cada ~500 ms; uma leitura inválida
  invalida a medida daquela vaga.
- Histerese de 30/40 cm e três confirmações, separadas por vaga.
- Uma mensagem MQTT com as vagas válidas (`distancia_cm_N`, `ocupado_N`),
  distância com 1 casa decimal; vagas inválidas ou indefinidas ficam fora.
- Publicação a cada 10 s, na mudança de estado e após reconectar; reconexão
  de Wi-Fi e MQTT; Last Will `offline` e `online`, retidos.

## Situação da verificação

| Versão | Compilação | Placa |
| --- | --- | --- |
| 1 sensor (commit `4412fb3`) | OK | Testada em 03/12: casos 1, 2, 3, 5, 6, periodicidade e Last Will (ver [plano-de-testes.md](plano-de-testes.md)) |
| 3 vagas (atual) | Pendente no PlatformIO; o código passou por checagem de sintaxe contra o PubSubClient 2.8 e o ArduinoJson 6.21.5 e por uma simulação da lógica no PC | **Não testada** |

Na simulação, com sensores e tempo simulados: a vaga ocupa após 3 medidas, a
passagem rápida não muda o estado, a vaga com sensor solto sai do JSON, a vaga
na banda de histerese permanece indefinida e não é publicada, a mudança de
estado é publicada na hora e a distância sai com 1 casa decimal. A simulação
não substitui o teste na placa.

Pendentes na placa com o firmware de 3 vagas: casos 1 a 6 em cada vaga,
independência entre vagas e interferência entre sensores. Detalhes dos ensaios
e das medições em [estado-atual.md](estado-atual.md).

O MQTT usa PubSubClient, a biblioteca indicada no escopo geral. O efeito da
conexão síncrona sobre o loop está descrito no README.
