"""
Esempio 25 – Il client per il server dell'esempio 24 (capitolo 5) – versione Python

Si collega a /tmp/tpsit_socket, invia ogni messaggio passato sulla riga di
comando e stampa la risposta. Funziona con il server C e con quello Python.

Esecuzione:  python3 25-unix_socket_client.py ciao mondo     (con il server già avviato)
"""
import os
import socket
import sys
import time

PERCORSO = "/tmp/tpsit_socket"

if len(sys.argv) < 2:
    sys.exit(f"Uso: {sys.argv[0]} messaggio [messaggio...]")

with socket.socket(socket.AF_UNIX, socket.SOCK_STREAM) as s:
    try:
        s.connect(PERCORSO)
    except (FileNotFoundError, ConnectionRefusedError) as e:
        sys.exit(f"connect: {e.strerror}. Il server è in esecuzione?")
    for messaggio in sys.argv[1:]:
        s.sendall(messaggio.encode())
        risposta = s.recv(256).decode()
        print(f'[client {os.getpid()}] "{messaggio}" → "{risposta}"', flush=True)
        time.sleep(1)                                 # per vedere più client contemporanei
