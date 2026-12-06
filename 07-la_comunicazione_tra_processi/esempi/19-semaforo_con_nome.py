"""
Esempio 19 – Mutua esclusione con un semaforo POSIX con nome (capitolo 4) – versione Python

È l'esempio 18 corretto con un semaforo di valore iniziale 1 (un mutex).

La libreria standard di Python non offre sem_open(): il semaforo con nome si
crea chiamando direttamente la libreria C con ctypes, con gli stessi nomi e
argomenti del C. (Per i semafori senza nome tra processi c'è
multiprocessing.Semaphore: vedi l'esempio 20. Fuori dalla libreria standard
c'è il pacchetto posix_ipc.)

Esecuzione:  python3 19-semaforo_con_nome.py [numero_processi]
"""
import ctypes
import ctypes.util
import mmap
import os
import sys
import time

INCREMENTI = 200_000
BLOCCO = 1000                                         # incrementi per ogni ingresso
NOME_SEM = b"/tpsit_mutex"

# --- le funzioni dei semafori POSIX, prese dalla libreria C
libc = ctypes.CDLL(ctypes.util.find_library("pthread") or ctypes.util.find_library("c"),
                   use_errno=True)
libc.sem_open.restype = ctypes.c_void_p               # sem_t *
libc.sem_open.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_uint, ctypes.c_uint]
for nome in ("sem_wait", "sem_post", "sem_close"):
    getattr(libc, nome).argtypes = [ctypes.c_void_p]
libc.sem_unlink.argtypes = [ctypes.c_char_p]

n = int(sys.argv[1]) if len(sys.argv) > 1 else 4

memoria = mmap.mmap(-1, ctypes.sizeof(ctypes.c_long))
contatore = ctypes.c_long.from_buffer(memoria)

libc.sem_unlink(NOME_SEM)                             # elimina eventuali avanzi
mutex = libc.sem_open(NOME_SEM, os.O_CREAT | os.O_EXCL, 0o600, 1)   # valore iniziale 1
if not mutex:                                         # SEM_FAILED: ctypes lo restituisce come None
    sys.exit(f"sem_open: {os.strerror(ctypes.get_errno())}")

inizio = time.perf_counter()
for _ in range(n):
    if os.fork() == 0:                                # il figlio eredita il semaforo aperto
        for _ in range(0, INCREMENTI, BLOCCO):
            libc.sem_wait(mutex)                      # ---- inizio sezione critica
            for _ in range(BLOCCO):
                contatore.value += 1
            libc.sem_post(mutex)                      # ---- fine sezione critica
        libc.sem_close(mutex)
        os._exit(0)

for _ in range(n):
    os.wait()

atteso = n * INCREMENTI
print(f"Processi: {n}\nAtteso:   {atteso}\nOttenuto: {contatore.value}  "
      f"({'corretto' if contatore.value == atteso else 'ERRORE'})\n"
      f"Tempo:    {time.perf_counter() - inizio:.3f} s")

libc.sem_close(mutex)
libc.sem_unlink(NOME_SEM)                             # altrimenti resta in /dev/shm
