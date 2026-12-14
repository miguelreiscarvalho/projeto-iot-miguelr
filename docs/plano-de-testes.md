# Plano de testes e evidências

Cada caso registra como foi provocado, o resultado obtido e a evidência, como
pede o manual (seção 5). Compilar não é testar: os resultados abaixo vêm da
placa em bancada.

**Sessão de 03/12/2026:** firmware do commit `4412fb3` (código idêntico ao de
`2f01159`), que lê **somente o sensor 1** (D18/D19). Os sensores 2 e 3 foram
checados trocando temporariamente os pinos no código, sem commit.

**Sessão de 07/12/2026:** firmware de 3 vagas, commit `dc6ad00`, com o broker
em Docker e o coletor rodando. Horários do relógio da VM, que estava ~1 h
05 min adiantado.

Evidências em `docs/evidencias/`: `lab-2026-12-03/` (prints e fotos da
bancada), `divisor-sensor1/` (montagem de 13/11), `broker-2026-12-04/` (broker
em Docker e controle de acesso), `coletor-2026-12-06/` (coletor e validação),
`lab-2026-12-07/` (firmware de 3 vagas integrado ao broker Docker e ao
coletor) e `semana3-2026-12-13/` (gravação no MySQL e consultas), `semana4-2026-12-13/` (API)
e `semana5-2026-12-14/` (Grafana) e `semana6-2026-12-14/` (serviços systemd). Os vídeos completos dos
ensaios ficam fora do repositório.

## Semana 1: provas de montagem

| Caso | Como provocar / esperado | Resultado obtido | Evidência |
| --- | --- | --- | --- |
| ECHO protegido | Medir cada divisor em tensão contínua antes de ligar ao ESP / saída abaixo de 3,3 V | Sensor 1: 4,73 V → 2,84 V (13/11). Sensor 2: saída 2,75 V. Sensor 3: saída 2,73 V, depois de corrigir o divisor (antes dava 3,20 V, com o resistor de 330 Ω fora do circuito). Entrada dos divisores 2 e 3 não medida. **Pico do pulso real do ECHO não medido** (sem osciloscópio) | `divisor-sensor1/medicao-divisor.jpeg`, `lab-2026-12-03/sensor2-divisor-saida-2v75.png`, `sensor3-divisor-saida-2v73.png`, `sensor3-divisor-antes-correcao-3v20.png` |
| Régua | Objeto a distâncias conhecidas / erro pequeno | Sensor 1 (13/11): +0,5 a +2,0 cm. Sensores 2 e 3 (03/12): no máximo ±0,6 cm, de 5 a 50 cm. Medições pontuais, sem repetição | Tabela em [estado-atual.md](estado-atual.md) |
| Sensores 2 e 3 na fiação final | Ligar cada sensor nos seus pinos / medianas válidas | Primeiro deram só "Janela inválida": fios em fileiras erradas da protoboard. Corrigido; os três módulos e os pinos do ESP estavam bons. | Registro na sessão de 03/12; montagem final em `lab-2026-12-07/1.1-montagem-3-divisores.jpg` |
| Posição final e limiares | Medir cada vaga livre e ocupada na maquete / limiares entre os dois | OK (07/12). Livre ~52 cm (51,3–52,7) e ocupada ~26 cm (25,9–26,2) nas 3 vagas. Limiares de 30/40 cm mantidos: livre ~11 cm acima de 40 e ocupada ~4 cm abaixo de 30. Antes do ajuste, a vaga 2 ocupada ficava a ~31 cm, dentro da banda, e não ocupava a partir de LIVRE | `lab-2026-12-07/2.3-final-3-vagas-livres.png`, `2.3-final-3-vagas-ocupadas.png` |

## Casos de teste do manual

| # | Caso | Como provocar / esperado | Resultado obtido | Evidência |
| --- | --- | --- | --- | --- |
| 1 | Ocupar | Aproximar objeto / OCUPADO em poucos segundos, publicado na hora | OK (03/12, 1 sensor). `ocupado: 1` publicado às 20:31:52, fora do ciclo de 10 s. **OK (07/12, 3 vagas):** OCUPADO na 3ª medida seguida ≤ 30 cm (~1 a 1,5 s), com publicação na mesma medida; coletor recebeu `ocupado_1` 0 → 1 com 0,98 s de intervalo (17:23:11). Aproximando devagar, a vaga ficou LIVRE de 36 a 32,7 cm (banda de histerese) | `3.2-ocupar-publicado-na-hora.jpg`; 07/12: vídeos fora do repositório |
| 2 | Liberar | Retirar objeto / LIVRE, publicado na hora | OK (03/12). `ocupado: 0` publicado às 20:32:20. **OK (07/12, 3 vagas):** OCUPADO mantido de 34,8 a 39,9 cm; LIVRE só na 3ª medida seguida ≥ 40 cm. Uma medida abaixo de 40 (ou `invalida`) no meio zera a contagem | `3.3-liberar-publicado-na-hora.jpg`; 07/12: vídeos fora do repositório |
| — | Independência entre vagas | Ocupar e liberar uma vaga de cada vez / as outras não mudam | OK (07/12). Ocupando só a vaga 1, as vagas 2 e 3 seguiram LIVRE; liberando só a 2, a 3 seguiu OCUPADO por ~1 min. **Sem interferência** entre os sensores 2 e 3, montados lado a lado: com a vaga 2 a ~22 cm, a 3 mediu ~52 cm, e vice-versa | Vídeos fora do repositório |
| 3 | Passagem rápida | Mão por menos de 1 s / não muda o estado | OK (03/12). Medianas isoladas de 11 a 13 cm com o estado mantido em LIVRE. 07/12: uma passagem na frente das vagas 2 e 3 (1 medida a 23,4 e 32,7 cm) não mudou o estado; a série de 5 passagens por vaga não foi feita | `3.4-passagem-rapida-estado-mantido.jpg` |
| 4 | Superfície macia | Almofada e inclinações / documentar limites | **Não realizado** | — |
| 5 | Sensor desconectado | Soltar o ECHO / leituras descartadas, telemetria suspensa | OK (03/12). "Janela inválida" em sequência e nenhuma publicação de 20:36:50 a 20:37:05; volta sozinho ao religar. Desconexão curta (~15 s) | `3.6-sensor-desconectado-janelas-invalidas.jpg`, `3.6-sensor-reconectado-volta-a-publicar.jpg` |
| — | Periodicidade | Objeto parado / publicação a cada 10 s | OK (03/12). Publicações de 10 em 10 s com a vaga livre e parada. **OK (07/12, 3 vagas):** intervalo de ~10,4 s no coletor (mediana de 171 mensagens). Os ~0,4 s a mais vêm do firmware, que confere o intervalo só ao fim de cada medida (~500 ms) | `3.1-periodicidade-10s.jpg`; 07/12: vídeo e log fora do repositório |
| 6 | Wi-Fi cai | Desligar o hotspot / ESP reconecta sozinho | OK (03/12): reconectou e voltou a publicar. Observado: medição suspensa por ~55 s logo após a queda, até o ESP detectar a perda da rede (sem histórico offline, nada que seria enviado se perde) | `4.1-wifi-caiu-medicao-suspensa.jpg`, `4.1-wifi-fora-medicao-retomada.jpg`, `4.1-wifi-reconectado-telemetria-enviada.jpg` |
| — | Last Will | Tirar a energia / `offline` retido; ao religar, `online` e dados | OK (03/12). `offline` retido às 20:59:49; `online` e dados de volta às 21:00:12 | `4.2-last-will-offline-retido.jpg`, `4.2-religado-online-e-dados.jpg` |
| 7 | Broker reiniciado | `docker compose restart` / ESP e coletor reconectam | **OK** (06/12 e 14/12). Em 14/12, com o ESP real ligado, `docker restart mosquitto-miguelr`: o dashboard seguiu atualizando, a idade da última leitura nunca passou de cerca de 7 s e o coletor continuou gravando 6 linhas por mensagem, sem reiniciar o serviço (ESP e coletor reconectam sozinhos). Coletor: desconectou às 19:55:50, reconectou sozinho às 19:55:51 e às 19:58:27 recebeu e validou mensagem nova (inscrição refeita no `on_connect`). ESP com o broker Docker: conecta e reconecta sozinho depois de cada troca de rede (07/12). | `coletor-2026-12-06/03-restart-coletor-reconecta.png`, `coletor-2026-12-06/04-restart-inscricao-refeita.png`, `semana6-2026-12-14/05` a `07` |
| 8 | Acesso sem permissão | Sem usuário; publicar com `leitor-<id>` / recusado | OK (04/12). Sem usuário: `Connection Refused: not authorised`. `leitor-miguelr` publicando: mensagem não chega a quem assina. Extra: `esp-miguelr` assinando não recebe | `broker-2026-12-04/12-prova1-sem-usuario-recusado.png`, `broker-2026-12-04/13-prova2-leitor-nao-publica.png`, `broker-2026-12-04/15-prova3-esp-nao-le.png` |
| 9 | Mensagem inválida | Publicar mensagens inválidas com `admin-<id>` / coletor descarta com motivo | OK (06/12). Cinco motivos diferentes no log: JSON inválido, campo faltando, não numérico, fora da faixa (500) e `ocupado` diferente de 0/1 (0.5). Mensagens válidas aceitas; o coletor segue rodando | `coletor-2026-12-06/02-validar-motivos-diferentes.png` |
| 10 | VM reiniciada | Reiniciar a VM / broker sobe sozinho, demais recuperam | **OK com o ESP real** (14/12, 17:13): a VM foi reiniciada com o ESP ligado, ele reconectou sozinho ao broker (cerca de 1 min 50 s depois do comando) e o dashboard voltou sozinho com dados novos, uns 2 min 10 s depois do comando, sem nenhum comando manual (`semana6-2026-12-14/08` a `11`). **Antes, sem o ESP** (14/12, ~11:25). Depois do `sudo reboot`: `mosquitto-miguelr` e `grafana-miguelr` `Up About a minute`; `iot-api` e `iot-coletor` `active`; IP da VM igual (`192.168.168.102`). Nos primeiros segundos o Grafana mostrou "Failed to fetch" enquanto a API subia. Falta ver o ESP reconectar e voltar a publicar | `semana6-2026-12-14/01-coletor-systemd-ativo.png`, `02-vm-reiniciada-servicos-no-ar.png`, `03-grafana-failed-to-fetch-durante-boot.png` |

## Integração de 07/12/2026

- ESP → broker Docker → coletor: o ESP conecta como `esp-miguelr` (keepalive
  15 s), publica `online` retido e os dados das 3 vagas; o coletor
  (`leitor-miguelr`) validou as 171 mensagens recebidas, sem nenhuma
  descartada. Evidências: `lab-2026-12-07/0.4-*` e `0.7-*`.
- Logo após ligar, a 1ª mensagem veio sem a vaga 1 (ainda INDEFINIDA), como
  previsto.

## Semana 3 — gravação no MySQL e consultas (13/12/2026)

Mensagens simuladas com `mosquitto_pub` (`admin-miguelr`) no dispositivo
`esp32-teste`; evidências em `semana3-2026-12-13/`.

| Prova | Como provocar / esperado | Resultado obtido | Evidência |
| --- | --- | --- | --- |
| Gravação | Mensagem válida / uma linha por grandeza em `leituras` | OK. 5 mensagens com 1 distância e 1 `ocupado` cada: `Gravadas 2 linhas (dispositivo_id=2)` em todas; dispositivo cadastrado na 1ª mensagem | `semana3-2026-12-13/01-coletor-grava-5-mensagens.png` |
| Mensagem inválida não grava | JSON inválido / descartada, sem INSERT | OK. 5 mensagens com JSON quebrado descartadas como `JSON invalido`; nenhuma linha gravada | `semana3-2026-12-13/03-coletor-descarta-json-invalido.png` |
| Consultas 1 a 4 | Sequência 1, 1, 0, 0, 1 em `ocupado_1` / 60 %, livre 52,1 cm, ocupada 25,3 cm, última mudança para ocupada | OK. Consulta 1: 60 %, 5 amostras. Consulta 2: hora 21, 60 %. Consulta 3: livre 52,1 (2) e ocupada 25,3 (3). Consulta 4: `passou a OCUPADA` às 21:03:02.992 | `semana3-2026-12-13/02-consultas-4-resultados.png` |

A sobrevivência do coletor ao restart do MySQL foi provada em 11/12 (registro
fora do repositório). Em 14/12 as 4 consultas foram provadas também com dados reais do ESP
(`semana3-2026-12-14/01-consultas-dados-reais.png`): % ocupado de 54,8 %, 32,8 % e
26,9 % nas 3 vagas, distâncias médias coerentes com a histerese (ocupada abaixo de
30 cm, livre acima de 40 cm) e última mudança batendo com o dashboard. Pendente:
comparar uma sequência com o serial/MQTT linha a linha.

## Semana 4 — API (13/12/2026)

API em `servidor/api.py` (commit `3dccf0e`), porta 8000; evidências em
`semana4-2026-12-13/`.

| Prova | Como provocar / esperado | Resultado obtido | Evidência |
| --- | --- | --- | --- |
| Endpoints | `curl` nos 4 caminhos / JSON | OK. `/dispositivos`, `/ultima` (com `idade_s`), `/leituras` e `/resumo` respondem JSON. `/leituras` e `/resumo` vieram vazios porque o banco não tem dados das últimas 24 h | `semana4-2026-12-13/01-*`, `02-*` |
| Horários com fuso | Ler `recebido_em` / ISO 8601 com `-03:00` | OK | `semana4-2026-12-13/01-api-dispositivos-e-ultima.png` |
| Validação | `horas=500` / 422 | OK, 422 | `semana4-2026-12-13/02-api-leituras-resumo-422-404.png` |
| Dispositivo inexistente | `/nao-existe/ultima` / 404 | OK, 404 | `semana4-2026-12-13/02-api-leituras-resumo-422-404.png` |
| Acesso pela rede | Abrir `/docs` de outro computador / abre | OK (14/12). `/docs` aberto no Windows (`192.168.168.103`) e no celular, em `192.168.168.102:8000/docs`. O log do Uvicorn também mostra o container do Grafana (`172.19.0.2`) chamando a API | `semana4-2026-12-13/03-api-log-acessos-de-outros-hosts.png`, `04-docs-aberto-no-celular.png` |
| `idade_s` cresce | ESP desligado / valor sobe | OK (14/12): com dados reais, `idade_s` ~2 s com o ESP ligado e crescendo 1 s por segundo com ele desligado (visto no painel de última leitura) | `semana4-2026-12-13/` e `semana5-2026-12-14/11` a `13` |

## Semana 5 — Grafana (14/12/2026)

Grafana 13.3.0 em Docker, plugin Infinity 4.1.9; evidência em
`semana5-2026-12-14/`.

| Prova | Como provocar / esperado | Resultado obtido | Evidência |
| --- | --- | --- | --- |
| Grafana sobe | `docker compose up -d` / container ativo, porta 3000, plugin instalado | OK. Log: plugin Infinity 4.1.9 baixado e instalado; `HTTP Server Listen :3000` | — |
| Fonte de dados | Fonte provisionada / "Health check successful" | OK | — |
| Dashboard chega à API | Abrir o dashboard / painéis consultam `/ultima`, `/resumo` e `/leituras` | OK. Estado e distância da vaga 1 (dados de 11/12) aparecem; vagas 2 e 3 sem dados no banco | `semana5-2026-12-14/01-dashboard-sem-dados.png` |
| "Sem dados" | ESP desligado / painel vermelho em 30 s | OK (14/12): com o ESP desligado, a idade subiu de 300 ms a 29 s (painéis normais) e, passando de 30 s (cronômetro em 37 s), estado, distância e última leitura viraram "sem dados"; % ocupado e linha do tempo continuam com o histórico | `semana5-2026-12-14/11` a `16` |
| Linha do tempo, % ocupado | Dados novos nas 3 vagas | OK (14/12): com o ESP real, a linha do tempo mostra as 3 vagas (vermelho = ocupado, verde = livre) e o % ocupado é calculado com os dados do dia | `semana5-2026-12-14/04` |
| Mudança de estado no Grafana | Sentar e cronometrar | OK (14/12): vaga 1 passou a OCUPADO no serial e apareceu no dashboard cerca de 4 s depois (±1 s, medido em quadros de vídeo); trocas das vagas 2 e 3 também apareceram | `semana5-2026-12-14/05` a `10` |
| Dashboard importado num Grafana limpo | Importar `dashboard.json` / igual | OK (14/12) | `semana5-2026-12-14/03-grafana-limpo-importado.png` |

## Não realizado

- Calibração em vagas reais de estacionamento: os limiares de 30/40 cm foram
  validados na maquete de bancada (livre ~52 cm, ocupada ~26 cm). Numa vaga
  real seriam recalibrados com o mesmo critério.
- Caso 4 (superfície macia e inclinada).
- Com 3 vagas: caso 3 completo (5 passagens por vaga), caso 5 (sensor solto:
  a vaga sai do JSON e as outras continuam), caso 6 e Last Will com o broker
  Docker.
- Caso 7 com o ESP ligado durante o `docker compose restart`.
- Caso 10 (VM reiniciada).

Em cada execução futura, registrar data, commit do firmware, montagem, resultado
obtido e arquivo da evidência. Nunca incluir senhas em prints.
