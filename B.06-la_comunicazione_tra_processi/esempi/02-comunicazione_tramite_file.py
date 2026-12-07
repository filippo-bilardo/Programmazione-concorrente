"""
Esempio 02 – Comunicare tramite un file, e i suoi limiti (capitolo 1) – versione Python

Il figlio calcola un risultato e lo scrive in un file, il padre lo legge.
Se il padre legge troppo presto trova il file vuoto: deve aspettare la fine
del figlio con os.waitpid(). I dati passano dal disco e vanno cancellati a
mano. Le pipe (capitolo 2) risolvono questi problemi.

Esecuzione:  python3 02-comunicazione_tramite_file.py
"""
import os
import time

FILE = "02-risultato.txt"


def leggi_risultato(quando):
    try:
        with open(FILE) as f:
            print(f"Padre ({quando}): il risultato è {int(f.read())}")
    except (FileNotFoundError, ValueError):
        print(f"Padre ({quando}): il file non c'è o è vuoto!")


if os.path.exists(FILE):
    os.remove(FILE)

pid = os.fork()
if pid == 0:                                          # figlio: calcolo lento
    somma = sum(i * i for i in range(1, 1001))
    time.sleep(1)
    with open(FILE, "w") as f:
        f.write(f"{somma}\n")
    os._exit(0)

leggi_risultato("subito dopo fork")                   # troppo presto
os.waitpid(pid, 0)
leggi_risultato("dopo waitpid")                       # ora il dato è pronto
os.remove(FILE)
