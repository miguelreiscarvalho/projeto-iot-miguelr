import os
import logging
from dotenv import load_dotenv
import paho.mqtt.client as mqtt

# Le o .env e coloca os valores nas variaveis de ambiente
load_dotenv()
HOST = os.getenv("MQTT_HOST")
PORTA = int(os.getenv("MQTT_PORT"))
USUARIO = os.getenv("MQTT_USUARIO")
SENHA = os.getenv("MQTT_SENHA")
TOPICO = os.getenv("MQTT_TOPICO")  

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
    

def ao_receber(cliente, userdata, mensagem):
    texto = mensagem.payload.decode("utf-8", errors="replace")
    logging.info("Recebido em %s: %s", mensagem.topic, texto)


cliente = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id="coletor-miguelr")
cliente.username_pw_set(USUARIO, SENHA)
cliente.on_connect = ao_conectar
cliente.on_disconnect = ao_desconectar
cliente.on_message = ao_receber

cliente.connect(HOST, PORTA, keepalive=30)
cliente.loop_forever()  # fica rodando e reconecta se a conexao cair
