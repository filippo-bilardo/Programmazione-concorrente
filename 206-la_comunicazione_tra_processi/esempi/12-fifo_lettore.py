"""
Esempio 12 – Il lettore di una FIFO (capitolo 3) – versione Python

Apre /tmp/tpsit_fifo in lettura (BLOCCA finché non arriva uno scrittore),
stampa le righe ricevute e termina all'EOF, cioè quando l'ultimo scrittore ha
chiuso. Alla fine cancella la FIFO con os.unlink().

Esecuzione:  python3 12-fifo_lettore.py      (poi lo scrittore in un altro terminale)
"""
import os

FIFO = "/tmp/tpsit_fifo"

try:
    os.mkfifo(FIFO, 0o666)
except FileExistsError:
    pass

print(f"[lettore {os.getpid()}] apro {FIFO}: aspetto uno scrittore...", flush=True)
n = 0
with open(FIFO) as fifo:
    print("[lettore] scrittore collegato", flush=True)
    for riga in fifo:                                 # il ciclo finisce all'EOF
        n += 1
        print(f"[lettore] riga {n}: {riga}", end="", flush=True)

print(f"[lettore] EOF: tutti gli scrittori hanno chiuso. Righe ricevute: {n}")
os.unlink(FIFO)                                       # rimuove il nome dal file system
