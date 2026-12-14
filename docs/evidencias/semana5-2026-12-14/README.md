# Evidências — semana 5 (14/12/2026)

Dashboard `Monitor de ocupação` (Grafana 13.3.0, Infinity 4.1.9) lendo a API da
VM. O ESP estava desligado, então os dados são os de 11/12.

| Arquivo | O que prova |
| --- | --- |
| `01-dashboard-sem-dados.png` | dashboard chegando à API: vaga 1 OCUPADO e 25,0 cm (último dado, de 11/12); vagas 2 e 3 sem dados; painel de última leitura em **SEM DADOS** vermelho (idade > 30 s); linha do tempo sem dados nas últimas 24 h |
| `02-dashboard-rotulos-corrigidos.png` | depois da correção (14/12, 11:37, após reiniciar a VM): rótulos `Vaga 1/2/3` sem a letra da consulta; vaga 1 OCUPADO e 25,0 cm; vagas 2 e 3 sem dados; última leitura em **SEM DADOS** vermelho |
| `03-grafana-limpo-importado.png` | dashboard importado do zero num Grafana limpo (contêiner de teste na porta 3001, só com o data source provisionado e o plugin Infinity 4.1.9): mesmos 5 painéis e rótulos `Vaga 1/2/3`, sem triângulo de erro; vaga 1 OCUPADO e 25,0 cm (dado de 11/12), vagas 2 e 3 sem dados, última leitura em **SEM DADOS** vermelho |

Observação: na primeira subida de um Grafana limpo o plugin Infinity pode levar vários minutos para instalar (a fila de plugins padrão do Grafana 13 roda antes). Enquanto isso, os painéis mostram triângulo vermelho com `Could not find plugin definition`. Depois de instalado e com o contêiner reiniciado, os painéis carregam normalmente.

Nenhum arquivo desta pasta mostra senha.
