"""
Esempio 11 – Lo scrittore di una FIFO (capitolo 3) – versione Python

Crea /tmp/tpsit_fifo con os.mkfifo() (se esiste già va bene), la apre in
scrittura (open() BLOCCA finché un lettore non la apre) e vi scrive le righe
lette da tastiera, fino a "fine" o Ctrl+D.

Funziona anche insieme alla versione C: per esempio 12-fifo_lettore (C)
con 11-fifo_scrittore.py (Python).

Esecuzione (due terminali):
    terminale 1:  python3 12-fifo_lettore.py
    terminale 2:  python3 11-fifo_scrittore.py
"""
import os
import sys

FIFO = "/tmp/tpsit_fifo"

try:
    os.mkfifo(FIFO, 0o666)
except FileExistsError:
    pass

print(f"[scrittore {os.getpid()}] apro {FIFO}: aspetto un lettore...", flush=True)
with open(FIFO, "w") as fifo:                         # bloccante finché non c'è un lettore
    print('[scrittore] lettore collegato. Scrivi delle righe ("fine" per uscire):', flush=True)
    try:
        for riga in sys.stdin:
            if riga == "fine\n":
                break
            fifo.write(riga)
            fifo.flush()                              # senza flush la riga resterebbe nel buffer
    except BrokenPipeError:
        print("[scrittore] il lettore se n'è andato")
print("[scrittore] fine")                             # uscendo dal with la FIFO è chiusa: il lettore riceve EOF
