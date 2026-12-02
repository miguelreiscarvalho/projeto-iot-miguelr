# Estado do projeto — 13/11/2026

Este registro atualiza os documentos da adaptação inicial. O projeto está em
desenvolvimento e não constitui uma entrega integralmente validada.

## Montagem e firmware

- ESP32 DEVKIT V1 / ESP-WROOM-32, um HC-SR04, TRIG GPIO18 e ECHO GPIO19.
- Divisor montado: ECHO → 1 kΩ → 330 Ω → saída → 2 kΩ → GND.
- Ensaio em contínua com ECHO e GPIO19 desconectados: anotações de 4,7 V na
  entrada e 2,82 V na saída; fotografias com 4,73 V e 2,84 V. As diferenças
  permanecem registradas; não se atribui uma causa não verificada.
- Os pulsos reais de ECHO ainda não foram medidos com osciloscópio.
- O código usa janelas de 500 ms, mediana de cinco leituras válidas, limiares
  de 30/40 cm e CONFIRMACOES = 3. Janelas incompletas são descartadas.
- CONFIRMACOES voltou a 3, como exige o manual. O identificador passou de
  aluno1 para miguelr (tópicos inatel/miguelr/...); as capturas antigas com
  aluno1 são registros da época.
- Em 02/12/2026 o MQTT passou de AsyncMqttClient para PubSubClient, a biblioteca
  indicada no escopo geral. Essa versão ainda não foi testada na placa.
- A versão exata carregada nas capturas MQTT não foi identificada por hash;
  as capturas não provam sozinhas o número de confirmações executado na placa.

## Resultados físicos registrados

Comparações pontuais com régua, sem séries de repetição ou incerteza estimada:

| Régua (cm) | Sensor (cm) |
| --- | --- |
| 50 | 52,0 |
| 40 | 41,8 |
| 30 | 30,8 |
| 20 | 20,8 |
| 10 | 10,5 |
| 5 | 5,9 |

Foi observada alternância OCUPADO/LIVRE em hardware na configuração inicial de
três confirmações. O esquema manual do KiCad e seu ERC estão em docs/hardware/.

## MQTT observado posteriormente

Com Mosquitto executando como serviço na VM, foram recebidos no MQTT Explorer:

- Status online e JSON nos tópicos inatel/aluno1/status e inatel/aluno1/dados.
- Estado ocupado (1) e livre (0), inclusive transição de estado entre mensagens.
- Status offline após corte da alimentação do ESP32, confirmando o teste básico
  de Last Will. Após religar, o status voltou para online.
- Um intervalo de aproximadamente 10 s no histórico; ainda falta uma série
  contínua com objeto parado para validar a regularidade da publicação.

Não se concluiu medição da latência da publicação por mudança nem a verificação
de novas mensagens de dados após religar. Queda apenas do Wi-Fi, reinício do
broker e verificação independente de retenção continuam pendentes. A conexão
bem-sucedida não comprova que autenticação/ACL rejeitam acessos indevidos.
O serviço da VM ainda não corresponde à migração do broker para Docker exigida
pelo projeto final.

## Verificações na preparação da publicação

O usuário MQTT do ESP é esp-miguelr, derivado de ALUNO no main.cpp; o client ID
é esp32-miguelr. O secrets.h local guarda só a senha (a antiga macro
MQTT_USERNAME deixou de ser usada pelo código). Nenhum upload para o ESP32 foi
realizado nesta preparação; os ensaios físicos acima ocorreram anteriormente.

A compilação do firmware para o sensor físico é verificada separadamente
dos ensaios de bancada. Compilar não comprova comportamento elétrico ou de rede.
Consulte [validacao-esp32.md](validacao-esp32.md) e [publicacao.md](publicacao.md).

## Etapas futuras

Broker Mosquitto em Docker com autenticação e ACL testadas; coletor Python;
MySQL e consultas; API FastAPI; Grafana/Infinity e integração completa.
As pastas dessas camadas são preparatórias, sem implementação funcional.

O relatório LaTeX é uma versão parcial. O registro original anterior ao MQTT
foi complementado por este estado atual e deve continuar sendo atualizado
à medida que novos ensaios forem realizados.
