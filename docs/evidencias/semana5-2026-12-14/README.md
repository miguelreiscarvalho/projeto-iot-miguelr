# Evidências — semana 5 (14/12/2026)

Dashboard `Monitor de ocupação` (Grafana 13.3.0, Infinity 4.1.9) lendo a API da
VM. O ESP estava desligado, então os dados são os de 11/12.

| Arquivo | O que prova |
| --- | --- |
| `01-dashboard-sem-dados.png` | dashboard chegando à API: vaga 1 OCUPADO e 25,0 cm (último dado, de 11/12); vagas 2 e 3 sem dados; painel de última leitura em **SEM DADOS** vermelho (idade > 30 s); linha do tempo sem dados nas últimas 24 h |
| `02-dashboard-rotulos-corrigidos.png` | depois da correção (14/12, 11:37, após reiniciar a VM): rótulos `Vaga 1/2/3` sem a letra da consulta; vaga 1 OCUPADO e 25,0 cm; vagas 2 e 3 sem dados; última leitura em **SEM DADOS** vermelho |
| `03-grafana-limpo-importado.png` | dashboard importado do zero num Grafana limpo (contêiner de teste na porta 3001, só com o data source provisionado e o plugin Infinity 4.1.9): mesmos 5 painéis e rótulos `Vaga 1/2/3`, sem triângulo de erro; vaga 1 OCUPADO e 25,0 cm (dado de 11/12), vagas 2 e 3 sem dados, última leitura em **SEM DADOS** vermelho |
| `04-dashboard-dados-reais.png` | primeiro dashboard com dados reais do ESP (14/12, 16:07): vaga 1 OCUPADO a 5,3 cm, vagas 2 e 3 LIVRE a 95,1 e 95,6 cm (a vaga 3 estava ocupada minutos antes, então a troca de estado apareceu ao vivo); última leitura com idade de 900 ms em verde; % ocupado preenchido; linha do tempo com vaga 1 em vermelho (`1+`) e vagas 2 e 3 em verde (`< 1`), depois da correção das cores |
| `05-serial-ocupado-dashboard-livre.png` | quadro do vídeo de teste (14/12, 16:14), cronômetro em 00:08,77: o monitor serial do ESP já imprime `Vaga 1: 14.1 cm OCUPADO`, mas o dashboard ainda mostra as 3 vagas LIVRE |
| `06-dashboard-vaga1-ocupado.png` | cerca de 4 s depois do quadro anterior: dashboard com vaga 1 OCUPADO a 14,1 cm (latência medida a olho em quadros de 1 s, precisão de ±1 s; coerente com o refresh de 5 s do Grafana) |
| `07-vagas-2-e-3-ocupadas.png` | serial com vagas 2 e 3 OCUPADO (17,8 e 14,1 cm) e dashboard com as mesmas duas vagas em vermelho, vaga 1 LIVRE |
| `08-vaga-3-ocupada.png` | só a vaga 3 ocupada no dashboard |
| `09-vaga-2-ocupada.png` | só a vaga 2 ocupada no dashboard |
| `10-vaga-1-ocupada-novamente.png` | vaga 1 ocupada de novo no dashboard, depois de livre |
| `11-esp-desligado-idade-300ms.png` | início do segundo vídeo de teste (14/12, 16:23), cronômetro em 00:01: última leitura com idade de 300 ms, em verde; o ESP acabou de ser desligado e o serial para de imprimir |
| `12-esp-desligado-idade-25s-verde.png` | cronômetro em 00:26: a idade cresceu para 25 s e o painel ainda está verde (abaixo do limite de 30 s) |
| `13-esp-desligado-sem-dados-vermelho.png` | cronômetro em 00:31: o painel de última leitura virou **SEM DADOS** vermelho, ou seja, a idade passou de 30 s e o painel avisou por conta própria, sem ninguém mexer na VM |
| `14-esp-ligado-paineis-normais.png` | terceiro vídeo de teste (14/12, 16:54), cronômetro em 00:01, ESP ligado, já com `max_idade_s=30`: vagas 1 e 2 OCUPADO (12,5 e 25,5 cm), vaga 3 LIVRE (50,2 cm), última leitura 9 s em verde |
| `15-esp-desligado-idade-29s-paineis-normais.png` | cronômetro em 00:31, ESP desligado: idade de 29 s, abaixo do limite de 30 s; todos os painéis ainda mostram o último valor |
| `16-esp-desligado-todos-paineis-sem-dados.png` | cronômetro em 00:37: a idade passou de 30 s e **todos** os painéis viraram sem dados: estado das vagas (`SEM DADOS`), distância (`sem dados`) e última leitura (`SEM DADOS` vermelho); % ocupado e linha do tempo seguem mostrando o histórico das 24 h |

Observação: na primeira subida de um Grafana limpo o plugin Infinity pode levar vários minutos para instalar (a fila de plugins padrão do Grafana 13 roda antes). Enquanto isso, os painéis mostram triângulo vermelho com `Could not find plugin definition`. Depois de instalado e com o contêiner reiniciado, os painéis carregam normalmente.

Os prints 05 a 10 são quadros tirados de um vídeo de teste de 2 min 19 s os prints 11 a 13 de outro de 38 s e os prints 14 a 16 de um terceiro de 49 s, ambos gravados em 14/12 (os vídeos não vão para o Git por causa do tamanho; ficam em `Projeto Final\`). Cada um mostra o monitor serial do ESP junto do dashboard.

Nenhum arquivo desta pasta mostra senha.
