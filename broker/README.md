# Broker MQTT (semana 2)

Mosquitto 2 em Docker, sem acesso anônimo, senhas com hash e ACL por usuário.
O Mosquitto que rodava como serviço na VM foi desabilitado.

## Como subir (na VM, dentro de broker/)

```bash
mosquitto_passwd -c passwd esp-miguelr
mosquitto_passwd passwd leitor-miguelr
mosquitto_passwd passwd admin-miguelr
mkdir -p data log
sudo chown -R 1883:1883 data log passwd acl
sudo chmod 600 passwd acl
sudo systemctl disable --now mosquitto
docker compose up -d
docker compose logs --tail 20      # deve terminar em "mosquitto version ... running"
```

## Usuários

| Usuário | Quem usa | Permissão |
| --- | --- | --- |
| esp-miguelr | ESP32 | publica em inatel/miguelr/dados e /status |
| leitor-miguelr | coletor Python | só lê dados e status |
| admin-miguelr | testes manuais | lê e publica em inatel/miguelr/# |

## Armadilhas encontradas

- **Container reiniciando (código 13):** o Mosquitto roda dentro do container
  como o usuário 1883 e não conseguia ler o passwd nem escrever em log/.
  Solução: `chown 1883:1883` e `chmod 600`, como acima.
- **Avisos sobre a acl** (legível por todos / dono não é mosquitto): mesma
  solução. Depois de um `git pull` que altere a acl, ela volta a ser do usuário
  da VM: repetir o chown/chmod e `docker compose restart`.
- **Negação silenciosa:** quando a ACL nega uma publicação ou leitura, o
  Mosquitto não devolve erro; a mensagem só não chega. Os testes de acesso
  precisam mostrar quem assina e quem publica ao mesmo tempo.

## Provas (04/12/2026)

| Prova | Resultado | Evidência |
| --- | --- | --- |
| Broker no ar | mosquitto version 2.1.4 running | [07](../docs/evidencias/broker-2026-12-04/07-log-mosquitto-running.png) |
| Armadilha da acl | Erro e correção | [09](../docs/evidencias/broker-2026-12-04/09-log-acl-ilegivel.png), [10](../docs/evidencias/broker-2026-12-04/10-acl-corrigida-running-sem-avisos.png) |
| esp-miguelr publica | admin recebe | [11](../docs/evidencias/broker-2026-12-04/11-teste-pub-sub-esp-admin.png) |
| Conexão sem usuário | Recusada (not authorised) | [12](../docs/evidencias/broker-2026-12-04/12-prova1-sem-usuario-recusado.png) |
| leitor-miguelr publica | Mensagem não chega | [13](../docs/evidencias/broker-2026-12-04/13-prova2-leitor-nao-publica.png) |
| esp-miguelr lê | Mensagem não chega | [15](../docs/evidencias/broker-2026-12-04/15-prova3-esp-nao-le.png) |
| Mosquitto da VM | disabled / inactive | [16](../docs/evidencias/broker-2026-12-04/16-prova4-mosquitto-vm-desabilitado.png) |
| docker compose restart | Pendente (com coletor e ESP) | — |