"""
Esempio 26 – Confronto delle prestazioni dei meccanismi IPC (capitolo 5) – versione Python

Il padre invia MB megabyte a un figlio con: pipe, FIFO, socketpair,
multiprocessing.Queue (la "coda di messaggi" tipica di Python, che usa una
pipe e serializza i dati con pickle) e memoria condivisa (mmap con un buffer
circolare di 4 blocchi da 64 KiB e due semafori).

Python aggiunge il proprio costo a ogni operazione: i numeri sono più bassi
di quelli del C, ma il confronto tra i meccanismi resta istruttivo.

Esecuzione:  python3 26-confronto_prestazioni.py [MB]     (predefinito 128)
"""
import mmap
import multiprocessing
import os
import socket
import sys
import time

BLOCCO = 64 * 1024
SLOT = 4
FIFO = "/tmp/tpsit_fifo_prestazioni"
DATI = b"x" * BLOCCO

mb = int(sys.argv[1]) if len(sys.argv) > 1 else 128
totale = mb * 1024 * 1024


def figlio_lettore(leggi):
    """Legge con la funzione leggi() fino a EOF ed esce con 0 se ha ricevuto tutto."""
    ricevuti = 0
    while dati := leggi(BLOCCO):
        ricevuti += len(dati)
    os._exit(0 if ricevuti == totale else 1)


def stampa(nome, inizio, pid):
    _, stato = os.waitpid(pid, 0)
    t = time.perf_counter() - inizio
    esito = "ok" if os.waitstatus_to_exitcode(stato) == 0 else "DATI ERRATI"
    print(f"{nome:<22} {t:8.3f} s  {mb / t:9.0f} MB/s  {esito}", flush=True)


def prova_pipe():
    r, w = os.pipe()
    inizio = time.perf_counter()
    pid = os.fork()
    if pid == 0:
        os.close(w)
        figlio_lettore(lambda n: os.read(r, n))
    os.close(r)
    for _ in range(totale // BLOCCO):
        os.write(w, DATI)                             # su una pipe bloccante scrive tutto il blocco
    os.close(w)
    stampa("pipe", inizio, pid)


def prova_fifo():
    if os.path.exists(FIFO):
        os.unlink(FIFO)
    os.mkfifo(FIFO, 0o600)
    inizio = time.perf_counter()
    pid = os.fork()
    if pid == 0:
        fd = os.open(FIFO, os.O_RDONLY)
        figlio_lettore(lambda n: os.read(fd, n))
    fd = os.open(FIFO, os.O_WRONLY)
    for _ in range(totale // BLOCCO):
        os.write(fd, DATI)
    os.close(fd)
    stampa("FIFO", inizio, pid)
    os.unlink(FIFO)


def prova_socketpair():
    a, b = socket.socketpair()
    inizio = time.perf_counter()
    pid = os.fork()
    if pid == 0:
        a.close()
        figlio_lettore(b.recv)
    b.close()
    for _ in range(totale // BLOCCO):
        a.sendall(DATI)
    a.close()
    stampa("socket UNIX", inizio, pid)


def prova_coda():
    coda = multiprocessing.Queue(maxsize=10)
    inizio = time.perf_counter()
    pid = os.fork()
    if pid == 0:
        figlio_lettore(lambda n: coda.get())          # b"" fa da messaggio di fine
    for _ in range(totale // BLOCCO):
        coda.put(DATI)
    coda.put(b"")
    stampa("multiprocessing.Queue", inizio, pid)


def prova_memoria_condivisa():
    anello = mmap.mmap(-1, SLOT * BLOCCO)
    vuoti = multiprocessing.Semaphore(SLOT)
    pieni = multiprocessing.Semaphore(0)
    blocchi = totale // BLOCCO
    inizio = time.perf_counter()
    pid = os.fork()
    if pid == 0:
        ricevuti = 0
        for i in range(blocchi):
            pieni.acquire()
            k = (i % SLOT) * BLOCCO
            copia = anello[k:k + BLOCCO]              # "leggere" i dati: una copia, come read()
            vuoti.release()
            ricevuti += len(copia)
        os._exit(0 if ricevuti == totale else 1)
    for i in range(blocchi):
        vuoti.acquire()
        k = (i % SLOT) * BLOCCO
        anello[k:k + BLOCCO] = DATI                   # "scrivere" i dati, come write()
        pieni.release()
    stampa("memoria condivisa", inizio, pid)
    anello.close()


print(f"Trasferimento di {mb} MB dal padre al figlio\n")
print(f"{'Meccanismo':<22} {'Tempo':>10}  {'Velocità':>14}  Controllo", flush=True)
prova_pipe()
prova_fifo()
prova_socketpair()
prova_coda()
prova_memoria_condivisa()
