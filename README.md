# Monitor de ocupação IoT

Projeto do treinamento IoT: **ESP32 DEVKIT V1 (ESP-WROOM-32)** e **três
HC-SR04**, um por vaga, com filtragem, detecção de ocupação e comunicação MQTT.

## Estado atual


Semana 1 e 2 concluida. Em 07/12/2026, o firmware para 3 sensores foi testado, com integração
ESP -> broker -> coletor(171 mensagens válidas).
O serviço agora roda em Docker com ACL, já existindo um coletor. 
E no momento a semana 3 está em andamento.

Detalhes em [estado atual](docs/estado-atual.md) e
[plano de testes](docs/plano-de-testes.md).

## Hardware e parâmetros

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

## Estrutura

| Pasta | Conteúdo |
| --- | --- |
| `firmware/` | Projeto PlatformIO: `src/main.cpp` e `include/secrets.example.h` |
| `docs/` | Contrato MQTT, estado atual, plano de testes e guia do firmware |
| `docs/evidencias/` | Prints e fotos dos ensaios |
| `docs/hardware/` | Projeto manual do KiCad, PDF do esquema e ERC |
| `broker/` | Mosquitto em Docker: `mosquitto.conf`, `acl`, `docker-compose.yml` e `passwd.example` |
| `servidor/` | Coletor Python (`coletor.py`), acesso ao MySQL (`db.py`) e API FastAPI (`api.py`) |
| `banco/` | `schema.sql` do MySQL (tabelas `dispositivos` e `leituras`) |
| `grafana/` | Orientações para as próximas semanas |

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
