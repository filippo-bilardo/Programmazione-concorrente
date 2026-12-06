"""
Esempio 10 – Capacità della pipe e SIGPIPE (capitolo 2) – versione Python

Parte 1 – la pipe ha un buffer limitato (di solito 64 KiB). Con la scrittura
          non bloccante, quando è piena os.write() solleva BlockingIOError.
Parte 2 – scrivere in una pipe senza lettori genera SIGPIPE. Attenzione:
          l'interprete Python IGNORA SIGPIPE, quindi di solito si vede
          l'eccezione BrokenPipeError. Ripristinando l'azione predefinita
          (SIG_DFL) il processo muore come in C.

Esecuzione:  python3 10-capacita_pipe.py
"""
import fcntl
import os
import signal

# --- Parte 1
r, w = os.pipe()
print("Capacità dichiarata dal kernel:", fcntl.fcntl(w, fcntl.F_GETPIPE_SZ), "byte")
os.set_blocking(w, False)
scritti = 0
try:
    while True:
        scritti += os.write(w, b"x" * 1024)
except BlockingIOError as e:
    print(f"Scritti {scritti} byte prima che la pipe fosse piena ({e.strerror})")
os.close(r)
os.close(w)

# --- Parte 2a: SIGPIPE con l'azione predefinita
r, w = os.pipe()
pid = os.fork()
if pid == 0:
    signal.signal(signal.SIGPIPE, signal.SIG_DFL)     # come un programma C
    os.close(r)                                       # nessuno potrà leggere
    os.write(w, b"x")                                 # → SIGPIPE: il processo muore qui
    print("questa riga non viene mai stampata")
    os._exit(0)
os.close(r)
os.close(w)
_, stato = os.waitpid(pid, 0)
if os.WIFSIGNALED(stato):
    sig = os.WTERMSIG(stato)
    print(f"Il figlio è stato ucciso dal segnale {sig} ({signal.strsignal(sig)})")

# --- Parte 2b: SIGPIPE ignorato (il comportamento normale di Python)
r, w = os.pipe()
os.close(r)
try:
    os.write(w, b"x")
except BrokenPipeError as e:
    print(f"Con SIGPIPE ignorato, os.write() solleva BrokenPipeError: {e.strerror}")
os.close(w)
