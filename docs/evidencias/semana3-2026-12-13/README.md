# Evidências — semana 3 (13/12/2026)

Coletor gravando no MySQL e `banco/consultas.sql` (commit `a3a4a8e`). Relógio
da VM conferido: os logs marcam 21:02–21:03, igual ao horário local.

As mensagens foram **simuladas** com `mosquitto_pub` como `admin-miguelr`, no
dispositivo `esp32-teste` (id 2), para não misturar com os dados reais do
`esp32-miguelr` (id 1). Servem para provar a gravação e as consultas. A prova
com dados reais do ESP ainda é necessária.

| Arquivo | O que prova |
| --- | --- |
| `01-coletor-grava-5-mensagens.png` | 5 mensagens válidas, cada uma com `Gravadas 2 linhas (dispositivo_id=2)`; o coletor conecta ao MySQL na 1ª gravação |
| `02-consultas-4-resultados.png` | as 4 consultas: 60 % ocupado e 5 amostras (consultas 1 e 2); livre 52,1 cm e ocupada 25,3 cm (consulta 3); última mudança `passou a OCUPADA` às 21:03:02.992 (consulta 4). As linhas do `esp32-miguelr` são dados antigos de testes |
| `03-coletor-descarta-json-invalido.png` | mensagens com JSON quebrado (erro de digitação no comando) descartadas como `JSON invalido`; nada foi gravado |

Nenhum arquivo desta pasta mostra senha.
