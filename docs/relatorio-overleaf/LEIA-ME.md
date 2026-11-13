# Relatório inicial para Overleaf

Importe o ZIP como um novo projeto no Overleaf e selecione `main.tex` como
documento principal, com compilador **pdfLaTeX** e codificação UTF-8.
O documento não exige shell escape, BibTeX, fontes externas nem arquivos do firmware.
Não é um modelo de conformidade integral à ABNT; é uma versão inicial do relatório
técnico, a ajustar às orientações de formatação do professor.

## Conteúdo

- `main.tex`: texto, tabelas, cálculos, diagramas vetoriais e referências.
- `imagens/`: três fotografias e o esquema vetorial exportado do KiCad.
- `evidencias/ERC_esquema_inicial.rpt`: relatório ERC salvo no projeto KiCad.
- `LEIA-ME.md`: instruções e nomes reservados para futuras evidências.
- O PDF de prévia fica na pasta do relatório local; o ZIP contém apenas as fontes.

Preencha o nome completo do autor e o professor nos comandos `\autorrelatorio`
e `\professor`, no início de `main.tex`. A data indica a versão do relatório,
não a data de todos os experimentos.

## Fotografias já incluídas

| Arquivo no Overleaf | Original fornecido | Interpretação |
|---|---|---|
| `imagens/circuito-divisor.jpeg` | CircuitoMontadoTesteDivisorTensao.jpeg | Montagem do teste do divisor, sem inferir continuidade de todos os fios pela foto. |
| `imagens/medicao-vin.jpeg` | medicaoVIN.jpeg | O visor mostra **4,73 V**. |
| `imagens/medicao-divisor.jpeg` | TensaoMedidaDivisorTensao.jpeg | O visor mostra **2,84 V**. |

O registro das medições de 4,7 V e 2,82 V foi mantido separadamente dos valores das fotos.
Ambos os pares são coerentes com a razão 2000/3330. Não se inventou uma causa
para a diferença. As imagens não comprovam amplitude dos pulsos reais do ECHO.

## Como adicionar evidências depois

Envie a foto ou captura para a pasta `imagens/`, com o nome exato listado abaixo.
O comando `\evidencia` detecta automaticamente o arquivo e substitui a caixa
reservada pela imagem. Sem o arquivo, o documento continua compilando.
Se usar outro formato, atualize também a extensão no comando correspondente.

**Após inserir cada imagem, atualize o texto e a legenda com a data, versão,
condições e resultado real do teste.** Colocar uma imagem na pasta não muda
automaticamente o estado de uma pendência no texto ou na tabela de requisitos.
As três fotos atuais também podem ser substituídas por novas cópias, mas as
legendas e leituras precisam ser revisadas se a evidência mudar.

| Nome reservado | Evidência esperada |
|---|---|
| `serial-estados.png` | Medianas e estados, identificando o número de confirmações carregado. |
| `ensaio-regua.jpeg` | Sensor, alvo e régua com referência geométrica identificada. |
| `mqtt-publicacoes.png` | Mensagens reais, tópicos e horários: período e mudança. |
| `mqtt-reconexao-lastwill.png` | Queda, reconexão e Last Will reais, com condições registradas. |
| `broker-acl.png` | Docker, autenticação e testes de permissões. |
| `coletor-validacao.png` | Aceitação e rejeição de mensagens com motivos. |
| `banco-consultas.png` | Dados reais e consultas conferidas. |
| `api-endpoints.png` | Endpoints, horários, idade dos dados e testes 404/422. |
| `dashboard-grafana.png` | Painéis com dados reais e ausência de dados. |

Não coloque senhas, arquivos `secrets.h`, `.env` ou prints com credenciais
no Overleaf ou no ZIP. O pacote deste relatório não inclui esses arquivos.

## Limites desta versão

- Testes físicos iniciais de ocupação: **três** confirmações.
- Código atual: **cinco** confirmações; alteração posterior, sem confirmação
  da versão carregada nos ensaios físicos e sem justificativa experimental estabelecida.
- A preparação da publicação incluiu novos builds sem credenciais e testes host; não foi realizado novo upload.
- Builds e testes host anteriores foram citados como registros da versão inicial.
- MQTT recebeu ensaios básicos de publicação, estados, Last Will por corte de energia e retorno online; consulte a atualização do relatório e ../estado-atual.md.
- Broker em Docker, coletor, banco, API e Grafana são etapas futuras neste repositório.
- Os seis pares régua/sensor são registros pontuais: sem repetições, não permitem
  concluir repetibilidade, incerteza, exatidão global ou calibração final.
- A proposta antiga de divisor de 2,2 kΩ/3,3 kΩ não foi atribuída à montagem atual:
  o relatório usa **1 kΩ + 330 Ω** no ramo superior e **2 kΩ** no inferior.

Os arquivos do firmware e os documentos antigos foram usados como referência
e não foram modificados nesta elaboração.

## Verificação do documento

O LaTeX foi compilado localmente com Tectonic (motor XeTeX) e o PDF de
16 páginas foi renderizado e revisado. Não houve referências indefinidas
nem avisos de conteúdo ultrapassando as margens. No Overleaf, os pacotes
usados são compatíveis com pdfLaTeX; essa compilação específica ainda não
foi executada no serviço. As nove caixas futuras aparecem sem imagens
e não impedem a compilação.

## Revisão de redação e esquema KiCad

O texto utiliza redação técnica impessoal: procedimentos executados, resultados
obtidos e pendências são apresentados como parte do próprio projeto, sem
atribuições como "o autor informou" ou "segundo o autor". A identificação de
autoria na capa permanece, como elemento de apresentação do trabalho.
Não se declara conformidade integral a uma norma específica de redação.

O esquema original de `hardware/MonitorOcupacao/` foi
preservado. Uma cópia vetorial da área do circuito foi incorporada ao relatório
como `imagens/esquema-kicad.pdf`, retirando apenas as margens e o quadro vazio
da folha exportada. Os símbolos, valores e fios não foram modificados.
O resultado do ERC e suas quatro verificações desativadas estão descritos no texto.
A ausência de violações no ERC não comprova os níveis de tensão nem a pinagem
física da DEVKIT. A interface J2 é uma representação lógica de quatro conexões.
