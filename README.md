# Monitor de ocupação IoT

Projeto em desenvolvimento do treinamento IoT: **ESP32 DEVKIT V1 (ESP-WROOM-32)**
e **um HC-SR04**, com filtragem, detecção de ocupação e comunicação MQTT.

## Estado atual

Há leituras reais de distância, alternância LIVRE/OCUPADO e mensagens recebidas
no MQTT Explorer. O teste básico de Last Will após cortar a alimentação e o
retorno do status online ao religar foram observados. A regularidade de 10 s,
a latência de publicação por mudança, a recuperação de quedas de Wi-Fi/broker e
os controles de acesso ainda precisam de validação específica.

O Mosquitto utilizado nos testes roda como serviço na VM. A migração para Docker,
o coletor, MySQL, FastAPI e Grafana ainda não foram desenvolvidos neste projeto.
Consulte [o estado atual e suas limitações](docs/estado-atual.md).

## Hardware e parâmetros

| Item | Configuração |
| --- | --- |
| Placa PlatformIO | `esp32doit-devkit-v1` |
| TRIG | GPIO18 |
| ECHO | GPIO19, após divisor |
| Divisor montado | 1 kΩ + 330 Ω em série; 2 kΩ da saída ao GND |
| Aquisição | Janela de 500 ms, cinco tentativas separadas por pelo menos 65 ms |
| Filtro | Mediana de cinco leituras válidas; janela incompleta é descartada |
| Histerese | Ocupa ≤30 cm; libera ≥40 cm |
| Confirmações no código atual | **5** |
| Publicação prevista | A cada 10 s desde o último envio aceito e nas mudanças confirmadas |

**Divergência:** o manual exige três confirmações. O teste físico inicial utilizou
três; a alteração posterior para cinco não tem justificativa experimental
estabelecida. Os limiares precisam ser calibrados na instalação final.

O divisor foi ensaiado em tensão contínua. As fotografias mostram 4,73 V na
entrada e 2,84 V na saída; os picos reais do ECHO ainda não foram medidos.
Não conecte o ECHO de 5 V diretamente ao GPIO19.

O [projeto KiCad criado manualmente](hardware/README.md) representa as conexões.
J2 é uma interface lógica; seus números não são a posição física dos headers da
DEVKIT. O PCB ainda não tem layout desenvolvido.

## Compilar e testar

Abra a pasta **firmware/** como projeto PlatformIO. No terminal dessa pasta:

```powershell
python -m platformio run -e esp32dev
python -m platformio run -e simulado
python test/run_host.py
```

O ambiente simulado compila para ESP32 com dados sintéticos; executá-lo ainda
exige placa. Os testes host executam no computador com Python e g++.
No Windows, o script também reconhece o compilador de teste do PlatformIO:

```powershell
python -m platformio pkg install --global --tool platformio/toolchain-gccmingw32
```

`CXX` permite escolher outro compilador. Para upload e monitor serial:

```powershell
python -m platformio run -e esp32dev -t upload
python -m platformio device monitor -b 115200
```

Nenhum upload é feito automaticamente ao compilar ou alterar credenciais.

## Configuração local de Wi-Fi e MQTT

1. Copie `firmware/include/secrets.example.h` para `secrets.h` na mesma pasta.
2. Preencha somente na cópia o SSID, senha do Wi-Fi, IPv4 do broker e senha MQTT.
3. Ative `REDE_CONFIGURADA`. Ajuste `ALUNO` em `configuracao.h` para seu id.
4. O usuário padrão é `esp-<ALUNO>`. Para um login já existente no broker, defina
   a macro opcional `MQTT_USERNAME` somente em `secrets.h`.
5. Confira a ACL dos tópicos `inatel/<id>/dados` e `inatel/<id>/status`; recompile
   e faça upload. Sem `secrets.h`, o projeto compila com a rede desabilitada.

A publicação não inclui credenciais reais, `.env`, arquivos de senhas do broker,
dados dos serviços nem binários do firmware. Um binário compilado com credenciais
pode contê-las. O `.gitignore` protege esses arquivos; confira sempre o índice
Git antes de novos commits.

## Estrutura

| Pasta | Conteúdo |
| --- | --- |
| `firmware/` | Sensor, lógica, rede, configuração e testes host |
| `hardware/MonitorOcupacao/` | Projeto manual do KiCad, PDF do esquema e ERC |
| `docs/` | Contrato MQTT, estado atual, registros históricos e relatório |
| `docs/relatorio-overleaf/` | Fontes LaTeX, imagens e prévia do relatório parcial |
| `docs/relatorio-iot-overleaf.zip` | Pacote de fontes para importar no Overleaf |
| `broker/`, `servidor/`, `banco/`, `grafana/` | Orientações para etapas futuras |

## Decisões e limites

- Estado inicial indefinido, até completar as confirmações; falhas ou leituras
  na banda de histerese interrompem a sequência de confirmação.
- Nenhuma telemetria com distância inválida ou antiga. Status online indica
  sessão MQTT, não saúde do sensor.
- AsyncMqttClient/AsyncTCP evita espera de conexão no loop. É uma escolha
  diferente do PubSubClient indicado no PDF geral e permanece documentada.
- ArduinoJson monta o payload; dados com QoS 0 e sem retenção; status online e
  Last Will offline retidos. Aceitação na fila não confirma entrega.
- Sem histórico persistente de transições durante indisponibilidade.
- O loop usa captura de ECHO por interrupção e timers; não garante tempo real.

Os documentos antigos retratam etapas anteriores. O [estado atual](docs/estado-atual.md)
e o [registro de publicação](docs/publicacao.md) identificam o que foi verificado
nesta versão, sem declarar concluídos os testes ainda pendentes.
