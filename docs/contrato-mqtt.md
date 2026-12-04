# Contrato MQTT - adaptado para ESP32 com 3 vagas

Configure o mesmo <id> no firmware, broker, coletor e API.

| Campo | Valor |
| --- | --- |
| id do aluno | miguelr |
| dispositivo e client ID | esp32-miguelr |
| usuario do dispositivo | esp-miguelr |
| topico de dados | inatel/miguelr/dados |
| topico de status | inatel/miguelr/status |
| projeto | ocupacao |

## Dados

QoS 0, nao retidos. Publicados a cada 10 s desde o ultimo envio, na hora em
que alguma vaga muda de estado e logo depois de (re)conectar ao broker.

Uma unica mensagem leva todas as vagas validas:

```json
{"dispositivo":"esp32-miguelr","projeto":"ocupacao","leituras":{"distancia_cm_1":37.2,"ocupado_1":0,"distancia_cm_2":20.1,"ocupado_2":1,"distancia_cm_3":155.2,"ocupado_3":0}}
```

Grandezas, para cada vaga N (1, 2 ou 3):

| Grandeza | Unidade | Faixa valida |
| --- | --- | --- |
| distancia_cm_N | cm, 1 casa decimal | 2 a 400 |
| ocupado_N | inteiro | 0 ou 1 |

Os nomes seguem as grandezas do projeto de ocupacao (distancia_cm, ocupado) com
o numero da vaga no final, e cabem no formato "uma linha por grandeza" do banco.
O coletor deve validar cada grandeza pelo nome sem o sufixo.

Uma vaga com medida invalida (sensor solto, sem eco, fora da faixa) ou com
estado ainda indefinido (antes das 3 primeiras confirmacoes) fica **fora** da
mensagem. Na falha do sensor nao se envia zero, NaN, null, -1 nem valor antigo.
Se nenhuma vaga estiver valida, nada e publicado.

A distancia e a mediana da medida mais recente; ocupado e o estado confirmado.
Por isso pode haver, por pouco tempo, distancia abaixo de 30 cm com ocupado 0
(ou acima de 40 cm com ocupado 1), ate as 3 confirmacoes.

Nao ha timestamp no payload: o ESP nao tem relogio confiavel e o coletor marca
o horario de recebimento.

## Status

Texto simples `online` ao conectar e Last Will `offline`, ambos retidos.
Keep-alive de 15 s: o offline nao e instantaneo ao tirar a energia, depende de
o broker detectar a perda da sessao (~1,5 x o keep-alive). O desligamento
gracioso (mqtt.disconnect) nao e usado, porque impediria o Last Will.

Status online indica sessao MQTT ativa, nao saude dos sensores.

## Entrega

QoS 0 nao confirma entrega: sucesso de publish significa que a mensagem foi
escrita no socket. Se o envio falhar, nova tentativa na medida seguinte
(~0,5 s). O firmware nao guarda historico sem rede; durante uma queda, as
transicoes de estado nao sao reenviadas depois.

## Usuario e client ID

O usuario no broker e sempre esp-<ALUNO> (esp-miguelr) e o client ID e
esp32-<ALUNO> (esp32-miguelr). Sao coisas diferentes: o usuario e o login
conferido pelo arquivo de senhas e pela ACL; o client ID apenas identifica a
sessao. Ambos, os topicos e o JSON sao derivados de ALUNO no main.cpp; o
secrets.h guarda so a senha. A ACL deve autorizar escrita em
inatel/<id>/dados e inatel/<id>/status, inclusive para o Last Will.
