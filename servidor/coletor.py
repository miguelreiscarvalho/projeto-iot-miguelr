import os
import logging
from dotenv import load_dotenv
import paho.mqtt.client as mqtt
import json
import math
from datetime import datetime
import mysql.connector
import db

# Le o .env e coloca os valores nas variaveis de ambiente
load_dotenv()
HOST = os.getenv("MQTT_HOST")
PORTA = int(os.getenv("MQTT_PORT"))
USUARIO = os.getenv("MQTT_USUARIO")
SENHA = os.getenv("MQTT_SENHA")
TOPICO = os.getenv("MQTT_TOPICO")  

# Grandezas aceitas e a faixa valida de cada uma (minimo, maximo).
GRANDEZAS = {
    
    "distancia_cm_1": (2, 400), "ocupado_1":(0, 1),
    "distancia_cm_2": (2, 400), "ocupado_2":(0, 1),
    "distancia_cm_3": (2, 400), "ocupado_3":(0, 1),
    
}

def validar(texto):
    """Devolve (True, dados) se a mensagem for valida, ou (False, motivo)."""
    try:
        dados = json.loads(texto)
        
    except json.JSONDecodeError:
        return False, "JSON invalido"
    
    if not isinstance(dados, dict):
        return False, "JSON nao e um objeto"
    
    for campo in ["dispositivo", "projeto", "leituras"]:
        if campo not in dados:
            return False, "campo faltando: " + campo
    
    leituras = dados["leituras"]
    if not isinstance(leituras, dict) or len(leituras) == 0:
        return False, "leituras vazio ou nao e um objeto"
    
    for nome, valor in leituras.items():
        if nome not in GRANDEZAS:
            return False, "grandeza desconhecida: " + nome
    
        # True/False contam como numero no Python, por isso sao recusados a parte.
        if isinstance(valor, bool) or not isinstance(valor, (int, float)):
            return False, nome + " nao e numerico: "+ str(valor)
        
        #O JSON do Python aceita NaN e Infinity; eles nao sao medidas validas.
        if not math.isfinite(valor):
            return False, nome + " nao e um numero finito"
        minimo, maximo = GRANDEZAS[nome]
        if valor < minimo or valor > maximo:
            return False, nome + " fora da faixa: " + str(valor)
        
        if nome.startswith("ocupado") and valor not in (0, 1):
            return False, nome + " deve ser 0 ou 1: " + str(valor)
        
    return True, dados

# Log com data e hora: serve de evidencia para os testes.
logging.basicConfig(level=logging.INFO,
                     format="%(asctime)s %(levelname)s %(message)s")

def ao_conectar(cliente, userdata, flags, codigo, properties):
    if codigo.is_failure:
        logging.error("Conexao recusada: %s", codigo)
        return
    logging.info("Conectado ao broker como %s", USUARIO)
    # A inscricao fica AQUI, e nao no programa principal
    # toda vez que reconectar, ela e refeita
    cliente.subscribe(TOPICO)
    
def ao_desconectar(cliente, userdata, flags, codigo, properties):
    logging.warning("Desconectado (%s); o paho tenta reconectar sozinho.", codigo)

# Conexao com o MySQL. None = ainda nao conectou, ou caiu e precisa reconectar
conexao = None

def gravar(dados):
    """Grava uma mensagem valida no banco. Se o MySQL falhar, registra e segue."""
    
    global conexao
    # Uma vez por mensagem: todas as linhas dela ficam com o mesmo horario.
    recebido_em = datetime.now()
    
    try:
        if conexao is None or not conexao.is_connected():
            conexao = db.conectar()
            logging.info("Conectado ao MySQL")
        
        dispositivo_id = db.obter_dispositivo_id(conexao, dados["dispositivo"], dados["projeto"])
        quantidade = db.gravar_leituras(conexao, dispositivo_id, dados["leituras"], recebido_em)
        logging.info("Gravadas %d linhas (dispositivo_id=%d)", quantidade, dispositivo_id)
        
    except mysql.connector.Error as erro:
        logging.error("Erro no MySQL, mensagem nao gravada: %s", erro)
        conexao = None # na proxima mensagem, tenta conectar de novo

def ao_receber(cliente, userdata, mensagem):
    texto = mensagem.payload.decode("utf-8", errors="replace")
    valida, resultado = validar(texto)
    if valida:
        logging.info("Valida: %s", resultado["leituras"])
        gravar(resultado)
        
    else:
        logging.warning("Descartada (%s): %s", resultado, texto)


cliente = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="coletor-miguelr")
cliente.username_pw_set(USUARIO, SENHA)
cliente.on_connect = ao_conectar
cliente.on_disconnect = ao_desconectar
cliente.on_message = ao_receber

cliente.connect(HOST, PORTA, keepalive=30)
cliente.loop_forever()  # fica rodando e reconecta se a conexao cair
