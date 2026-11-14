# Verificação do firmware ESP32

## Configuração verificada

ESP32 DEVKIT V1 (ESP-WROOM-32), placa PlatformIO esp32doit-devkit-v1,
framework Arduino e um HC-SR04. TRIG no GPIO18 e ECHO no GPIO19 com divisor.
O código atual utiliza somente o sensor conectado à placa.

A compilação é feita no ambiente esp32dev, sem credenciais reais na cópia
usada para verificação. Esse procedimento verifica sintaxe, dependências e
ligação do programa; não substitui o teste físico. Não foi realizado novo upload
nesta revisão.

## Comportamento implementado

- Janelas de 500 ms e mediana de cinco leituras válidas.
- Descarte de janela incompleta, fora da faixa ou atrasada.
- Histerese com limiares de 30/40 cm e cinco confirmações no código atual.
- MQTT periódico, envio por mudança, reconexão e Last Will.

O manual exige três confirmações. O ensaio físico inicial utilizou três;
a configuração posterior de cinco ainda precisa de justificativa experimental.
A versão carregada nas capturas MQTT não foi identificada por hash.

## Resultados físicos e pendências

Consulte [estado-atual.md](estado-atual.md) para as medições com régua, o divisor,
a alternância de estados e os testes básicos MQTT. A tensão dos pulsos ECHO,
os tempos reais, a regularidade prolongada de publicação e os ensaios de queda
apenas do Wi-Fi e reinício do broker continuam pendentes.

A diferença entre AsyncMqttClient/AsyncTCP e o PubSubClient indicado no material
está documentada no README e no relatório.
