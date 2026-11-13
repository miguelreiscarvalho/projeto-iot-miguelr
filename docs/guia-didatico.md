# Entendendo o firmware

O exemplo de tres confirmacoes e a proposta de divisor abaixo descrevem a base
inicial. A configuracao atual usa cinco confirmacoes e o divisor montado utiliza
1 kOhm + 330 Ohm no ramo superior e 2 kOhm para GND. Consulte
[estado-atual.md](estado-atual.md) para ensaios e divergencias em aberto.

## 1. O que e firmware e por que separar arquivos?

Firmware e o programa executado pelo microcontrolador. O PlatformIO sabe
que placa e compilador usar pelo platformio.ini. setup() executa uma vez;
loop() e chamado repetidamente pelo framework Arduino.

Um .h anuncia tipos e funcoes; um .cpp implementa o comportamento. O compilador
compila os arquivos de src/ e o ligador junta tudo. Inclua o .h, nunca o .cpp.
O #pragma once impede repetir a mesma declaracao na mesma compilacao.

main.cpp cuida da ordem: atualizar sensor, consumir medida, atualizar ocupacao,
atender rede e decidir se e hora de publicar. Nao precisa conhecer cada borda
eletrica do sensor ou cada pacote do protocolo MQTT.

## 2. Como o eco vira centimetros?

O sensor emite som e o ECHO indica o tempo de ida e volta. A 343 m/s:

```
343 m/s = 34300 cm/s = 0.0343 cm/us
distancia_cm = tempo_us * 0.0343 / 2
```

Divide-se por dois porque o som vai ao objeto e volta. Para 4 m, sao cerca de
23324 us; usamos timeout de 25000 us. Fora de 2 a 400 cm e invalido.
A temperatura altera a velocidade do som; compensacao e opcional futura.

sensor.cpp usa uma pequena maquina de estados: intervalo, TRIG e espera do eco.
Nao fica parado esperando o ECHO. A interrupcao registra rapidamente subida,
descida e duracao; o loop converte depois. volatile informa que esses valores
podem mudar pela interrupcao. A copia usa uma secao critica portMUX compartilhada com a ISR no ESP32
(noInterrupts/interrupts apenas no substituto do teste host) e e curta; nao se faz JSON, serial, rede ou ordenacao dentro da interrupcao.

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

O sensor e a ocupacao continuam. Rede::atualizar agenda tentativas Wi-Fi a cada
15 s e MQTT a cada 5 s. Tentativa MQTT tem limite de 10 s antes de abortar e
reagendar. O endereco e IPv4 para nao introduzir consulta DNS sincrona.
Nao existe um while esperando conectar. Callbacks notificam sucesso e queda.

Quando conecta, publica online retido. Antes de conectar, configura offline
retido como Last Will, que o broker publica se detectar perda inesperada.
Apos reconexao, envia o estado atual assim que existe mediana recente valida.
Mudancas confirmadas tambem pedem publicacao imediata na mesma passagem pelo
loop. Se a rede estiver indisponivel, a tentativa aguardara sua recuperacao.

## 6. Como testar sem circuito e como ligar depois?

O ambiente simulado usa valores em torno de 60 e 20 cm, um pico isolado por
janela e um periodo de falhas de 5 s a cada 30 s. Nao toca nos GPIOs do sensor.
O serial informa MODO SIMULADO. Sem secrets.h, a rede fica desligada; nao
e necessario colocar senhas para compilar ou rodar os testes no computador.

Montagem futura proposta, ainda NAO validada:

```
ESP32 GPIO18 ---------- TRIG HC-SR04
Fonte 5 V ----------------- VCC HC-SR04
GND comum ----------------- GND HC-SR04 / GND ESP32
ECHO HC-SR04 -- R1 2.2k --+-- GPIO19
                         |
                       R2 3.3k
                         |
                        GND
```

Vout = Vin * R2/(R1+R2) = 5 * 3.3/5.5 = 3.0 V nominal.
Resistores de 1% deixam margem abaixo de 3.3 V para fonte de 5 V +/-5%
(pior caso aproximado: 5.25 * 3.333/(2.178+3.333) = 3.18 V).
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
- Cliente MQTT: https://github.com/marvinroger/async-mqtt-client
- HC-SR04: https://www.mouser.com/datasheet/2/813/HCSR04-1022824.pdf

As bibliotecas estao fixadas no platformio.ini para tornar o build reproduzivel.
A troca de PubSubClient por MQTT assincrono e explicita no README.
