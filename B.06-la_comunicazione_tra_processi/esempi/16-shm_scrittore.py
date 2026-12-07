"""
Esempio 16 – Scrivere in una memoria condivisa POSIX (capitolo 4) – versione Python

Su Linux shm_open("/tpsit_bacheca") crea il file /dev/shm/tpsit_bacheca, che
sta in RAM (file system tmpfs). In Python lo si apre con os.open(), si fissa la
dimensione con os.ftruncate() e lo si mappa con mmap: sono gli stessi passi
del C. (Il modulo multiprocessing.shared_memory fa la stessa cosa in modo più
portabile, ma su Python 3.10 cancella la memoria all'uscita del processo.)

La struttura è la stessa della versione C (formato struct "@iiq200s",
216 byte): si può scrivere con Python e leggere con C, o il contrario.

Esecuzione:  python3 16-shm_scrittore.py "Verifica di TPSIT martedì"
             ls -l /dev/shm
             python3 17-shm_lettore.py
"""
import mmap
import os
import struct
import sys
import time

PERCORSO = "/dev/shm/tpsit_bacheca"                   # = shm_open("/tpsit_bacheca")
BACHECA = struct.Struct("@iiq200s")                   # avvisi, autore, quando, testo[200]

testo = sys.argv[1] if len(sys.argv) > 1 else "Avviso di prova"

fd = os.open(PERCORSO, os.O_CREAT | os.O_RDWR, 0o644)
os.ftruncate(fd, BACHECA.size)
with mmap.mmap(fd, BACHECA.size, mmap.MAP_SHARED) as m:
    os.close(fd)                                      # la mappatura resta valida
    avvisi, _, _, _ = BACHECA.unpack_from(m)          # una nuova shm parte da zero
    avvisi += 1
    BACHECA.pack_into(m, 0, avvisi, os.getpid(), int(time.time()), testo.encode()[:199])
    print(f'Scritto l\'avviso n. {avvisi} in {PERCORSO} ({BACHECA.size} byte): "{testo}"')
