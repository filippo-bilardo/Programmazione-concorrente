"""
Esempio 06 – Comunicazione nei due sensi con due pipe (capitolo 2) – versione Python

Due pipe: richieste (padre → figlio) e risposte (figlio → padre). I numeri
viaggiano in binario con il modulo struct: "q" = intero a 8 byte, come
"long" in C su Linux a 64 bit.

Esecuzione:  python3 06-pipe_bidirezionale.py
"""
import os
import struct

FORMATO = "q"
DIM = struct.calcsize(FORMATO)                        # 8 byte

richieste_r, richieste_w = os.pipe()
risposte_r, risposte_w = os.pipe()

pid = os.fork()
if pid == 0:                                          # figlio: servizio
    os.close(richieste_w)
    os.close(risposte_r)
    while True:
        dati = os.read(richieste_r, DIM)
        if len(dati) < DIM:                           # EOF
            break
        (x,) = struct.unpack(FORMATO, dati)
        os.write(risposte_w, struct.pack(FORMATO, x * x))
    os._exit(0)

os.close(richieste_r)                                 # padre: cliente
os.close(risposte_w)
for x in range(1, 6):
    os.write(richieste_w, struct.pack(FORMATO, x))
    (y,) = struct.unpack(FORMATO, os.read(risposte_r, DIM))
    print(f"Padre: ho chiesto il quadrato di {x}, il figlio risponde {y}")
os.close(richieste_w)                                 # il figlio riceve EOF e termina
os.close(risposte_r)
os.waitpid(pid, 0)
