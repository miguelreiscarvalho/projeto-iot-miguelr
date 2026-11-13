# Revisão da publicação pública — 13/11/2026

## Conteúdo selecionado

- Firmware modular ESP32 e exemplo de configuração sem credenciais reais.
- Testes host e configuração PlatformIO com bibliotecas fixadas.
- Projeto KiCad criado manualmente, esquema em PDF e registro ERC.
- Relatório parcial em LaTeX, PDF revisado, ZIP para Overleaf e fotografias.
- Capturas MQTT de estados e status, sem telas de configuração de senhas.
- Orientações para as etapas futuras de broker, servidor, banco e Grafana.

Os PDFs originais do material didático não são redistribuídos neste repositório;
são apenas referenciados no relatório. As bibliotecas do PlatformIO não foram
copiadas para a árvore pública; são obtidas pelo gerenciador de dependências.

## Itens mantidos fora do Git

`secrets.h`, arquivos `.env`, arquivo de senhas do broker, diretórios de dados e
logs dos serviços, `.pio`, binários/ELF/executáveis e intermediários do LaTeX.
Sessões, locks e histórico local do KiCad também foram excluídos.
O protótipo automático anterior não foi publicado: o projeto válido é o criado
manualmente em `hardware/MonitorOcupacao/`.

## Verificações realizadas antes do envio

1. Inspeção do índice Git, sem commits anteriores que pudessem conter segredos.
2. Comparação dos arquivos selecionados com o SSID e as senhas locais, lidos
   apenas para conferência e sem impressão dos valores.
3. Busca de padrões de tokens e chaves privadas, incluindo conteúdo do ZIP.
4. Leitura do texto dos PDFs para a mesma conferência e verificação de anexos.
5. Inspeção visual das fotografias e capturas selecionadas, além de verificação
   de ausência de localização GPS nos metadados EXIF das imagens.
6. Conferência do ZIP Overleaf: somente fontes, imagens e ERC, sem arquivos de
   configuração de rede, programas ou binários do firmware.
7. Confirmação de que o exemplo mantém `REDE_CONFIGURADA false` e placeholders.

A varredura anterior a este registro examinou 47 arquivos no índice, 7 membros
do ZIP, 4 documentos PDF (incluindo o membro do ZIP) e 10 imagens contando as
cópias internas do pacote. Não foram encontradas ocorrências nas verificações
descritas. Este registro acrescenta um arquivo Markdown ao conjunto publicado.
Essa revisão é específica desta versão e deve ser repetida em futuras mudanças;
não constitui garantia universal de ausência de dados sensíveis.

## Compilação e testes

- PlatformIO `esp32dev`: SUCCESS em cópia limpa, sem `secrets.h`.
- PlatformIO `simulado`: SUCCESS na mesma condição.
- Testes host: mediana, faixa, valores inválidos, temporização lógica e captura
  simulada do ECHO passaram. O teste da lógica mantém o caso de três confirmações.
- Teste do `main.cpp`: passou com as cinco confirmações do código atual,
  periodicidade lógica, troca de estado, dados antigos/inválidos, reconexão
  simulada e retry da fila. A rede nesse teste é um substituto, não um broker real.
- ERC do esquema manual: zero violações nas verificações habilitadas. As quatro
  verificações desativadas permanecem descritas no registro original.
- LaTeX recompilado e PDF de 16 páginas renderizado e revisado; referências resolvidas.

O login antes fixo no fonte passou para a macro opcional `MQTT_USERNAME` no
arquivo local ignorado. O login já utilizado foi preservado localmente; sem a
macro, o código mantém o padrão `esp-<ALUNO>`. Não foi realizado novo upload
durante a preparação da publicação. Os testes físicos e as pendências estão
separados em [estado-atual.md](estado-atual.md).
