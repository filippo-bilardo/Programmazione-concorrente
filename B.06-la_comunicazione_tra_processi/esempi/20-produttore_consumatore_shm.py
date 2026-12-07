"""
Esempio 20 – Produttore-consumatore tra processi (capitolo 4) – versione Python

Un produttore (il padre) e due consumatori (figli) condividono un buffer
circolare di 5 posizioni in memoria condivisa (mmap + ctypes). I tre
semafori vuoti, pieni e mutex sono oggetti di multiprocessing: dietro c'è
un semaforo POSIX, che il figlio eredita con fork().

Per terminare il produttore inserisce -1 per ogni consumatore.

Esecuzione:  python3 20-produttore_consumatore_shm.py
"""
import ctypes
import mmap
import multiprocessing
import os
import time

DIM, PRODOTTI, CONSUMATORI, FINE = 5, 12, 2, -1


class Buffer(ctypes.Structure):                       # come la struct del C, senza i semafori
    _fields_ = [("dati", ctypes.c_int * DIM), ("inizio", ctypes.c_int), ("fine", ctypes.c_int)]


memoria = mmap.mmap(-1, ctypes.sizeof(Buffer))
b = Buffer.from_buffer(memoria)                       # in, out partono da 0

vuoti = multiprocessing.Semaphore(DIM)                # posizioni libere
pieni = multiprocessing.Semaphore(0)                  # posizioni occupate
mutex = multiprocessing.Lock()                        # protegge gli indici


def inserisci(valore):
    vuoti.acquire()                                   # = sem_wait(&vuoti)
    with mutex:
        b.dati[b.inizio] = valore
        b.inizio = (b.inizio + 1) % DIM
    pieni.release()                                   # = sem_post(&pieni)


def preleva():
    pieni.acquire()
    with mutex:
        valore = b.dati[b.fine]
        b.fine = (b.fine + 1) % DIM
    vuoti.release()
    return valore


for c in range(1, CONSUMATORI + 1):
    if os.fork() == 0:                                # consumatore
        consumati = 0
        while (valore := preleva()) != FINE:
            print(f"    consumatore {c} (pid {os.getpid()}) preleva {valore:2}", flush=True)
            consumati += 1
            time.sleep(0.15)                          # consumare è lento
        print(f"    consumatore {c}: ricevuto FINE dopo {consumati} elementi", flush=True)
        os._exit(0)

for i in range(1, PRODOTTI + 1):                      # il padre è il produttore
    inserisci(i)
    print(f"produttore inserisce {i:2} (posti liberi: {vuoti.get_value()})", flush=True)
    time.sleep(0.03)
for _ in range(CONSUMATORI):
    inserisci(FINE)

for _ in range(CONSUMATORI):
    os.wait()
print("Tutti i processi hanno terminato")
