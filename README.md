# Monitor de ocupação IoT

Projeto final do treinamento CTIoT (Inatel). Um **ESP32** com **três sensores
ultrassônicos HC-SR04** (um por vaga) mede a distância, decide se cada vaga
está **LIVRE** ou **OCUPADA** e publica por **MQTT**. Um coletor em Python grava
no **MySQL**, uma **API FastAPI** serve os dados e um dashboard no **Grafana**
mostra o estado, a distância, a linha do tempo e o percentual do tempo ocupado.

## Estado atual

Semanas 1 a 5 em funcionamento: firmware de 3 vagas testado na placa (07/12),
broker Mosquitto em Docker com autenticação e ACL, coletor com validação e
gravação no MySQL, API com os 4 endpoints (422, 404, horários com fuso) e
Grafana com o dashboard carregado por arquivo. Faltam as provas com dados reais
de ponta a ponta e os casos de teste pendentes (veja o
[plano de testes](docs/plano-de-testes.md)).

Detalhes em [estado atual](docs/estado-atual.md).

## Arquitetura

```text
HC-SR04 x3 --> ESP32 --MQTT--> Mosquitto (Docker) --> coletor.py --> MySQL
 (divisor)     (Wi-Fi)         inatel/miguelr/dados     (valida)        |
                                                                        v
                                 Grafana (Docker) <--HTTP-- API FastAPI :8000
                                 plugin Infinity            /api/dispositivos/...
```

| Camada | Onde roda | Quem fala com quem |
| --- | --- | --- |
| Sensores e firmware | ESP32 | publica `inatel/miguelr/dados` (usuário `esp-miguelr`) |
| Broker | Docker, na VM | autenticação e ACL por usuário |
| Coletor | Python, na VM | assina como `leitor-miguelr`, grava com `ctiot_app` |
| Banco | MySQL 8.4, na VM | só `127.0.0.1`; `ctiot_app` com `SELECT` e `INSERT` |
| API | Uvicorn, na VM | lê o banco; Grafana chama por HTTP |
| Dashboard | Docker, na VM | lê **só a API**, nunca o banco |

Cada camada pode ser testada sozinha: o ESP publica? o coletor recebe? o banco
tem a linha? a API responde? o Grafana mostra?

## Lista de materiais

- 1 ESP32 DEVKIT V1 (ESP-WROOM-32) e cabo USB.
- 3 sensores HC-SR04 (5 V).
- 3 divisores de tensão no ECHO: 1 kΩ + 330 Ω em série e 2 kΩ ao GND (um jogo
  de 3 resistores por sensor).
- Protoboard e jumpers.
- Computador com VS Code + PlatformIO e uma VM Ubuntu (VirtualBox) com Docker,
  Python 3 e MySQL.

## Esquema de ligação e parâmetros

| Item | Configuração |
| --- | --- |
| Placa PlatformIO | `esp32doit-devkit-v1` |
| Vaga 1 | TRIG GPIO18, ECHO GPIO19 |
| Vaga 2 | TRIG GPIO21, ECHO GPIO22 |
| Vaga 3 | TRIG GPIO15, ECHO GPIO23 |
| Divisor (um por ECHO) | 1 kΩ + 330 Ω em série; 2 kΩ da saída ao GND |
| Aquisição | `pulseIn()` em rodízio, um disparo a cada 33 ms; cada sensor a cada ~100 ms |
| Filtro | Mediana de 5 leituras por vaga, a cada ~500 ms; uma leitura inválida invalida a medida |
| Histerese | Ocupa ≤ 30 cm; libera ≥ 40 cm (limiares conferidos na maquete em 07/12) |
| Confirmações | 3 medidas seguidas, por vaga |
| Publicação | A cada 10 s, na mudança de estado e após reconectar |

Os divisores foram ensaiados em tensão contínua: saídas de 2,84 V, 2,75 V e
2,73 V. O pico do pulso real do ECHO não foi medido (sem osciloscópio). Nunca
conecte o ECHO de 5 V diretamente ao ESP32.

O GPIO15 participa do boot do ESP32; por isso é usado como TRIG (saída).

O [projeto KiCad](docs/hardware/README.md) representa as conexões da vaga 1;
as outras duas são iguais, com os pinos da tabela acima.

Foto da montagem com os 3 sensores e os 3 divisores:
[`docs/evidencias/lab-2026-12-07/1.1-montagem-3-divisores.jpg`](docs/evidencias/lab-2026-12-07/1.1-montagem-3-divisores.jpg).

## Mensagem MQTT

Tópico `inatel/miguelr/dados`, QoS 0, sem retenção:

```json
{"dispositivo":"esp32-miguelr","projeto":"ocupacao",
 "leituras":{"distancia_cm_1":155.2,"ocupado_1":0,"distancia_cm_2":20.1,"ocupado_2":1}}
```

Uma vaga com medida inválida ou estado ainda indefinido fica fora da mensagem
(no exemplo, a vaga 3). Status `online`/`offline` (Last Will), retidos, em
`inatel/miguelr/status`. Contrato completo em
[contrato-mqtt.md](docs/contrato-mqtt.md).

## Compilar e testar

Abra a pasta **firmware/** como projeto PlatformIO. No terminal dessa pasta:

```powershell
python -m platformio run -e esp32dev
```

Compilar não exige que a placa esteja conectada. Para enviar o programa ao
ESP32 e acompanhar as mensagens no monitor serial:

```powershell
python -m platformio run -e esp32dev -t upload
python -m platformio device monitor -b 115200
```

O serial mostra uma linha por medida, por exemplo:
`Vaga 1: 155.2 cm LIVRE | Vaga 2: invalida | Vaga 3: 20.1 cm OCUPADO`.

## Configuração local de Wi-Fi e MQTT

1. Copie `firmware/include/secrets.example.h` para `secrets.h` na mesma pasta.
2. Preencha somente na cópia o SSID, senha do Wi-Fi, IPv4 do broker e senha MQTT.
3. Ative `REDE_CONFIGURADA`. Ajuste `ALUNO` no início de `firmware/src/main.cpp`.
4. O usuário no broker é sempre `esp-<ALUNO>` (aqui, `esp-miguelr`), derivado
   no código. Não confundir com o client ID `esp32-<ALUNO>`. A senha desse
   usuário vai em `MQTT_PASSWORD`.
5. Confira a ACL dos tópicos `inatel/<id>/dados` e `inatel/<id>/status`; recompile
   e faça upload. Sem `secrets.h`, o projeto compila com a rede desabilitada.

O repositório não inclui credenciais reais, `.env`, arquivos de senhas do
broker, dados dos serviços nem binários do firmware (um binário compilado pode
conter as credenciais). O `.gitignore` protege esses arquivos; confira sempre o
índice Git antes de novos commits.

## Como executar cada parte

Ordem usada na VM (cada parte tem um README com os detalhes):

1. **Broker** ([broker/README.md](broker/README.md)): `docker compose up -d`
   em `broker/`, com `passwd` criado a partir do `passwd.example`.
2. **Banco** ([banco/README.md](banco/README.md)): `sudo mysql < banco/schema.sql`
   e criar o usuário `ctiot_app` (só `SELECT` e `INSERT`).
3. **Coletor** ([servidor/README.md](servidor/README.md)):
   `cd servidor && source .venv/bin/activate && python coletor.py`.
4. **API**: `uvicorn api:app --host 0.0.0.0 --port 8000` (na mesma pasta e
   venv); documentação em `http://IP-DA-VM:8000/docs`.
5. **Grafana** ([grafana/README.md](grafana/README.md)): `docker compose up -d`
   em `grafana/`, depois abrir `http://IP-DA-VM:3000`.
6. **Firmware**: gravar o ESP32 (seção acima) com o IP da VM no `secrets.h`.

O broker e o Grafana voltam sozinhos quando a VM liga (`restart:
unless-stopped`). O coletor e a API também podem rodar como serviços do systemd
(`servidor/systemd/`, instalação em [servidor/README.md](servidor/README.md)),
habilitados para iniciar com a VM.

## Dashboard

O dashboard **Monitor de ocupação** (`grafana/dashboard.json`, carregado por
arquivo) atualiza a cada 5 s: estado LIVRE (verde) / OCUPADO (vermelho) por
vaga, distância atual, idade da última leitura (vermelho e **SEM DADOS** depois
de 30 s), percentual do tempo ocupado em 24 h e a linha do tempo dos estados.
Print: [`docs/evidencias/semana5-2026-12-14/`](docs/evidencias/semana5-2026-12-14/).

## Resultados dos testes

Os 10 casos do manual e as provas de cada semana estão no
[plano de testes](docs/plano-de-testes.md), com resultado e evidência. Resumo:

- **OK:** ocupar, liberar, passagem rápida, sensor desconectado, Wi-Fi que cai,
  Last Will, acesso sem permissão, mensagem inválida, periodicidade de 10 s,
  independência entre vagas, gravação no MySQL, consultas, API (422 e 404).
- **Parcial:** broker reiniciado (coletor OK; ESP durante o `restart` não
  testado); "sem dados" no Grafana.
- **Pendente:** superfície macia (caso 4), VM reiniciada (caso 10) e a prova
  do fluxo completo com dados reais do ESP no dashboard.

## Problemas encontrados

- **Sensores 2 e 3 só davam "Janela inválida":** fios em fileiras erradas da
  protoboard. O VIN solto também deixou as 3 vagas `invalida` (07/12).
- **Divisor do sensor 3 com 3,20 V:** faltava o resistor de 330 Ω; corrigido
  para 2,73 V antes de ligar ao ESP.
- **Vaga 2 ocupada a ~31 cm:** ficava dentro da banda de histerese e não
  ocupava; a maquete foi reposicionada (ocupada ~26 cm).
- **Wi-Fi do laboratório não entregava IP à VM em Bridge:** usado o hotspot do
  celular.
- **Mosquitto em Docker:** o container roda como uid 1883 (precisa de `chown`
  em `passwd`, `acl`, `data`, `log`); montar um arquivo inexistente cria uma
  pasta; a ACL nega em silêncio.
- **paho-mqtt 1.x x 2.x:** a maioria dos exemplos usa a versão 1; na 2.x o
  cliente e os callbacks mudam (versão fixada no `requirements.txt`).
- **`.env`/MySQL:** o usuário `ctiot_app` foi criado para TCP (`127.0.0.1`), não
  para o socket.
- **Relógio da VM errado:** afeta o `recebido_em` e as consultas por horário;
  corrigido com fuso `America/Sao_Paulo` e NTP.
- **Picos isolados de eco distante** (234–253 cm) com a vaga livre; não mudam o
  estado, mas aparecem na distância.
- **Botão "Compile" do VS Code** é de outra extensão e dá "Arduino.h: No such
  file"; usar `python -m platformio run`.

## Limitações do sensor

- Mede a distância até o objeto **mais próximo** dentro do cone do sensor: uma
  mão ou um objeto lateral pode ser lido como carro.
- Superfícies macias, inclinadas ou muito finas refletem mal o ultrassom (caso
  4 não testado); a velocidade do som varia com a temperatura.
- Alcance usado: 2 a 400 cm; fora disso a medida é inválida.
- Os limiares de 30/40 cm foram calibrados numa **maquete de bancada**; numa
  vaga real seriam recalibrados.

## Estrutura

| Pasta | Conteúdo |
| --- | --- |
| `firmware/` | Projeto PlatformIO: `src/main.cpp` e `include/secrets.example.h` |
| `docs/` | Contrato MQTT, estado atual, plano de testes e guia do firmware |
| `docs/evidencias/` | Prints e fotos dos ensaios |
| `docs/hardware/` | Projeto manual do KiCad, PDF do esquema e ERC |
| `broker/` | Mosquitto em Docker: `mosquitto.conf`, `acl`, `docker-compose.yml` e `passwd.example` |
| `servidor/` | Coletor Python (`coletor.py`), acesso ao MySQL (`db.py`) e API FastAPI (`api.py`) |
| `banco/` | `schema.sql` e `consultas.sql` do MySQL (tabelas `dispositivos` e `leituras`) |
| `grafana/` | Grafana em Docker, fonte Infinity e `dashboard.json` |

## Decisões e limites

- **Leitura com `pulseIn()`**, conteúdo do curso, com espera máxima de 25 ms.
  O loop não usa `delay()`: cada leitura acontece quando chega a hora dela
  (`millis()`).
- **Rodízio entre os sensores** para caber 5 leituras de cada um em ~500 ms
  sem que um dispare enquanto o outro espera o eco. Em 07/12, os sensores 2 e
  3, montados lado a lado, não mostraram interferência.
- **Uma mensagem com as 3 vagas**, com grandezas `distancia_cm_N` e
  `ocupado_N`, para caber no banco de "uma linha por grandeza". Formato a
  confirmar com o instrutor.
- Estado inicial indefinido até completar as confirmações; medidas inválidas
  ou na banda de histerese reiniciam a sequência de confirmação.
- Nenhuma telemetria com distância inválida, antiga ou inventada. Status
  online indica sessão MQTT, não saúde dos sensores.
- MQTT com PubSubClient, a biblioteca indicada no escopo geral. A conexão é
  síncrona: com a VM inacessível, cada tentativa (a cada 5 s) pode parar o
  loop por alguns segundos. Na queda do Wi-Fi testada, a medição ficou
  suspensa por ~55 s até o ESP detectar a perda da rede; como não há histórico
  sem rede, nada que seria enviado se perde, e a reconexão foi automática.
- ArduinoJson monta o payload; distância com 1 casa decimal.
- Os limiares de 30/40 cm foram conferidos na maquete em 07/12: vaga livre a
  ~52 cm e ocupada a ~26 cm, com folga dos dois lados da histerese. Numa vaga
  real (sensor no teto, carro a ~1–2 m), precisariam ser recalibrados com o
  mesmo critério.
