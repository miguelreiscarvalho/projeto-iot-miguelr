import os
import mysql.connector
from dotenv import load_dotenv

# Le o .env da pasta servidor. O coletor (e depois a API) importam este arquivo.
load_dotenv()


def conectar():
    """Abre e devolve uma conexao com o MySQL usando as variaveis DB_* do .env."""
    return mysql.connector.connect(
        host=os.getenv("DB_HOST"),
        port=int(os.getenv("DB_PORT")),
        user=os.getenv("DB_USUARIO"),
        password=os.getenv("DB_SENHA"),
        database=os.getenv("DB_NOME"),
    )


def obter_dispositivo_id(conexao, nome, projeto):
    """Devolve o id do dispositivo; se ele ainda nao existir, cadastra e devolve o id novo."""
    cursor = conexao.cursor()

    # %s e um marcador: o valor vai separado, na tupla. Nunca concatenar strings.
    # (nome,) com virgula: e uma tupla de um elemento. Sem a virgula seria so uma string.
    cursor.execute("SELECT id FROM dispositivos WHERE nome = %s", (nome,))
    linha = cursor.fetchone()   # uma linha como tupla, ex.: (1,), ou None se nao achou

    if linha is not None:
        cursor.close()
        return linha[0]

    # Primeira mensagem deste ESP: cadastra. O ctiot_app so pode SELECT e INSERT.
    cursor.execute(
        "INSERT INTO dispositivos (nome, projeto) VALUES (%s, %s)",
        (nome, projeto),
    )
    conexao.commit()
    novo_id = cursor.lastrowid  # id gerado pelo AUTO_INCREMENT
    cursor.close()
    return novo_id


def gravar_leituras(conexao, dispositivo_id, leituras, recebido_em):
    """Grava uma linha em 'leituras' para cada grandeza da mensagem. Devolve quantas gravou."""
    linhas = []
    for grandeza, valor in leituras.items():
        linhas.append((dispositivo_id, grandeza, valor, recebido_em))

    cursor = conexao.cursor()
    # executemany roda o mesmo INSERT uma vez para cada tupla da lista.
    cursor.executemany(
        "INSERT INTO leituras (dispositivo_id, grandeza, valor, recebido_em) "
        "VALUES (%s, %s, %s, %s)",
        linhas,
    )
    conexao.commit()            # sem commit, as linhas somem quando a conexao fecha
    quantidade = cursor.rowcount
    cursor.close()
    return quantidade