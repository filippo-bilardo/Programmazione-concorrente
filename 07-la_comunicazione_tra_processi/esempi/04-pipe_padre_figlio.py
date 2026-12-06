"""
Esempio 04 – Una pipe tra padre e figlio (capitolo 2) – versione Python

Il padre crea la pipe PRIMA di fork(); ognuno chiude l'estremità che non usa;
il figlio legge finché os.read() restituisce b"" (EOF), cioè finché tutte le
estremità di scrittura sono chiuse.

Esecuzione:  python3 04-pipe_padre_figlio.py
"""
import os
import sys
import time

r, w = os.pipe()
pid = os.fork()

if pid == 0:                                          # figlio: lettore
    os.close(w)                                       # non scrive
    totale = 0
    while True:
        dati = os.read(r, 64)
        if not dati:                                  # b"" = EOF
            break
        sys.stdout.write(dati.decode().upper())
        sys.stdout.flush()
        totale += len(dati)
    print(f"[figlio] EOF: ho ricevuto {totale} byte, termino", flush=True)
    os.close(r)
    os._exit(0)

os.close(r)                                           # padre: scrittore
for riga in ["ciao figlio,\n", "ti mando tre righe\n", "attraverso una pipe.\n"]:
    os.write(w, riga.encode())
    time.sleep(1)
os.close(w)                                           # fondamentale: il figlio riceverà EOF
os.waitpid(pid, 0)
print("[padre] il figlio ha finito")
