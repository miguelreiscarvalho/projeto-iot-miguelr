from datetime import datetime, timedelta
from typing import Optional
from zoneinfo import ZoneInfo

import mysql.connector
from fastapi import FastAPI, HTTPException, Query
from fastapi.responses import JSONResponse

import db

# Os horarios do banco sao do relogio da VM (America/Sao_Paulo).
# A API devolve ISO 8601 COM o fuso, como o escopo pede.
FUSO = ZoneInfo("America/Sao_Paulo")

# Mesmas grandezas aceitas pelo coletor.
PADRAO_GRANDEZA = r"^(distancia_cm|ocupado)_[1-3]$"

app = FastAPI(title="API do monitor de ocupacao")


@app.exception_handler(mysql.connector.Error)
def erro_do_banco(requisicao, erro):
    # MySQL fora do ar: responde 503 em vez de quebrar com 500.
    return JSONResponse(status_code=503, content={"detail": "banco indisponivel"})


def com_fuso(horario):
    """Hora do banco (sem fuso) -> texto ISO 8601 com -03:00."""
    return horario.replace(tzinfo=FUSO).isoformat()


def idade_em_segundos(horario):
    return round((datetime.now(FUSO) - horario.replace(tzinfo=FUSO)).total_seconds(), 1)


def achar_dispositivo(cursor, nome):
    """Devolve o id do dispositivo ou responde 404."""
    cursor.execute("SELECT id FROM dispositivos WHERE nome = %s", (nome,))
    linha = cursor.fetchone()
    if linha is None:
        raise HTTPException(status_code=404, detail="dispositivo nao encontrado: " + nome)
    return linha[0]


@app.get("/api/dispositivos")
def listar_dispositivos():
    conexao = db.conectar()
    try:
        cursor = conexao.cursor()
        cursor.execute("SELECT nome, projeto, criado_em FROM dispositivos ORDER BY nome")
        return [
            {"nome": nome, "projeto": projeto, "criado_em": com_fuso(criado_em)}
            for (nome, projeto, criado_em) in cursor.fetchall()
        ]
    finally:
        conexao.close()


@app.get("/api/dispositivos/{nome}/ultima")
def ultima_leitura(nome: str, max_idade_s: Optional[float] = Query(default=None, gt=0)):
    conexao = db.conectar()
    try:
        cursor = conexao.cursor()
        dispositivo_id = achar_dispositivo(cursor, nome)
        # Ultima linha de cada grandeza: junta cada leitura com o MAX(recebido_em) da sua grandeza.
        cursor.execute(
            "SELECT l.grandeza, l.valor, l.recebido_em "
            "FROM leituras l "
            "JOIN (SELECT grandeza, MAX(recebido_em) AS ultimo "
            "      FROM leituras WHERE dispositivo_id = %s GROUP BY grandeza) u "
            "  ON u.grandeza = l.grandeza AND u.ultimo = l.recebido_em "
            "WHERE l.dispositivo_id = %s",
            (dispositivo_id, dispositivo_id),
        )
        leituras = {}
        mais_recente = None
        for grandeza, valor, recebido_em in cursor.fetchall():
            if mais_recente is None or recebido_em > mais_recente:
                mais_recente = recebido_em
            idade = idade_em_segundos(recebido_em)
            if max_idade_s is not None and idade > max_idade_s:
                continue
            leituras[grandeza] = {
                "valor": valor,
                "recebido_em": com_fuso(recebido_em),
                "idade_s": idade,
            }
        return {
            "dispositivo": nome,
            # idade da leitura mais nova de todas: e ela que o Grafana usa para "sem dados"
            "idade_s": None if mais_recente is None else idade_em_segundos(mais_recente),
            "leituras": leituras,
        }
    finally:
        conexao.close()


@app.get("/api/dispositivos/{nome}/leituras")
def listar_leituras(
    nome: str,
    grandeza: str = Query(pattern=PADRAO_GRANDEZA),
    horas: int = Query(default=24, ge=1, le=168),
):
    conexao = db.conectar()
    try:
        cursor = conexao.cursor()
        dispositivo_id = achar_dispositivo(cursor, nome)
        desde = datetime.now() - timedelta(hours=horas)
        cursor.execute(
            "SELECT recebido_em, valor FROM leituras "
            "WHERE dispositivo_id = %s AND grandeza = %s AND recebido_em >= %s "
            "ORDER BY recebido_em",
            (dispositivo_id, grandeza, desde),
        )
        return {
            "dispositivo": nome,
            "grandeza": grandeza,
            "horas": horas,
            "leituras": [
                {"recebido_em": com_fuso(recebido_em), "valor": valor}
                for (recebido_em, valor) in cursor.fetchall()
            ],
        }
    finally:
        conexao.close()


@app.get("/api/dispositivos/{nome}/resumo")
def resumo(nome: str, horas: int = Query(default=24, ge=1, le=168)):
    conexao = db.conectar()
    try:
        cursor = conexao.cursor()
        dispositivo_id = achar_dispositivo(cursor, nome)
        desde = datetime.now() - timedelta(hours=horas)
        cursor.execute(
            "SELECT grandeza, MIN(valor), MAX(valor), AVG(valor), COUNT(*) "
            "FROM leituras WHERE dispositivo_id = %s AND recebido_em >= %s "
            "GROUP BY grandeza ORDER BY grandeza",
            (dispositivo_id, desde),
        )
        grandezas = {}
        for grandeza, minimo, maximo, media, quantidade in cursor.fetchall():
            item = {
                "minimo": minimo,
                "maximo": maximo,
                "media": round(media, 3),
                "quantidade": quantidade,
            }
            if grandeza.startswith("ocupado"):
                # ocupado vale 0 ou 1: media x 100 = % do tempo ocupado
                item["pct_ocupado"] = round(media * 100, 1)
            grandezas[grandeza] = item
        return {"dispositivo": nome, "horas": horas, "grandezas": grandezas}
    finally:
        conexao.close()