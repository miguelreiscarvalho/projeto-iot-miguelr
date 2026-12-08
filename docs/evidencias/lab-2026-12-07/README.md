# Evidências — laboratório de 07/12/2026

Firmware `dc6ad00` (3 vagas). Broker Mosquitto em Docker na VM
(192.168.224.122), ESP em 192.168.224.15, rede pelo hotspot do celular.

**Horários:** os logs da VM estavam com o relógio ~1 h 05 min adiantado
(15:54 no Windows = 16:59 na VM). Os horários citados no plano de testes são
os da VM.

| Arquivo | O que prova |
| --- | --- |
| `0.4-broker-docker-up.png` | broker `mosquitto-miguelr` em execução (`docker compose ps`) |
| `0.7-broker-log-esp-miguelr.png` | ESP conectado como `esp32-miguelr`, usuário `esp-miguelr`, keepalive 15 s |
| `0.7-mosquitto-sub-status-e-dados.png` | `status online` e mensagens de dados das 3 vagas; a 1ª veio sem a vaga 1, ainda indefinida |
| `0.7-mqtt-explorer-status-retido.png` | `status = online` retido |
| `0.7-coletor-valida-3-vagas.png` | coletor validando o payload real de 3 vagas |
| `1.1-montagem-3-divisores.jpg` | montagem: ESP32, 3 HC-SR04 e os 3 divisores |
| `2.3-final-3-vagas-livres.png` | posição final, 3 vagas livres (~52 cm) |
| `2.3-final-3-vagas-ocupadas.png` | posição final, 3 vagas ocupadas (~26 cm) |

Os vídeos dos ensaios (periodicidade, ocupar/liberar, histerese e
independência entre vagas) e o log completo do coletor ficam fora do
repositório. Nenhum arquivo desta pasta mostra senha.
