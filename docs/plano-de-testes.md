# Plano de testes e evidências

Cada caso registra como foi provocado, o resultado obtido e a evidência, como
pede o manual (seção 5). Compilar não é testar: os resultados abaixo vêm da
placa em bancada.

**Sessão de 03/12/2026:** firmware do commit `4412fb3` (código idêntico ao de
`2f01159`), que lê **somente o sensor 1** (D18/D19). Os sensores 2 e 3 foram
checados trocando temporariamente os pinos no código, sem commit. O firmware de
3 sensores ainda não foi testado na placa.

Evidências em `docs/evidencias/`: `lab-2026-12-03/` (prints e fotos da
bancada), `divisor-sensor1/` (montagem de 13/11), `broker-2026-12-04/` (broker
em Docker e controle de acesso) e `coletor-2026-12-06/` (coletor e validação). Os vídeos completos dos
ensaios ficam fora do repositório.

## Semana 1: provas de montagem

| Caso | Como provocar / esperado | Resultado obtido | Evidência |
| --- | --- | --- | --- |
| ECHO protegido | Medir cada divisor em tensão contínua antes de ligar ao ESP / saída abaixo de 3,3 V | Sensor 1: 4,73 V → 2,84 V (13/11). Sensor 2: saída 2,75 V. Sensor 3: saída 2,73 V, depois de corrigir o divisor (antes dava 3,20 V, com o resistor de 330 Ω fora do circuito). Entrada dos divisores 2 e 3 não medida. **Pico do pulso real do ECHO não medido** (sem osciloscópio) | `divisor-sensor1/medicao-divisor.jpeg`, `lab-2026-12-03/sensor2-divisor-saida-2v75.png`, `sensor3-divisor-saida-2v73.png`, `sensor3-divisor-antes-correcao-3v20.png` |
| Régua | Objeto a distâncias conhecidas / erro pequeno | Sensor 1 (13/11): +0,5 a +2,0 cm. Sensores 2 e 3 (03/12): no máximo ±0,6 cm, de 5 a 50 cm. Medições pontuais, sem repetição | Tabela em [estado-atual.md](estado-atual.md) |
| Sensores 2 e 3 na fiação final | Ligar cada sensor nos seus pinos / medianas válidas | Primeiro deram só "Janela inválida": fios em fileiras erradas da protoboard. Corrigido; os três módulos e os pinos do ESP estavam bons | Registro na sessão de 03/12 |

## Casos de teste do manual

| # | Caso | Como provocar / esperado | Resultado obtido | Evidência |
| --- | --- | --- | --- | --- |
| 1 | Ocupar | Aproximar objeto / OCUPADO em poucos segundos, publicado na hora | OK (03/12). `ocupado: 1` publicado às 20:31:52, fora do ciclo de 10 s | `3.2-ocupar-publicado-na-hora.jpg` |
| 2 | Liberar | Retirar objeto / LIVRE, publicado na hora | OK (03/12). `ocupado: 0` publicado às 20:32:20 | `3.3-liberar-publicado-na-hora.jpg` |
| 3 | Passagem rápida | Mão por menos de 1 s / não muda o estado | OK (03/12). Medianas isoladas de 11 a 13 cm com o estado mantido em LIVRE | `3.4-passagem-rapida-estado-mantido.jpg` |
| 4 | Superfície macia | Almofada e inclinações / documentar limites | **Não realizado** | — |
| 5 | Sensor desconectado | Soltar o ECHO / leituras descartadas, telemetria suspensa | OK (03/12). "Janela inválida" em sequência e nenhuma publicação de 20:36:50 a 20:37:05; volta sozinho ao religar. Desconexão curta (~15 s) | `3.6-sensor-desconectado-janelas-invalidas.jpg`, `3.6-sensor-reconectado-volta-a-publicar.jpg` |
| — | Periodicidade | Objeto parado / publicação a cada 10 s | OK (03/12). Publicações de 10 em 10 s com a vaga livre e parada | `3.1-periodicidade-10s.jpg` |
| 6 | Wi-Fi cai | Desligar o hotspot / ESP reconecta sozinho | OK (03/12): reconectou e voltou a publicar. Observado: medição suspensa por ~55 s logo após a queda, até o ESP detectar a perda da rede (sem histórico offline, nada que seria enviado se perde) | `4.1-wifi-caiu-medicao-suspensa.jpg`, `4.1-wifi-fora-medicao-retomada.jpg`, `4.1-wifi-reconectado-telemetria-enviada.jpg` |
| — | Last Will | Tirar a energia / `offline` retido; ao religar, `online` e dados | OK (03/12). `offline` retido às 20:59:49; `online` e dados de volta às 21:00:12 | `4.2-last-will-offline-retido.jpg`, `4.2-religado-online-e-dados.jpg` |
| 7 | Broker reiniciado | `docker compose restart` / ESP e coletor reconectam | **Parcial** (06/12). Coletor: desconectou às 19:55:50, reconectou sozinho às 19:55:51 e às 19:58:27 recebeu e validou mensagem nova (inscrição refeita no `on_connect`). ESP: pendente, sem a placa | `coletor-2026-12-06/03-restart-coletor-reconecta.png`, `coletor-2026-12-06/04-restart-inscricao-refeita.png` |
| 8 | Acesso sem permissão | Sem usuário; publicar com `leitor-<id>` / recusado | OK (04/12). Sem usuário: `Connection Refused: not authorised`. `leitor-miguelr` publicando: mensagem não chega a quem assina. Extra: `esp-miguelr` assinando não recebe | `broker-2026-12-04/12-prova1-sem-usuario-recusado.png`, `broker-2026-12-04/13-prova2-leitor-nao-publica.png`, `broker-2026-12-04/15-prova3-esp-nao-le.png` |
| 9 | Mensagem inválida | Publicar mensagens inválidas com `admin-<id>` / coletor descarta com motivo | OK (06/12). Cinco motivos diferentes no log: JSON inválido, campo faltando, não numérico, fora da faixa (500) e `ocupado` diferente de 0/1 (0.5). Mensagens válidas aceitas; o coletor segue rodando | `coletor-2026-12-06/02-validar-motivos-diferentes.png` |
| 10 | VM reiniciada | Reiniciar a VM / broker sobe sozinho, demais recuperam | Pendente | — |

## Não realizado

- Calibração dos limiares nas vagas reais: os limiares de 30/40 cm continuam
  sendo os de bancada.
- Caso 4 (superfície macia e inclinada).
- Casos 1 a 6 com o firmware de 3 sensores, e os testes que só existem com
  vários sensores (independência entre vagas e interferência entre sensores).
- Caso 7 com o ESP: depois do `docker compose restart`, conferir que o ESP
  volta a publicar e que o coletor valida a mensagem real de 3 vagas.

Em cada execução futura, registrar data, commit do firmware, montagem, resultado
obtido e arquivo da evidência. Nunca incluir senhas em prints.
