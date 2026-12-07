"""
Esempio 14 – Il client per il server dell'esempio 13 (capitolo 3) – versione Python

Crea la propria FIFO di risposta /tmp/tpsit_client_<PID>, invia una richiesta
per ogni numero passato sulla riga di comando, legge le risposte e alla fine
cancella la propria FIFO. Funziona sia con il server C sia con quello Python.

Esecuzione:  python3 14-fifo_client.py 17 100 7919     (con il server già avviato)
"""
import os
import struct
import sys

FIFO_SERVER = "/tmp/tpsit_server"
RICHIESTA = struct.Struct("@iq")
RISPOSTA = struct.Struct("@qii")

if len(sys.argv) < 2:
    sys.exit(f"Uso: {sys.argv[0]} numero [numero...]")

mia_fifo = f"/tmp/tpsit_client_{os.getpid()}"
os.mkfifo(mia_fifo, 0o600)
try:
    try:
        fs = os.open(FIFO_SERVER, os.O_WRONLY | os.O_NONBLOCK)   # non bloccare se il server non c'è
    except (FileNotFoundError, OSError):
        sys.exit("Il server non è in esecuzione")

    for arg in sys.argv[1:]:
        os.write(fs, RICHIESTA.pack(os.getpid(), int(arg)))
        fr = os.open(mia_fifo, os.O_RDONLY)           # il server la aprirà in scrittura
        numero, divisori, primo = RISPOSTA.unpack(os.read(fr, RISPOSTA.size))
        os.close(fr)
        print(f"[client {os.getpid()}] {numero}: {divisori} divisori, "
              f"{'PRIMO' if primo else 'non primo'}")
    os.close(fs)
finally:
    os.unlink(mia_fifo)
