# Servidor — coletor MQTT (semana 2)

O `coletor.py` assina `inatel/miguelr/dados` como `leitor-miguelr` (usuário só
de leitura), valida cada mensagem e registra o resultado no log. Por enquanto a
mensagem válida só é registrada; a gravação no MySQL entra na semana 3 e a API
FastAPI na semana 4. Roda direto na VM, ao lado do broker em Docker.

## Como rodar (na VM)

Primeira vez:

```bash
cd ~/projeto-iot-miguelr/servidor
python3 -m venv .venv          # no Ubuntu pode exigir: sudo apt install python3-venv
source .venv/bin/activate
pip install -r requirements.txt
cp .env.example .env
nano .env                      # preencher MQTT_SENHA com a senha do leitor-miguelr
```

Nas próximas vezes:

```bash
cd ~/projeto-iot-miguelr/servidor
source .venv/bin/activate      # o terminal passa a mostrar (.venv)
python coletor.py
```

O `.env` e a `.venv` ficam fora do Git; o modelo da configuração é o
`.env.example`.

| Variável | Valor |
| --- | --- |
| `MQTT_HOST` | `localhost` (o coletor roda na mesma VM do broker) |
| `MQTT_PORT` | `1883` |
| `MQTT_USUARIO` | `leitor-miguelr` |
| `MQTT_SENHA` | senha do leitor (só no `.env`) |
| `MQTT_TOPICO` | `inatel/miguelr/dados` |

## O que a validar() recusa

Cada recusa aparece no log como `WARNING Descartada (motivo): mensagem`.

| Motivo no log | Exemplo |
| --- | --- |
| `JSON invalido` | `isso nao e json` |
| `JSON nao e um objeto` | `[1, 2]` |
| `campo faltando: ...` | sem `dispositivo`, `projeto` ou `leituras` |
| `leituras vazio ou nao e um objeto` | `"leituras": {}` |
| `grandeza desconhecida: ...` | `ocupdo_1` |
| `... nao e numerico: ...` | `"distancia_cm_1": "perto"`, ou `true` |
| `... nao e um numero finito` | `NaN`, `Infinity` |
| `... fora da faixa: ...` | `distancia_cm_N` fora de 2 a 400; `ocupado_N` fora de 0 a 1 |
| `... deve ser 0 ou 1: ...` | `"ocupado_1": 0.5` |

Grandezas aceitas: `distancia_cm_1` a `distancia_cm_3` (2 a 400 cm) e
`ocupado_1` a `ocupado_3` (0 ou 1), conforme o
[contrato MQTT](../docs/contrato-mqtt.md).

## Reconexão

O `loop_forever()` do paho reconecta sozinho quando a conexão cai, por exemplo
num `docker compose restart` do broker. Mas, ao reconectar, o broker começa
uma sessão nova, sem as inscrições anteriores.

Por isso a inscrição (`subscribe`) fica **dentro do `on_connect`** (a função
`ao_conectar`), que roda a cada conexão, inclusive nas reconexões. Se ela
ficasse no programa principal, depois do `connect()`, seria feita só uma vez:
após um restart do broker, o coletor ficaria conectado sem receber nada.

Teste de 06/12: o coletor reconectou 1 s depois do restart e voltou a receber
e validar mensagens (ver [plano de testes](../docs/plano-de-testes.md), caso 7).

## Armadilhas

- **paho-mqtt 1.x x 2.x:** a maioria dos exemplos da internet é da versão 1,
  que cria o cliente e os callbacks de outro jeito. Na 2.x é obrigatório
  `mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, ...)`, e `on_connect` e
  `on_disconnect` recebem 5 parâmetros. A versão está fixada no
  `requirements.txt`.
- **`.env` não vem pelo `git pull`:** em uma VM nova, ele precisa ser criado a
  partir do `.env.example`. Sem ele, o coletor falha logo no início ao ler a
  porta (`int(None)`).
- **`True`/`False` contam como número no Python:** por isso a `validar()`
  recusa booleanos antes do teste numérico; senão `"ocupado_1": true` passaria.
- **`json.loads` aceita `NaN` e `Infinity`:** e qualquer comparação com `NaN`
  dá falso, então ele passaria pelo teste de faixa; daí o `math.isfinite`.
- **Um erro dentro de um callback derruba o coletor:** no paho 2, por padrão,
  uma exceção no `on_message` encerra o `loop_forever()`.
