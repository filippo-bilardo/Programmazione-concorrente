"""
Esempio 24 – Un server con i socket di dominio UNIX (capitolo 5) – versione Python

Stessi passi del C con il modulo socket: socket(), bind(), listen(),
accept(), e un figlio creato con os.fork() per ogni client. Il servizio
rimanda ogni messaggio in maiuscolo. Funziona con il client C e con quello
Python. (Nei programmi Python "veri" si usa spesso socketserver o asyncio.)

Esecuzione:  python3 24-unix_socket_server.py [numero_massimo_di_client]
             poi, in altri terminali:  python3 25-unix_socket_client.py ciao mondo
Si ferma con Ctrl+C.
"""
import os
import signal
import socket
import sys

PERCORSO = "/tmp/tpsit_socket"


def servi(client, numero):
    print(f"  [figlio {os.getpid()}] servo il client n. {numero}", flush=True)
    with client:
        while dati := client.recv(256):
            client.sendall(dati.upper())
    print(f"  [figlio {os.getpid()}] il client n. {numero} si è disconnesso", flush=True)


massimo = int(sys.argv[1]) if len(sys.argv) > 1 else -1
signal.signal(signal.SIGCHLD, signal.SIG_IGN)         # i figli terminati non diventano zombie

if os.path.exists(PERCORSO):
    os.unlink(PERCORSO)                               # bind fallisce se il file esiste già
server = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
server.bind(PERCORSO)
server.listen(5)
print(f"[server {os.getpid()}] in ascolto su {PERCORSO}", flush=True)

serviti = 0
try:
    while massimo < 0 or serviti < massimo:
        client, _ = server.accept()
        serviti += 1
        if os.fork() == 0:
            server.close()                            # il figlio non accetta altri client
            servi(client, serviti)
            os._exit(0)
        client.close()                                # il padre non parla con il client
except KeyboardInterrupt:
    pass
finally:
    print(f"[server] chiudo dopo {serviti} client", flush=True)
    server.close()
    os.unlink(PERCORSO)
