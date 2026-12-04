# Entendendo o firmware

Este guia descreve o firmware de 3 vagas: um HC-SR04 por vaga, mediana de 5
leituras, histerese com 3 confirmacoes e MQTT com PubSubClient. Cada ECHO passa
por um divisor de 1 kOhm + 330 Ohm no ramo superior e 2 kOhm para GND.

## 1. Onde esta o programa?

Firmware e o programa executado pelo microcontrolador. O PlatformIO sabe que
placa e compilador usar pelo platformio.ini. setup() executa uma vez; loop() e
chamado repetidamente pelo framework Arduino.

Todo o codigo esta em firmware/src/main.cpp, dividido em cinco blocos:

1. Configuracoes: pinos, tempos e limiares.
2. Sensor: medirDistancia() e calcularMediana().
3. Ocupacao: atualizarOcupacao(), separada por vaga.
4. Rede: iniciarRede(), atualizarRede() e publicarDados().
5. Programa principal: setup(), loop() e concluirMedida().

Somente as credenciais ficam em include/secrets.h, que nao e versionado. O
arquivo secrets.example.h e o modelo usado quando secrets.h nao existe.

## 2. Tres sensores com listas (arrays)

Cada vaga ocupa uma posicao das listas. A posicao 0 e a vaga 1, a 1 e a vaga 2
e a 2 e a vaga 3:

```
PINO_TRIG = {18, 21, 15}
PINO_ECHO = {19, 22, 23}
```

As variaveis de estado tambem sao listas: distancia[v], estado[v],
candidato[v] e contagem[v]. Assim, a mesma funcao trata qualquer vaga,
recebendo o numero dela (v) como parametro.

O GPIO15 participa do boot do ESP32. Por isso ele e usado como TRIG (saida),
para que o sensor nao segure o nivel do pino quando a placa liga.

## 3. Como o eco vira centimetros?

medirDistancia(v) manda um pulso de 10 us no TRIG e usa pulseIn() para medir
quanto tempo o ECHO fica em nivel alto. Esse tempo e a ida e a volta do som:

```
343 m/s = 34300 cm/s = 0.0343 cm/us
distancia_cm = tempo_us * 0.0343 / 2
```

Divide-se por dois porque o som vai ao objeto e volta. Para 4 m sao cerca de
23300 us; por isso o pulseIn() espera no maximo 25000 us (25 ms). Sem eco nesse
tempo, ele devolve 0 e a leitura vale -1 (invalida). Fora de 2 a 400 cm tambem
e invalida. A temperatura altera a velocidade do som; a compensacao fica como
melhoria futura.

## 4. Como 15 leituras cabem em 500 ms?

O loop nao usa delay(). A cada 33 ms (conferido com millis()), ele faz uma
unica leitura, do sensor da vez, em rodizio:

```
0 ms: vaga 1   33 ms: vaga 2   66 ms: vaga 3   99 ms: vaga 1 ...
```

- 3 sensores x 5 leituras x 33 ms = cerca de 500 ms por medida completa.
- Cada sensor dispara de novo so depois de ~100 ms. O datasheet pede pelo
  menos 60 ms entre disparos, para o eco anterior morrer.
- Entre sensores diferentes ha 33 ms, mais que os 25 ms de espera do eco.
  Ainda assim, um sensor pode captar o eco de outro se os feixes se cruzarem;
  isso precisa ser verificado na montagem.
- O pulseIn() espera no maximo 25 ms. Fora isso, o loop fica livre para a rede.

Quando as 5 leituras dos 3 sensores terminam, concluirMedida() calcula a
mediana de cada vaga, atualiza a ocupacao, mostra tudo no serial e decide se
publica.

## 5. Mediana, histerese e confirmacao resolvem problemas diferentes

Mediana: ordene [20, 21, 300, 19, 22]; fica [19, 20, 21, 22, 300]. O centro e
21 cm. O pico isolado de 300 nao puxa o resultado como puxaria a media (76.4).
Se qualquer uma das 5 leituras for invalida, a medida daquela vaga e invalida:
nao se substitui eco ausente por zero nem se reaproveita a mediana anterior.

Histerese: para entrar em OCUPADO, <= 30 cm; para voltar a LIVRE, >= 40 cm.
Entre 30 e 40, o estado e mantido. Isso evita oscilacao perto de um unico
limiar. Os limiares sao de bancada; nao foram calibrados nas vagas reais.

Confirmacao: mesmo abaixo de 30 cm, sao precisas tres medianas seguidas.
Exemplo, partindo de LIVRE: 28, 29, 35, 28, 27, 26. O 35 quebra a sequencia;
so o ultimo 26 confirma OCUPADO. Uma medida invalida tambem quebra a sequencia.
Ao ligar, o estado e INDEFINIDO (-1) ate a primeira confirmacao.

As medidas saem a cada ~500 ms, entao a troca de estado leva cerca de 1,5 s.
Uma passagem rapida da mao gera uma ou duas medianas baixas e nao confirma.

## 6. O que vai na mensagem MQTT?

Uma unica mensagem leva as vagas validas:

```json
{"dispositivo":"esp32-miguelr","projeto":"ocupacao",
 "leituras":{"distancia_cm_1":155.2,"ocupado_1":0,"distancia_cm_2":20.1,"ocupado_2":1}}
```

Uma vaga com medida invalida ou com estado ainda indefinido fica fora da
mensagem. Nao existe valor honesto para mandar no lugar: 0 ou -1 seriam dados
falsos, e repetir o valor antigo esconderia a falha. No exemplo, a vaga 3 nao
aparece.

A distancia e arredondada para 1 casa decimal com round(x * 10.0) / 10.0. Sem
isso, o float 157.2 aparecia como 157.1999969, porque nao tem representacao
exata em binario.

A distancia publicada e a mediana do momento; o estado so muda depois das 3
confirmacoes. Por isso pode sair, por exemplo, distancia_cm_1 = 9.9 com
ocupado_1 = 0, logo antes da troca de estado.

## 7. Quando publica?

- A cada 10 s desde a ultima publicacao.
- Na hora, quando alguma vaga muda de estado.
- Logo depois de (re)conectar ao MQTT.

A decisao e tomada ao fim de cada medida (a cada ~500 ms), sempre com dados
recem-medidos. Se o envio falhar, a tentativa se repete na medida seguinte.

## 8. O que acontece sem Wi-Fi ou broker?

atualizarRede() tenta o Wi-Fi a cada 15 s e o MQTT a cada 5 s, sem nenhum
while esperando conectar. O broker e acessado pelo IP (MQTT_IPV4), para nao
depender de consulta DNS.

O PubSubClient e sincrono: mqtt.connect() so retorna quando o broker responde
ou o tempo acaba. Se o broker recusar (porta fechada, senha errada), a falha e
rapida. Se a VM estiver inacessivel, cada tentativa pode parar o loop por
alguns segundos.

No ensaio de 03/12, ao desligar o hotspot a medicao ficou suspensa por ~55 s:
o ESP ainda nao tinha percebido a queda e o envio pela conexao morta travou o
loop. Depois o Wi-Fi e o MQTT voltaram sozinhos. Como o firmware nao guarda
historico sem rede, nada que seria enviado se perde; o manual pede so a
reconexao (caso 6).

O firmware nunca chama mqtt.disconnect(): isso avisaria o broker de uma saida
normal, e o Last Will nao seria publicado.

Ao conectar, publica "online" retido em inatel/miguelr/status. Na propria
conexao registra o Last Will "offline" (retido), que o broker publica se o ESP
sumir sem avisar, depois de ~1,5 x o keep-alive de 15 s.

## 9. Montagem (uma vaga; as tres sao iguais)

```
ESP32 TRIG -------------------------- TRIG HC-SR04
VIN (5 V da USB) -------------------- VCC HC-SR04
GND comum --------------------------- GND HC-SR04 / GND ESP32
ECHO HC-SR04 -- R1 1k -- R2 330 --+-- ECHO do ESP32
                                  |
                               R3 2k
                                  |
                                 GND
```

| Vaga | TRIG | ECHO |
| --- | --- | --- |
| 1 | GPIO18 | GPIO19 |
| 2 | GPIO21 | GPIO22 |
| 3 | GPIO15 | GPIO23 |

Ramo superior: R1 + R2 = 1330 Ohm. Ramo inferior: R3 = 2000 Ohm.

Vout = Vin * R3/(R1+R2+R3) = 5 * 2000/3330 = 3.0 V nominal.
Pior caso aproximado, resistores de 1% e fonte de 5.25 V:
5.25 * 2020/(1316.7+2020) = 3.18 V, ainda abaixo de 3.3 V.

Ensaios em tensao continua: sensor 1 com 4.73 V na entrada e 2.84 V na saida
(razao 0.60, coerente com 2000/3330); sensores 2 e 3 com 2.75 V e 2.73 V na
saida. No sensor 3, a primeira medicao deu 3.20 V porque o resistor de 330 Ohm
estava fora do circuito: e exatamente o valor esperado so com 1 kOhm em cima.

O ECHO e pulsado: o multimetro mede tensao continua, nao o pico do pulso. Para
ver o pulso e preciso um osciloscopio. Nunca ligue o ECHO de 5 V direto no ESP32.

## Referencias tecnicas consultadas

- Documentos fornecidos: Manual do projeto monitor de ocupacao e CTIoT -
  Escopo geral dos projetos IoT.
- Placa PlatformIO: https://docs.platformio.org/en/latest/boards/espressif32/esp32doit-devkit-v1.html
- pulseIn(): https://docs.arduino.cc/language-reference/en/functions/advanced-io/pulseIn/
- Cliente MQTT: https://github.com/knolleary/pubsubclient
- HC-SR04: https://www.mouser.com/datasheet/2/813/HCSR04-1022824.pdf

As bibliotecas estao fixadas no platformio.ini para tornar o build reproduzivel.
