# Contrato MQTT - adaptado para ESP32

Configure o mesmo <id> no firmware, broker, coletor e API. Exemplo ilustrativo:

| Campo | Valor |
| --- | --- |
| id do aluno | aluno1 (substituir) |
| dispositivo e client ID | esp32-aluno1 |
| usuario do dispositivo | esp-aluno1 |
| topico de dados | inatel/aluno1/dados |
| topico de status | inatel/aluno1/status |
| projeto | ocupacao |

Dados: QoS 0, nao retidos, a cada 10 s desde o ultimo envio e na mudanca
confirmada. Tambem envia apos a reconexao quando ha medida valida recente.

```json
{"dispositivo":"esp32-aluno1","projeto":"ocupacao","leituras":{"distancia_cm":37.2,"ocupado":1}}
```

distancia_cm e numerico, entre 2 e 400 cm. ocupado e inteiro 0 ou 1.
Nao ha timestamp inventado pelo ESP; o coletor futuro marcara o recebimento.
Na falha do sensor nao se envia zero, NaN, null, -1 ou valor antigo.

Status: texto simples `online` ao conectar e Last Will `offline`, ambos retidos.
Keepalive de 15 s; offline nao e instantaneo ao tirar a energia: depende de o
broker detectar a perda da sessao. Nao usamos desligamento gracioso como teste
do Last Will. A implementacao nao armazena historico offline.

QoS 0 nao confirma entrega. Sucesso de publish significa entrada na fila local;
uma mensagem ainda pode ser perdida em uma queda. Falha ao enfileirar tenta
novamente apos 1 s, sem atrasar medicao. O estado confirmado mais recente tem
prioridade; nao se promete entregar cada transicao durante indisponibilidade.

## Simular futuramente pelo terminal

Com broker configurado na etapa 2, use um cliente autorizado e publique exatamente
o JSON acima no topico de dados. Nao cole senhas na linha de comando ou no Git.
Identifique evidencias de simulacao separadamente das leituras fisicas.

## Usuario local opcional

O padrao continua esp-<ALUNO>. Caso o broker de desenvolvimento ja use outro
login, defina MQTT_USERNAME exclusivamente em include/secrets.h; sem essa
macro, o firmware deriva o usuario do identificador. A ACL deve autorizar os
topicos inatel/<id>/dados e inatel/<id>/status, inclusive o Last Will.
O client ID, os topicos e o JSON continuam derivados de ALUNO.
