# Evidências — semana 6 (14/12/2026)

Caso 10 (VM reiniciada), sem o ESP.

| Arquivo | O que prova |
| --- | --- |
| `01-coletor-systemd-ativo.png` | antes do reinício: `iot-coletor.service` instalado, `enabled` e `active (running)`; o log mostra `Conectado ao broker como leitor-miguelr` |
| `02-vm-reiniciada-servicos-no-ar.png` | depois do `sudo reboot` (11:27): `grafana-miguelr` e `mosquitto-miguelr` em `Up About a minute`; `iot-api` e `iot-coletor` `active`; IP da VM `192.168.168.102` |
| `03-grafana-failed-to-fetch-durante-boot.png` | o dashboard logo após o boot: aviso "Failed to fetch" nos primeiros segundos, enquanto a API ainda subia; some quando a API responde |

Nenhum arquivo desta pasta mostra senha.
