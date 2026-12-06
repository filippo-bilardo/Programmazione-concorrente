"""
Esempio 18 – Race condition tra processi (capitolo 4) – versione Python

N processi incrementano lo stesso contatore in memoria condivisa.
"contatore.value += 1" è lettura + somma + scrittura: se due processi
leggono lo stesso valore, un incremento va perso.

Il GIL di Python NON protegge: ogni processo ha il proprio interprete e il
proprio GIL, e i processi girano davvero in parallelo.

Python è molto più lento del C: qui ogni processo fa 200.000 incrementi.

Esecuzione:  python3 18-race_tra_processi.py [numero_processi]
"""
import ctypes
import mmap
import os
import sys

INCREMENTI = 200_000
n = int(sys.argv[1]) if len(sys.argv) > 1 else 4

memoria = mmap.mmap(-1, ctypes.sizeof(ctypes.c_long))
contatore = ctypes.c_long.from_buffer(memoria)

for _ in range(n):
    if os.fork() == 0:
        for _ in range(INCREMENTI):
            contatore.value += 1                      # sezione critica NON protetta
        os._exit(0)

for _ in range(n):
    os.wait()

atteso = n * INCREMENTI
persi = atteso - contatore.value
print(f"Processi: {n}\nAtteso:   {atteso}\nOttenuto: {contatore.value}\n"
      f"Persi:    {persi} ({100 * persi / atteso:.1f}%)")
