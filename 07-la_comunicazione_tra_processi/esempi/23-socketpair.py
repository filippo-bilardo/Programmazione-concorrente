"""
Esempio 23 – Un canale bidirezionale con socketpair() (capitolo 5) – versione Python

socket.socketpair() crea due socket AF_UNIX già collegati: ciascuno si usa
sia per scrivere (sendall) sia per leggere (recv). Il figlio rimanda ogni
parola al contrario.

Esecuzione:  python3 23-socketpair.py
"""
import os
import socket

padre, figlio = socket.socketpair()                   # AF_UNIX, SOCK_STREAM

pid = os.fork()
if pid == 0:                                          # figlio: usa solo "figlio"
    padre.close()
    while parola := figlio.recv(100):                 # b"" = EOF
        figlio.sendall(parola[::-1])                  # la parola al contrario
    figlio.close()
    os._exit(0)

figlio.close()                                        # padre: usa solo "padre"
for parola in ["pipe", "semaforo", "socket", "ingegni"]:
    padre.sendall(parola.encode())
    risposta = padre.recv(100).decode()
    print(f'Padre: "{parola}" → il figlio risponde "{risposta}"')
padre.close()                                         # il figlio riceve EOF
os.waitpid(pid, 0)
