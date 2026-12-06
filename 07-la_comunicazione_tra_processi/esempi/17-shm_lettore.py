"""
Esempio 17 – Leggere una memoria condivisa POSIX (capitolo 4) – versione Python

Apre in sola lettura /dev/shm/tpsit_bacheca, creata dall'esempio 16 (C o
Python), la mappa con PROT_READ, stampa il contenuto e, con l'opzione -r, la
rimuove (equivale a shm_unlink()).

Esecuzione:  python3 17-shm_lettore.py        (legge)
             python3 17-shm_lettore.py -r     (legge e rimuove)
"""
import mmap
import os
import struct
import sys
import time

PERCORSO = "/dev/shm/tpsit_bacheca"
BACHECA = struct.Struct("@iiq200s")

try:
    fd = os.open(PERCORSO, os.O_RDONLY)
except FileNotFoundError:
    sys.exit("Memoria condivisa assente: esegui prima 16-shm_scrittore")

dimensione = os.fstat(fd).st_size
if dimensione < BACHECA.size:
    sys.exit(f"Dimensione inattesa: {dimensione} byte")
with mmap.mmap(fd, BACHECA.size, mmap.MAP_SHARED, mmap.PROT_READ) as m:
    os.close(fd)
    avvisi, autore, quando, testo = BACHECA.unpack_from(m)

testo = testo.split(b"\0", 1)[0].decode()             # la stringa C finisce al primo byte 0
data = time.strftime("%d/%m/%Y %H:%M:%S", time.localtime(quando))
print(f'Bacheca ({dimensione} byte): avviso n. {avvisi} del processo {autore}, {data}\n  "{testo}"')

if len(sys.argv) > 1 and sys.argv[1] == "-r":
    os.unlink(PERCORSO)                               # = shm_unlink("/tpsit_bacheca")
    print("Memoria condivisa /tpsit_bacheca rimossa")
