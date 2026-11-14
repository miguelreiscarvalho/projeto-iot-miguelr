# Rastreabilidade da etapa 1

Registro da base inicial. O codigo atual usa cinco confirmacoes, em divergencia
com as tres exigidas pelo manual. Para resultados fisicos e MQTT posteriores,
consulte [estado-atual.md](estado-atual.md).

| Requisito | Implementacao | Evidencia necessaria |
| --- | --- | --- |
| R1 - 500 ms, ECHO protegido | configuracao.h, sensor.cpp; proposta de divisor no guia | Temporizacao e tensao na bancada pendentes |
| R2 - mediana de 5 validas | logica.h e sensor.cpp, descartam janela incompleta | Medições pontuais com régua registradas; repetibilidade pendente |
| R3 - histerese e 3 confirmacoes | Logica::Ocupacao | Alternância observada na bancada; calibração e passagem rápida pendentes |
| R4 - MQTT 10 s, mudanca, reconexao, LWT | main.cpp e rede.cpp | Compilacao; broker/placa pendentes |
| JSON por biblioteca | ArduinoJson em rede.cpp | Build; captura no broker pendente |
| Credenciais fora do Git | secrets.example.h e .gitignore | Verificacao do indice Git |
| Loop sem espera por sensor/rede | ISR e maquina de estados; MQTT assincrono | Revisao do codigo; medicao do loop na placa pendente |
| Estrutura do repositorio | Seis pastas exigidas e README | Inspecao local |

Adaptacao atual: ESP32 DEVKIT V1 (ESP-WROOM-32), inclusive dispositivo/client ID.
Topicos e usuario esp-<id> permanecem conforme o contrato original.
PubSubClient -> AsyncMqttClient e uma divergencia tecnica documentada.
R5 a R9 pertencem as proximas etapas. Nenhum marco fisico foi declarado concluido.
