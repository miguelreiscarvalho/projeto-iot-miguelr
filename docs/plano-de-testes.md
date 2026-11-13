# Plano de testes e evidencias

Nao confundir build, teste com tempo/GPIO falsos, simulacao na placa e hardware real.
Registros iniciais: validacao-etapa1.md e validacao-esp32.md.
Situacao atual: [estado-atual.md](estado-atual.md); a tabela original abaixo
e historica e nao substitui esse registro posterior.

| Caso | Como provocar / esperado | Situacao fisica |
| --- | --- | --- |
| ECHO protegido | Medir divisor DC antes de ligar e verificar pulso abaixo de 3.3 V | Pendente |
| Regua | Comparar 10, 30 e 50 cm e registrar erros | Pendente |
| Ocupar | Aproximar objeto / tres medianas e OCUPADO em poucos segundos | Pendente |
| Liberar | Retirar objeto / tres medianas e LIVRE | Pendente |
| Passagem rapida | Mao em menos de 1 s, variar fase / nao alterar estado | Pendente |
| Superficie macia | Almofada e inclinacoes / documentar limites | Pendente |
| Sensor desconectado | Soltar ECHO / descartar leituras, interromper confirmacao e telemetria | Pendente |
| Periodicidade | Capturar topico / 10 s desde ultimo envio e imediatamente na mudanca | Pendente |
| Wi-Fi cai | Desligar roteador por 1 min / continuar medindo e reconectar | Pendente |
| Broker reinicia | docker compose restart / reconectar e publicar estado atual | Pendente, etapa 2 |
| Last Will | Tirar energia / offline retido apos deteccao do broker | Pendente |
| Controle de acesso | Sem usuario e publicacao pelo leitor / negar | Pendente, etapa 2 |
| Mensagem invalida | ocupado=7 / coletor descarta com motivo | Pendente, etapa 2 |
| VM reinicia | Reiniciar VM / broker sobe, demais componentes recuperam conforme configuracao | Pendente |

Em cada execucao futura registrar data, modo (real/simulado), versoes, montagem,
entrada, resultado obtido e arquivo da evidencia. Nunca incluir senhas em prints.
