# Estado do projeto — 03/12/2026

Este registro atualiza os documentos da adaptação inicial. O projeto está em
desenvolvimento e não constitui uma entrega integralmente validada.

## Montagem

- ESP32 DEVKIT V1 / ESP-WROOM-32 e três HC-SR04, um por vaga:

  | Sensor / vaga | TRIG | ECHO (após o divisor) |
  | --- | --- | --- |
  | 1 | GPIO18 | GPIO19 |
  | 2 | GPIO21 | GPIO22 |
  | 3 | GPIO15 | GPIO23 |

  GPIO15 participa do boot do ESP32, por isso é usado como TRIG (saída).
- Um divisor por ECHO: ECHO → 1 kΩ → 330 Ω → saída → 2 kΩ → GND.
- Ensaios em tensão contínua, com o ECHO desconectado do ESP:
  - sensor 1 (13/11): 4,73 V na entrada e 2,84 V na saída nas fotografias
    (anotações de 4,7 V e 2,82 V);
  - sensor 2 (03/12): 2,75 V na saída;
  - sensor 3 (03/12): 2,73 V na saída. A primeira medição deu 3,20 V, porque o
    resistor de 330 Ω estava fora do circuito; corrigido antes de ligar ao ESP.
  - A entrada dos divisores 2 e 3 não foi medida.
- Os pulsos reais de ECHO ainda não foram medidos com osciloscópio.

## Firmware

- **Versão testada na placa (03/12):** commit `4412fb3` (o código é o mesmo
  de `2f01159`). Lê só o sensor 1, com PubSubClient, janelas de 500 ms,
  mediana de cinco leituras válidas, limiares de 30/40 cm e 3 confirmações.
- **Versão de 3 sensores (em desenvolvimento, ainda não testada na placa):**
  reescrita de forma mais simples, com `pulseIn` e `millis()`, sem
  interrupções. Os três sensores disparam em rodízio, um a cada 33 ms; cada
  vaga tem mediana de 5 leituras a cada ~500 ms, histerese e 3 confirmações
  próprias. Uma única mensagem MQTT leva as vagas válidas, com as grandezas
  `distancia_cm_1`, `ocupado_1`, … `ocupado_3`. A distância é arredondada para
  1 casa decimal.
- O identificador é `miguelr` (tópicos `inatel/miguelr/...`); as capturas de
  13/11 com `aluno1` são registros da época.
- O MQTT passou de AsyncMqttClient para PubSubClient em 02/12, a biblioteca
  indicada no escopo geral.

## Resultados físicos registrados

Régua: comparações pontuais, sem séries de repetição ou incerteza estimada.
Sensor 1 medido em 13/11; sensores 2 e 3 em 03/12.

| Régua (cm) | Sensor 1 (cm) | Sensor 2 (cm) | Sensor 3 (cm) |
| --- | --- | --- | --- |
| 50 | 52,0 | 49,8 | 49,6 |
| 40 | 41,8 | 39,6 | 40,2 |
| 30 | 30,8 | 29,8 | 30,0 |
| 20 | 20,8 | 19,8 | 19,5 |
| 10 | 10,5 | 9,4 | 10,1 |
| 5 | 5,9 | 4,8 | 4,6 |

Os sensores 2 e 3 primeiro deram só "Janela inválida": os fios estavam em
fileiras erradas da protoboard. Depois da correção, os três funcionaram.

O esquema manual do KiCad e seu ERC estão em docs/hardware/.

## MQTT — ensaios de 03/12/2026 (sensor 1)

Mosquitto como serviço na VM, rede pelo hotspot do celular. Detalhes e
evidências em [plano-de-testes.md](plano-de-testes.md).

- Publicação a cada 10 s com a vaga parada, e na hora em cada mudança de estado.
- Passagem rápida não muda o estado.
- Sensor solto: janelas inválidas e nenhuma publicação até religar.
- Queda do Wi-Fi: reconexão automática. A medição ficou suspensa por ~55 s
  logo após a queda, enquanto o ESP ainda não tinha detectado a perda da rede.
  Como não há histórico offline, nada que seria enviado se perde; o caso 6 do
  manual pede só a reconexão.
- Last Will: `offline` retido ao tirar a energia; `online` e dados de volta ao
  religar.

Observações abertas:

- A distância chegava com resíduo de casas decimais (`157.1999969`); corrigido
  no firmware de 3 sensores.
- Com a vaga livre (~157 cm), aparecem medianas isoladas de 236 a 250 cm,
  provavelmente ecos de uma superfície mais distante. Não mudam o estado, mas
  aparecerão como picos no gráfico de distância.
- Na queda do Wi-Fi, o MQTT Explorer chegou a mostrar `status = offline`
  enquanto o ESP publicava dados. Causa não verificada; investigar pelo log do
  broker.
- A distância publicada é a mediana do momento, e o estado só muda depois das
  3 confirmações. Por isso pode aparecer, por exemplo, `distancia_cm: 9.9` com
  `ocupado: 0` logo antes da troca de estado.

Pendentes: calibração dos limiares nas vagas reais, superfície macia,
testes com o firmware de 3 sensores, reinício do broker e controle de acesso
(semana 2).

## Verificações na preparação da publicação

O usuário MQTT do ESP é esp-miguelr, derivado de ALUNO no main.cpp; o client ID
é esp32-miguelr. O secrets.h local guarda só a senha (a antiga macro
MQTT_USERNAME deixou de ser usada pelo código).

A compilação do firmware é verificada separadamente dos ensaios de bancada.
Compilar não comprova comportamento elétrico ou de rede.
Consulte [validacao-esp32.md](validacao-esp32.md) e [publicacao.md](publicacao.md).

## Etapas futuras

Broker Mosquitto em Docker com autenticação e ACL testadas; coletor Python;
MySQL e consultas; API FastAPI; Grafana/Infinity e integração completa.
As pastas dessas camadas são preparatórias, sem implementação funcional.
