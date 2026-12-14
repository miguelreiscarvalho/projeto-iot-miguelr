# Evidências — semana 3, consultas com dados reais (14/12/2026)

As 4 consultas de `banco/consultas.sql` rodadas na VM com os dados do ESP real
(`esp32-miguelr`, `dispositivo_id=1`), depois de cerca de uma hora de uso na
bancada (por volta de 17:07). Antes, em 13/12, elas tinham sido provadas com dados
simulados (`semana3-2026-12-13/`).

| Arquivo | O que prova |
| --- | --- |
| `01-consultas-dados-reais.png` | consulta 1 (% ocupado nas últimas 24 h): vaga 1 com 54,8 % (458 amostras), vaga 2 com 32,8 % (464) e vaga 3 com 26,9 % (464); consulta 2 (% por hora): horas 11, 15, 16 e 17 do dia 14, com 0 % a 100 % conforme o uso; consulta 3 (distância média): vaga 1 livre 57,4 cm e ocupada 12,4 cm, vaga 2 livre 93,9 cm e ocupada 24,2 cm, vaga 3 livre 82,6 cm e ocupada 28,2 cm; consulta 4 (última mudança): as três vagas com `passou a OCUPADA` às 17:06:51 (vaga 1), 16:56:45 (vaga 2) e 17:02:15 (vaga 3) |

Leitura rápida: em todas as vagas a distância média com a vaga ocupada ficou
abaixo do limite de 30 cm e a com a vaga livre ficou acima de 40 cm, como pede a
histerese do firmware. A última mudança da vaga 1 (17:06:51) bate com o que o
dashboard mostrava no mesmo horário.

A senha do `sudo` aparece só como pedido (`[sudo: authenticate] Password:`), sem
o valor digitado. Nenhum arquivo desta pasta mostra senha.
