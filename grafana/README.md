# Grafana (semana 5)

Grafana em container, lendo os dados **só da API** (`servidor/api.py`) pelo
plugin Infinity. Nunca acessa o banco.

| Arquivo | Para que serve |
| --- | --- |
| `docker-compose.yml` | imagem `grafana/grafana:13.3.0` (versão fixada), porta 3000, `restart: unless-stopped`, volume `./data`, plugin Infinity 4.1.9 instalado por `GF_PLUGINS_PREINSTALL` |
| `.env.example` | modelo do `.env` com o usuário e a senha do administrador (o `.env` real fica fora do Git) |
| `provisioning/datasources/infinity.yml` | fonte de dados **API Ocupacao** (Infinity, sem autenticação, host permitido `host.docker.internal:8000`) |
| `provisioning/dashboards/dashboards.yml` | carrega o dashboard a partir de arquivo |
| `dashboard.json` | dashboard **Monitor de ocupação**, exportado em JSON e versionado |

## Como subir (na VM)

```bash
cd ~/projeto-iot-miguelr/grafana
cp .env.example .env && nano .env     # trocar PREENCHER por uma senha forte (não usar admin)
mkdir -p data && sudo chown 472:472 data
docker compose up -d
```

Abrir `http://IP-DA-VM:3000` (IP com `hostname -I`) e entrar com `admin` e a
senha do `.env`. A API precisa estar rodando:
`uvicorn api:app --host 0.0.0.0 --port 8000` (ver `servidor/README.md`).

## Painéis (atualização a cada 5 s, janela de 24 h)

| Painel | Fonte na API | O que mostra |
| --- | --- | --- |
| Estado das vagas | `/ultima` (`ocupado_N`) | 0 = **LIVRE** (verde), 1 = **OCUPADO** (vermelho), por mapeamento de valores |
| Distância atual | `/ultima` (`distancia_cm_N`) | cm |
| Última leitura | `/ultima` (`idade_s`) | segundos; **SEM DADOS** em vermelho a partir de 30 s |
| % do tempo ocupado | `/resumo?horas=24` (`pct_ocupado`) | média de `ocupado` x 100 |
| Linha do tempo | `/leituras?grandeza=ocupado_N&horas=24` | painel State timeline, uma linha por vaga |

## Armadilhas

- **`localhost` dentro do container é o próprio container.** O compose usa
  `extra_hosts: host.docker.internal:host-gateway` para chegar à API da VM, e
  por isso o Uvicorn escuta em `0.0.0.0`.
- **Pasta `data/` precisa ser do usuário 472** (o do Grafana), como o `broker/`
  precisa do uid 1883. Sem o `chown`, o container não grava.
- **A senha do `.env` só vale na primeira subida** (quando `data/` está vazia).
- Gráfico deslocado em 3 horas é a API sem fuso; a API devolve `-03:00`.
- O dashboard é lido do arquivo (`allowUiUpdates: false`). O arquivo é montado
  como **arquivo único** no container: depois de um `git pull` que altere o
  `dashboard.json`, o container continua vendo a versão antiga até ser
  recriado. Use `docker compose up -d --force-recreate`.
