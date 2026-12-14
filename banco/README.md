# Banco - MySQL (semana 3)

MySQL 8.4 na VM, escutando só em `127.0.0.1`. Banco `ctiot`, no formato do
escopo geral (pág. 7): uma linha por grandeza.

## Arquivos

| Arquivo | Para que serve |
| --- | --- |
| `schema.sql` | Cria as tabelas `dispositivos` e `leituras` (rodar uma vez, como admin) |
| `consultas.sql` | 4 consultas por vaga (ver abaixo) |
| `02-exibindo-describe.png` | Print do `SHOW TABLES` e `DESCRIBE` das duas tabelas |

## Tabelas

- `dispositivos(id, nome UNIQUE, projeto, criado_em)`: um registro por ESP.
  O coletor cadastra o dispositivo na primeira mensagem.
- `leituras(id, dispositivo_id, grandeza, valor, recebido_em DATETIME(3))`:
  cada mensagem válida gera **até 6 linhas** (`distancia_cm_1..3` e
  `ocupado_1..3`), todas com o mesmo `recebido_em`, que é a hora de chegada
  gerada pelo coletor. Índice `idx_consulta(dispositivo_id, grandeza,
  recebido_em)`.

Mensagem descartada pela `validar()` não é gravada.

## Usuários

- Admin: `sudo mysql` (cria tabelas, consulta tudo).
- `ctiot_app`@`127.0.0.1`: usado pelo coletor, **só `SELECT` e `INSERT`** em
  `ctiot.*`. `CREATE TABLE` é negado (ERROR 1142), o que prova o privilégio
  mínimo. Login: `mysql -h 127.0.0.1 -u ctiot_app -p ctiot` (TCP, não socket).
  A senha fica só no `servidor/.env` da VM.

## Como aplicar e consultar (na VM)

```bash
sudo mysql < banco/schema.sql        # uma vez
sudo mysql < banco/consultas.sql     # roda as 4 consultas
```

## Consultas (`consultas.sql`)

| # | O que mostra |
| --- | --- |
| 1 | % do tempo ocupado nas últimas 24 h, por vaga (média de `ocupado_N` x 100) |
| 2 | % ocupado por hora do dia, por vaga |
| 3 | Distância média com a vaga ocupada e com ela livre (junta `ocupado_N` e `distancia_cm_N` da mesma mensagem) |
| 4 | Última mudança de estado de cada vaga (usa `LAG` e `ROW_NUMBER`) |

Todas fazem `JOIN` com `dispositivos` para mostrar o nome do ESP.

**Limites a lembrar:**

- A média de `ocupado` x 100 só aproxima o % do tempo ocupado: o ESP publica
  a cada ~10 s e também na hora de cada mudança de estado, então as amostras
  não são igualmente espaçadas e as trocas de estado pesam um pouco mais.
- A consulta 1 usa `NOW()`: dados com mais de 24 h ficam de fora, e a 4 só
  retorna vagas que realmente mudaram de estado.
- `recebido_em` vem do relógio da VM: confira `timedatectl` antes de gravar ou
  de tirar prints de prova.
