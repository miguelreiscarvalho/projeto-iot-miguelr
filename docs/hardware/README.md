# Esquema elétrico

O projeto criado manualmente no KiCad está em
[MonitorOcupacao/MonitorOcupacao.kicad_pro](MonitorOcupacao/MonitorOcupacao.kicad_pro).
Abra esse arquivo no KiCad 10. A pasta inclui o esquema, o PDF exportado e o
relatório ERC. O arquivo de PCB é apenas a folha inicial, sem layout desenvolvido.

- J1: HC-SR04, pinos VCC, TRIG, ECHO e GND.
- J2: interface lógica da DEVKIT: VIN, GPIO18, GPIO19 e GND.
- A numeração de J2 **não** corresponde à posição física dos headers da placa.
- R1 = 1 kΩ e R2 = 330 Ω em série entre ECHO e a saída.
- R3 = 2 kΩ entre saída e GND; a saída chega ao GPIO19.

## Três vagas

O esquema representa a vaga 1. As vagas 2 e 3 usam a mesma ligação (um HC-SR04
e um divisor igual por vaga), com outros pinos do ESP32:

| Vaga | TRIG | ECHO (saída do divisor) |
| --- | --- | --- |
| 1 | GPIO18 | GPIO19 |
| 2 | GPIO21 | GPIO22 |
| 3 | GPIO15 | GPIO23 |

VCC dos três sensores no VIN (5 V) e GND comum. O esquema do KiCad ainda não
foi atualizado com as vagas 2 e 3.

## ERC

O ERC salvo tem zero erros e avisos nas verificações habilitadas. Quatro testes
estavam desativados, conforme o próprio relatório. Como os módulos usam símbolos
de conectores passivos, o ERC não comprova pinagem física nem adequação de tensão.
Footprints e dimensões dos conectores precisam ser definidos antes de um PCB.
