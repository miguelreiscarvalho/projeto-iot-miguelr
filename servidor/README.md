# Servidor — coletor MQTT e API (semanas 2 a 4)

O `coletor.py` assina `inatel/miguelr/dados` como `leitor-miguelr` (usuário só
de leitura), valida cada mensagem e registra o resultado no log. Cada mensagem
válida também é gravada no MySQL (semana 3, ver [banco](../banco/README.md));
a API FastAPI (`api.py`, semana 4) lê o mesmo banco e responde em JSON. Tudo
roda direto na VM, ao lado do broker em Docker.

## Como rodar (na VM)

Primeira vez:

```bash
cd ~/projeto-iot-miguelr/servidor
python3 -m venv .venv          # no Ubuntu pode exigir: sudo apt install python3-venv
source .venv/bin/activate
pip install -r requirements.txt
cp .env.example .env
nano .env                      # preencher MQTT_SENHA (leitor-miguelr) e DB_SENHA (ctiot_app)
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
| `DB_HOST` | `127.0.0.1` (TCP; o `ctiot_app` não vale pelo socket) |
| `DB_PORT` | `3306` |
| `DB_USUARIO` | `ctiot_app` (só `SELECT` e `INSERT`) |
| `DB_SENHA` | senha do `ctiot_app` (só no `.env`) |
| `DB_NOME` | `ctiot` |

## Gravação no MySQL

O `db.py` concentra o acesso ao banco: `conectar()` (lê as variáveis `DB_*`),
`obter_dispositivo_id()` (busca o id pelo nome e cadastra se não existir) e
`gravar_leituras()` (uma linha por grandeza, todas com o mesmo `recebido_em`,
um `commit` por mensagem). Todas as consultas são parametrizadas (`%s`), nunca
montadas com f-string.

No `coletor.py`, a função `gravar()` é chamada só para mensagem **válida**.
Se o MySQL falhar (por exemplo, `sudo systemctl stop mysql`), o erro é
registrado como `ERROR Erro no MySQL, mensagem nao gravada` e o coletor segue
vivo; na mensagem seguinte ele tenta reconectar (`Conectado ao MySQL`). A
mensagem que chegou durante a queda é perdida, porque não há fila.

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

## API (semana 4)

`api.py` (FastAPI), porta 8000, usa o mesmo `db.py` e o usuário `ctiot_app`
(só leitura na prática: `SELECT`).

```bash
cd ~/projeto-iot-miguelr/servidor
source .venv/bin/activate
uvicorn api:app --host 0.0.0.0 --port 8000
```

O `--host 0.0.0.0` é obrigatório: o Grafana chama a API de dentro de um
container, onde `localhost` é o próprio container. Documentação automática em
`http://IP-DA-VM:8000/docs`.

| Endpoint | Devolve |
| --- | --- |
| `GET /api/dispositivos` | dispositivos cadastrados |
| `GET /api/dispositivos/{nome}/ultima` | última leitura de cada grandeza, com `recebido_em` e `idade_s` (a idade da mais nova também vem no topo). Parâmetro opcional `max_idade_s`: leituras mais velhas que esse valor não vêm em `leituras` (o dashboard usa `max_idade_s=30` para mostrar "sem dados" nos painéis de estado e distância); o `idade_s` do topo continua sendo o da mais nova |
| `GET /api/dispositivos/{nome}/leituras?grandeza=ocupado_1&horas=24` | pares horário e valor no período |
| `GET /api/dispositivos/{nome}/resumo?horas=24` | mínimo, máximo, média e quantidade por grandeza; nas `ocupado_N`, também `pct_ocupado` |

- `horas` vai de 1 a 168; fora disso, **422**. `grandeza` só aceita
  `distancia_cm_1..3` e `ocupado_1..3` (senão, 422).
- Dispositivo inexistente: **404**. Banco fora do ar: **503**.
- Horários em ISO 8601 com fuso (`-03:00`). O banco guarda a hora da VM
  (America/Sao_Paulo); a API acrescenta o fuso.

## Como serviço (systemd)

Para não depender de terminais abertos, a API e o coletor têm unidades do
systemd em `servidor/systemd/` (`iot-api.service` e `iot-coletor.service`),
com `Restart=on-failure`. Instalação na VM:

```bash
sudo cp servidor/systemd/iot-api.service servidor/systemd/iot-coletor.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now iot-api iot-coletor
systemctl status iot-api iot-coletor --no-pager
journalctl -u iot-coletor -n 20 --no-pager
```

- Antes de ligar o serviço, pare o coletor/API que estiverem rodando em
  terminal: dois coletores com o mesmo `client_id` derrubam um ao outro no
  broker, e a porta 8000 não pode ter dois processos.
- As unidades usam o usuário `miguel`, o `.venv` e o `.env` da pasta
  `servidor/`; se o repositório for movido, ajustar os caminhos.
- `enable` faz os dois iniciarem com a VM. Se o broker ainda não estiver pronto
  no boot, o coletor sai com erro e o systemd tenta de novo a cada 5 s.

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
  uma exceção no `on_message` encerra o `loop_forever()`. Por isso o
  `gravar()` captura `mysql.connector.Error`.
- **Relógio da VM:** o `recebido_em` vem de `datetime.now()` da VM. Se o
  relógio estiver errado, as consultas por horário também ficam erradas;
  confira `timedatectl` antes de provar.
