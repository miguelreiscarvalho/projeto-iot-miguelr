# Evidências — semana 6 (14/12/2026)

Caso 10 (VM reiniciada), sem o ESP, foto da montagem real e caso 7 (broker reiniciado) com o ESP ligado.

| Arquivo | O que prova |
| --- | --- |
| `01-coletor-systemd-ativo.png` | antes do reinício: `iot-coletor.service` instalado, `enabled` e `active (running)`; o log mostra `Conectado ao broker como leitor-miguelr` |
| `02-vm-reiniciada-servicos-no-ar.png` | depois do `sudo reboot` (11:27): `grafana-miguelr` e `mosquitto-miguelr` em `Up About a minute`; `iot-api` e `iot-coletor` `active`; IP da VM `192.168.168.102` |
| `03-grafana-failed-to-fetch-durante-boot.png` | o dashboard logo após o boot: aviso "Failed to fetch" nos primeiros segundos, enquanto a API ainda subia; some quando a API responde |
| `04-foto-montagem-bancada.jpg` | foto da montagem real (14/12, 16:45): ESP32 e três sensores HC-SR04 na protoboard, ligados ao notebook, e o dashboard do Grafana ao lado, no monitor, mostrando vaga 2 OCUPADO (26,8 cm) e vagas 1 e 3 LIVRE (54,9 cm e outra distância fora do enquadramento) |
| `05-broker-reiniciado-comando.png` | quadro inicial de um vídeo de 63 s (14/12, 16:58), cronômetro em 00:00: o comando `docker restart mosquitto-miguelr` acabou de ser digitado na VM; dashboard com as 3 vagas OCUPADO e última leitura de 7 s |
| `06-dashboard-apos-restart-do-broker.png` | cronômetro em 00:31, depois do restart: o dashboard segue atualizando (vaga 3 já LIVRE a 50,8 cm); ao longo de todo o vídeo a idade da última leitura nunca passou de cerca de 7 s, ou seja, não houve lacuna de dados maior que um ciclo de envio do ESP |
| `07-coletor-gravando-apos-restart.png` | `journalctl -u iot-coletor` às 17:00: o coletor (mesmo processo de antes, `python[4494]`) continua recebendo mensagens válidas do ESP e gravando 6 linhas por mensagem (`dispositivo_id=1`) nos horários 16:59:21 a 16:59:25, logo depois do restart do broker |

Nenhum arquivo desta pasta mostra senha.
