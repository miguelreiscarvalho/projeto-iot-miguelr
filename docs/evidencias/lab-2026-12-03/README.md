# Evidências do laboratório — 03/12/2026

Firmware do commit `4412fb3` (1 sensor, D18/D19), Mosquitto como serviço na VM.
Horários conforme o MQTT Explorer. Os vídeos completos ficam fora do repositório.
Resultados de cada caso em [../../plano-de-testes.md](../../plano-de-testes.md).

| Teste | Arquivo | O que mostra |
| --- | --- | --- |
| Divisor do sensor 2 | `sensor2-divisor-saida-2v75.png` | 2,75 V na saída |
| Divisor do sensor 3 | `sensor3-divisor-saida-2v73.png` | 2,73 V na saída, após a correção |
| Divisor do sensor 3 (antes) | `sensor3-divisor-antes-correcao-3v20.png` | 3,20 V com o resistor de 330 Ω fora do circuito |
| Periodicidade | `3.1-periodicidade-10s.jpg` | Publicações de 10 em 10 s com a vaga livre e parada |
| Caso 1 — ocupar | `3.2-ocupar-publicado-na-hora.jpg` | `ocupado: 1` publicado na hora da mudança (20:31:52) |
| Caso 2 — liberar | `3.3-liberar-publicado-na-hora.jpg` | `ocupado: 0` publicado na hora da mudança (20:32:20) |
| Caso 3 — passagem rápida | `3.4-passagem-rapida-estado-mantido.jpg` | Medianas isoladas de 11 a 13 cm com o estado mantido em LIVRE |
| Caso 5 — sensor desconectado | `3.6-sensor-desconectado-janelas-invalidas.jpg`, `3.6-sensor-reconectado-volta-a-publicar.jpg` | Janelas inválidas sem publicação; retorno ao religar |
| Caso 6 — Wi-Fi cai | `4.1-wifi-caiu-medicao-suspensa.jpg`, `4.1-wifi-fora-medicao-retomada.jpg`, `4.1-wifi-reconectado-telemetria-enviada.jpg` | Medição suspensa logo após a queda, retomada e reconexão automática |
| Last Will | `4.2-last-will-offline-retido.jpg`, `4.2-religado-online-e-dados.jpg` | `offline` retido (20:59:49); `online` e dados de volta (21:00:12) |

Nenhuma imagem mostra senha.
