# Evidências — semana 4 (13/12/2026)

API FastAPI (`servidor/api.py`, commit `3dccf0e`) rodando na VM com
`uvicorn api:app --host 0.0.0.0 --port 8000` e testada com `curl` na própria
VM. O banco só tem os dados reais de 11/12 (o `esp32-teste` simulado foi
apagado), então as janelas de 24 h vêm vazias e `idade_s` já é grande
(~215 000 s, ou seja, ~2,5 dias).

| Arquivo | O que prova |
| --- | --- |
| `01-api-dispositivos-e-ultima.png` | `/api/dispositivos` lista o `esp32-miguelr` com `criado_em` em ISO 8601 com `-03:00`; `/ultima` devolve a última leitura de cada grandeza com `recebido_em` com fuso e `idade_s` |
| `02-api-leituras-resumo-422-404.png` | `/leituras` e `/resumo` respondem JSON (vazios, sem dados nas últimas 24 h); `horas=500` devolve **422**; dispositivo inexistente devolve **404** |
| `03-api-log-acessos-de-outros-hosts.png` | log do Uvicorn (14/12): `GET /docs` e `/openapi.json` vindos de `192.168.168.103` (outro computador) e chamadas de `/ultima`, `/leituras` e `/resumo` vindas de `172.19.0.2` (container do Grafana) |
| `04-docs-aberto-no-celular.png` | `/docs` da API aberto no celular, em `192.168.168.102:8000/docs`, com os 4 endpoints |

Ainda pendente: ver `idade_s` crescer ao vivo com o ESP desligado.

Nenhum arquivo desta pasta mostra senha.
