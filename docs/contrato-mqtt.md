# Contrato MQTT - adaptado para ESP32

Configure o mesmo <id> no firmware, broker, coletor e API. Exemplo ilustrativo:

| Campo | Valor |
| --- | --- |
| id do aluno | miguelr |
| dispositivo e client ID | esp32-miguelr |
| usuario do dispositivo | esp-miguelr |
| topico de dados | inatel/miguelr/dados |
| topico de status | inatel/miguelr/status |
| projeto | ocupacao |

Dados: QoS 0, nao retidos, a cada 10 s desde o ultimo envio e na mudanca
confirmada. Tambem envia apos a reconexao quando ha medida valida recente.

```json
{"dispositivo":"esp32-miguelr","projeto":"ocupacao","leituras":{"distancia_cm":37.2,"ocupado":1}}
```

distancia_cm e numerico, entre 2 e 400 cm. ocupado e inteiro 0 ou 1.
Nao ha timestamp inventado pelo ESP; o coletor futuro marcara o recebimento.
Na falha do sensor nao se envia zero, NaN, null, -1 ou valor antigo.

Status: texto simples `online` ao conectar e Last Will `offline`, ambos retidos.
Keepalive de 15 s; offline nao e instantaneo ao tirar a energia: depende de o
broker detectar a perda da sessao. Nao usamos desligamento gracioso como teste
do Last Will. A implementacao nao armazena historico offline.

QoS 0 nao confirma entrega. Sucesso de publish significa que a mensagem foi
escrita no socket; ainda pode ser perdida em uma queda. Se o envio falhar, nova
tentativa apos 1 s, sem atrasar a medicao. O estado confirmado mais recente tem
prioridade; nao se promete entregar cada transicao durante indisponibilidade.

## Usuario e client ID

O usuario no broker e sempre esp-<ALUNO> (esp-miguelr) e o client ID e
esp32-<ALUNO> (esp32-miguelr). Sao coisas diferentes: o usuario e o login
conferido pelo arquivo de senhas e pela ACL; o client ID apenas identifica a
sessao. Ambos, os topicos e o JSON sao derivados de ALUNO no main.cpp; o
secrets.h guarda so a senha. A ACL deve autorizar escrita em
inatel/<id>/dados e inatel/<id>/status, inclusive para o Last Will.
