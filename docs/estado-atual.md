# Estado do projeto — 07/12/2026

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

- **Versão atual, testada na placa em 07/12:** commit `dc6ad00`, 3 vagas,
  escrita de forma simples, com `pulseIn` e `millis()`, sem
  interrupções. Os três sensores disparam em rodízio, um a cada 33 ms; cada
  vaga tem mediana de 5 leituras a cada ~500 ms, histerese e 3 confirmações
  próprias. Uma única mensagem MQTT leva as vagas válidas, com as grandezas
  `distancia_cm_1`, `ocupado_1`, … `ocupado_3`. A distância é arredondada para
  1 casa decimal.
- Versão anterior (03/12): commit `4412fb3`, só o sensor 1.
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

O esquema manual do KiCad e seu ERC estão em docs/hardware/ (ainda só com a
vaga 1).

## Maquete e limiares — 07/12/2026

Posição final dos três sensores na bancada (`lab-2026-12-07/2.3-*`):

| Vaga | Livre (cm) | Ocupada (cm) |
| --- | --- | --- |
| 1 | 51,3–52,1 | 26,2 |
| 2 | 51,5–52,0 | 26,1 |
| 3 | 51,9–52,7 | 25,9 |

Limiares de 30/40 cm mantidos. A montagem é uma maquete de bancada: a
superfície livre fica a ~52 cm do sensor e o objeto que representa o carro a
~26 cm, com folga dos dois lados da banda de histerese. Numa vaga real
(sensor no teto, carro a ~1–2 m), os limiares precisariam ser recalibrados
com o mesmo critério: ocupar abaixo do mínimo da vaga ocupada e liberar acima
do máximo da livre.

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
  aparecerão como picos no gráfico de distância. Repetido em 07/12 na vaga 3.
- Na queda do Wi-Fi, o MQTT Explorer chegou a mostrar `status = offline`
  enquanto o ESP publicava dados. Causa não verificada; investigar pelo log do
  broker.
- A distância publicada é a mediana do momento, e o estado só muda depois das
  3 confirmações. Por isso pode aparecer, por exemplo, `distancia_cm: 9.9` com
  `ocupado: 0` logo antes da troca de estado.

## Firmware de 3 vagas com o broker Docker — 07/12/2026

- ESP conecta como `esp-miguelr` e o coletor valida o payload real das 3 vagas
  (171 mensagens, nenhuma descartada).
- Publicação periódica a cada ~10,4 s e imediata em cada mudança de estado.
- Ocupar e liberar com 3 confirmações e histerese 30/40 cm comprovados por
  vaga; uma medida fora da faixa ou `invalida` no meio zera a contagem.
- Vagas independentes; sem interferência entre os sensores 2 e 3, montados
  lado a lado.
- `invalida` isolada aparece às vezes (1 medida); a vaga sai do JSON só
  naquela mensagem.
- Picos de eco distante (234–253 cm) voltaram a aparecer, agora na vaga 3,
  com a vaga livre; não mudam o estado.

Pendentes: caso 4 (superfície macia), casos 3 (série completa), 5, 6 e Last
Will com 3 vagas, caso 7 com o ESP e caso 10 (VM reiniciada). Detalhes em
[plano-de-testes.md](plano-de-testes.md).

## Verificações na preparação da publicação

O usuário MQTT do ESP é esp-miguelr, derivado de ALUNO no main.cpp; o client ID
é esp32-miguelr. O secrets.h local guarda só a senha (a antiga macro
MQTT_USERNAME deixou de ser usada pelo código).

A compilação do firmware é verificada separadamente dos ensaios de bancada.
Compilar não comprova comportamento elétrico ou de rede.
Consulte [validacao-esp32.md](validacao-esp32.md) e [publicacao.md](publicacao.md).

## Etapas

- Feito: broker Mosquitto em Docker com autenticação e ACL testadas e coletor
  Python com validação (semana 2).
- Em andamento (semana 3): MySQL 8.4 na VM, banco `ctiot`, usuário
  `ctiot_app` com SELECT e INSERT e tabelas `dispositivos` e `leituras`
  criadas por `banco/schema.sql`. O coletor já grava cada mensagem válida e
  sobrevive à queda do MySQL; `banco/consultas.sql` tem as 4 consultas por
  vaga. Falta provar as consultas com dados de mais de uma mudança de estado
  e fechar o plano de testes.
- Feito (semana 4): API FastAPI em `servidor/api.py` com os 4 endpoints,
  validação (422), 404 e horários com fuso, testada com `curl` na VM. `/docs` aberto de
  outro computador e do celular em 14/12.
- Em andamento (semana 5): Grafana 13.3.0 em Docker (`grafana/`), plugin
  Infinity 4.1.9, fonte de dados e dashboard `Monitor de ocupação` provisionados
  por arquivo; o dashboard chega à API e mostra `SEM DADOS` com o ESP parado.
  Falta provar com dados novos (linha do tempo, % ocupado) e cronometrar a
  mudança de estado com o protótipo.
- Feito (14/12): API e coletor como serviços do systemd (`servidor/systemd/`),
  habilitados para iniciar com a VM; reinício da VM testado em 14/12 (caso 10): os 4 serviços voltaram sozinhos;
  falta ver o ESP reconectar.
- Futuro: integração completa e apresentação.
