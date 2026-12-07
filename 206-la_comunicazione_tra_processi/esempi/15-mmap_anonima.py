"""
Esempio 15 – Memoria condivisa tra padre e figlio con mmap() (capitolo 4) – versione Python

mmap.mmap(-1, dimensione) crea una zona di memoria anonima e, su Linux,
CONDIVISA (MAP_SHARED) tra il processo e i figli creati dopo. Con ctypes
si "appoggia" sopra un intero C, come un puntatore int* del C.

Una variabile Python normale, invece, dopo fork() è una copia.

Esecuzione:  python3 15-mmap_anonima.py
"""
import ctypes
import mmap
import os

normale = 10                                          # copiata da fork()

memoria = mmap.mmap(-1, ctypes.sizeof(ctypes.c_int))  # MAP_SHARED | MAP_ANONYMOUS
condivisa = ctypes.c_int.from_buffer(memoria)         # un int che vive nella memoria condivisa
condivisa.value = 10

pid = os.fork()
if pid == 0:
    normale = 99
    condivisa.value = 99
    print(f"Figlio: normale = {normale}, condivisa = {condivisa.value}", flush=True)
    os._exit(0)

os.waitpid(pid, 0)
print(f"Padre:  normale = {normale}, condivisa = {condivisa.value}")
print("Solo la memoria creata con mmap è la STESSA memoria fisica per padre e figlio.")
