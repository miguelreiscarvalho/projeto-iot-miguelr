# Esquema elétrico

O projeto criado manualmente no KiCad está em
[MonitorOcupacao/MonitorOcupacao.kicad_pro](MonitorOcupacao/MonitorOcupacao.kicad_pro).
Abra esse arquivo no KiCad 10. A pasta inclui o esquema, o PDF exportado
(`MonitorOcupacao.pdf`), uma imagem (`MonitorOcupacao-3vagas.png`) e o relatório
ERC (`ERC_3vagas.rpt`). O arquivo de PCB é apenas a folha inicial, sem layout
desenvolvido.

- U1: ESP32 DevKit V1. Pinos sem uso marcados como "não conectado".
- J1, J2, J3: HC-SR04 das vagas 1, 2 e 3 (pinos VCC, TRIG, ECHO e GND).
- Por vaga, divisor no ECHO: 1 kΩ + 330 Ω em série e 2 kΩ para o GND
  (vaga 1: R1, R2, R3; vaga 2: R4, R5, R6; vaga 3: R7, R8, R9).
  Saída ≈ 5 V × 2 / 3,33 ≈ 3,0 V (medido: 2,73 a 2,84 V).
- As ligações entre o ESP32 e cada vaga são feitas por rótulos globais (labels)
  com o mesmo nome (ex.: `TRIG1_GPIO18`, `ECHO1_GPIO19`).

## Três vagas

O esquema mostra as três vagas. Cada uma usa a mesma ligação (um HC-SR04 e um
divisor igual), com os pinos definidos no firmware:

| Vaga | TRIG | ECHO (saída do divisor) |
| --- | --- | --- |
| 1 | GPIO18 | GPIO19 |
| 2 | GPIO21 | GPIO22 |
| 3 | GPIO15 | GPIO23 |

VCC dos três sensores no VIN (5 V) e GND comum.

## ERC

O ERC das 3 vagas (`ERC_3vagas.rpt`) não tem erros. Os avisos são de bibliotecas
de símbolos não configuradas no computador onde o relatório foi gerado (os
símbolos ficam embutidos no esquema) e um aviso de que o pino GND 17 do símbolo
do ESP32 é do tipo bidirecional. O relatório antigo (`ERC_esquema_inicial.rpt`)
é da versão com uma vaga. Como os módulos usam símbolos
de conectores passivos, o ERC não comprova pinagem física nem adequação de tensão.
Footprints e dimensões dos conectores precisam ser definidos antes de um PCB.
