# Entendendo o firmware

Este guia descreve o firmware atual: tres confirmacoes, divisor montado com
1 kOhm + 330 Ohm no ramo superior e 2 kOhm para GND, e MQTT com PubSubClient.

## 1. Onde esta o programa?

Firmware e o programa executado pelo microcontrolador. O PlatformIO sabe
que placa e compilador usar pelo platformio.ini. setup() executa uma vez;
loop() e chamado repetidamente pelo framework Arduino.

O codigo esta reunido em firmware/src/main.cpp, sem classes ou namespaces
proprios. Leia por blocos: configuracoes, tipo Medida, funcoes auxiliares,
ocupacao, sensor, rede e programa principal. As funcoes tem nomes diretos,
como iniciarSensor(), atualizarOcupacao(), iniciarRede() e publicarDados().

As configuracoes de pinos, tempos e limiares ficam no inicio da main.cpp.
Somente as credenciais ficam em include/secrets.h, que nao e versionado.
O arquivo secrets.example.h e o modelo usado quando secrets.h nao existe.

O loop atualiza o sensor, consome a medida, atualiza a ocupacao, atende a
rede e decide se e hora de publicar. As funcoes abaixo de cada bloco
permitem estudar uma etapa de cada vez no mesmo arquivo.

## 2. Como o eco vira centimetros?

O sensor emite som e o ECHO indica o tempo de ida e volta. A 343 m/s:

```
343 m/s = 34300 cm/s = 0.0343 cm/us
distancia_cm = tempo_us * 0.0343 / 2
```

Divide-se por dois porque o som vai ao objeto e volta. Para 4 m, sao cerca de
23324 us; usamos timeout de 25000 us. Fora de 2 a 400 cm e invalido.
A temperatura altera a velocidade do som; compensacao e opcional futura.

atualizarSensor() na main.cpp usa uma pequena maquina de estados: intervalo, TRIG e espera do eco.
Nao fica parado esperando o ECHO. A interrupcao registra rapidamente subida,
descida e duracao; o loop converte depois. volatile informa que esses valores
podem mudar pela interrupcao. A cópia usa uma seção crítica portMUX compartilhada com a ISR no ESP32
e é curta; nao se faz JSON, serial, rede ou ordenacao dentro da interrupcao.

## 3. Como cinco leituras cabem em 500 ms?

Uma janela normal dispara em aproximadamente 0, 65, 130, 195 e 260 ms, relativos
ao inicio. O ultimo eco termina antes de aproximadamente 285 ms. A janela
seguinte comeca em 500 ms; nao ha mistura de valores entre as janelas.
65 ms supera a recomendacao de intervalo acima de 60 ms do datasheet consultado.

Esses sao tempos planejados, a validar na placa. Se o loop atrasar tanto que a
janela atingir 500 ms sem concluir, ela e descartada. A agenda nao dispara
varios pulsos juntos para recuperar atraso. Os tempos usam subtracao unsigned,
que suporta o rollover de millis/micros para intervalos pequenos como estes.

Sem eco, a tentativa e descartada. A janela tem cinco tentativas: se apenas
quatro forem validas, nao ha mediana publicada. Nao se substitui eco ausente
por zero, nem se reutiliza a mediana anterior como se fosse atual. Escolhemos
essa politica conservadora para garantir cinco leituras validas por mediana
e manter a janela de 500 ms; nao ha tentativas ilimitadas.

## 4. Mediana, histerese e confirmacao resolvem problemas diferentes

Mediana: ordene [20, 21, 300, 19, 22]; fica [19, 20, 21, 22, 300]. O centro e
21 cm. O pico isolado de 300 nao puxa o resultado como puxaria a media (76.4).

Histerese: para entrar em OCUPADO, <=30 cm; para voltar a LIVRE, >=40 cm.
Entre 30 e 40, preserva o estado. Isso evita oscilacao perto de um unico limiar.
Esses valores sao exemplos e so serao justificados com a instalacao final.

Confirmacao: mesmo abaixo de 30 cm, precisa de tres medianas seguidas. Exemplo,
partindo de LIVRE: 28, 29, 35, 28, 27, 26. A leitura 35 quebra a sequencia;
somente o ultimo 26 confirma OCUPADO. Uma janela invalida tambem quebra a
sequencia. A inicializacao nao presume LIVRE; espera tres confirmacoes.

As medianas estao separadas por 500 ms. Entre a primeira mediana candidata e
a terceira ha aproximadamente 1 s; desde uma ocupacao real ha tambem o tempo
de alinhar com a janela e colher os ecos. A latencia real deve ser cronometrada.
Tres janelas reduzem passagens breves, mas nao provam rejeicao de qualquer
passagem menor que 1 s em todas as fases: esse caso precisa de teste fisico.

## 5. O que acontece sem Wi-Fi ou broker?

O sensor e a ocupacao continuam. atualizarRede() agenda tentativas Wi-Fi a cada
15 s e MQTT a cada 5 s. O endereco e IPv4 para nao introduzir consulta DNS
sincrona. Nao existe um while esperando conectar.

O PubSubClient e sincrono: mqtt.connect() so retorna quando o broker responde
ou o tempo limite acaba. Se o broker recusar (porta fechada, senha errada), a
falha e rapida. Se a VM estiver inacessivel, cada tentativa pode parar o loop
por alguns segundos, e as janelas do sensor desse periodo sao descartadas.
Com a conexao ativa, mqtt.loop() e chamado a cada volta do loop para manter o
keep-alive. Quando o Wi-Fi cai, o firmware fecha apenas o socket: um
mqtt.disconnect() avisaria o broker de uma saida normal e o Last Will nao seria
publicado.

Quando conecta, publica online retido. Antes de conectar, configura offline
retido como Last Will, que o broker publica se detectar perda inesperada.
Apos reconexao, envia o estado atual assim que existe mediana recente valida.
Mudancas confirmadas tambem pedem publicacao imediata na mesma passagem pelo
loop. Se a rede estiver indisponivel, a tentativa aguardara sua recuperacao.

## 6. Montagem e ensaios

O firmware foi preparado exclusivamente para o HC-SR04 conectado ao ESP32.
Sem secrets.h, a rede fica desabilitada; as medições do sensor permanecem ativas.
As credenciais devem ser preenchidas apenas no arquivo local ignorado pelo Git.

Montagem utilizada (ensaiada em tensao continua):

```
ESP32 GPIO18 ---------------------- TRIG HC-SR04
VIN (5 V da USB) ------------------ VCC HC-SR04
GND comum ------------------------- GND HC-SR04 / GND ESP32
ECHO HC-SR04 -- R1 1k -- R2 330 --+-- GPIO19
                                  |
                               R3 2k
                                  |
                                 GND
```

Ramo superior: R1 + R2 = 1330 Ohm. Ramo inferior: R3 = 2000 Ohm.

Vout = Vin * R3/(R1+R2+R3) = 5 * 2000/3330 = 3.0 V nominal.
Pior caso aproximado, resistores de 1% e fonte de 5.25 V:
5.25 * 2020/(1316.7+2020) = 3.18 V, ainda abaixo de 3.3 V.
Ensaio DC registrado: 4.73 V na entrada e 2.84 V na saida (razao 0.60,
coerente com 2000/3330 = 0.60).
Confirme a fonte e os valores efetivos. Antes de conectar ao GPIO19, teste o divisor
com nivel DC conhecido e multimetro; ECHO e pulsado e uma leitura media baixa
no multimetro nao prova o pico. Para verificar o pulso use osciloscopio ou
instrumentacao adequada. Nunca conecte ECHO de 5 V diretamente ao ESP32.
TRIG em 3.3 V deve ser conferido no modulo efetivamente adquirido; se nao for
reconhecido, usar adaptacao de nivel apropriada. Nao presumir que qualquer
placa clonada possui as mesmas caracteristicas.

Depois: medir com regua em 10, 30 e 50 cm, testar ausencia de eco, calibrar
limiares na posicao final e provar reconexao e Last Will com o broker real.

## Referencias tecnicas consultadas

- Documentos fornecidos: Manual do projeto monitor de ocupacao, pp. 1-3 e 5-6;
  CTIoT - Escopo geral, pp. 5-6, 9-10 e 15. Consulte os PDFs originais anexados.
- Placa PlatformIO: https://docs.platformio.org/en/latest/boards/espressif32/esp32doit-devkit-v1.html
- Interrupcoes do core: https://docs.espressif.com/projects/arduino-esp32/en/latest/api/gpio.html
- Cliente MQTT: https://github.com/knolleary/pubsubclient
- HC-SR04: https://www.mouser.com/datasheet/2/813/HCSR04-1022824.pdf

As bibliotecas estao fixadas no platformio.ini para tornar o build reproduzivel.
