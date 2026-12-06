"""
Esempio 01 – I file descriptor dopo fork() (capitolo 1) – versione Python

Stesso programma di 01-file_descriptor_ereditati.c. Il modulo os di Python
offre le system call quasi con lo stesso nome del C: os.open, os.write,
os.fork, os.wait, os.readlink.

Padre e figlio scrivono a turno nello stesso file: le righe non si
sovrascrivono perché condividono l'offset. Il figlio poi elenca i propri
file descriptor leggendo /proc/self/fd.

Differenza rispetto al C: in Python i file descriptor sono "non ereditabili"
(close-on-exec, PEP 446): dopo fork() il figlio li ha, ma dopo exec() il nuovo
programma no. Per passarli a un exec si usa os.set_inheritable(fd, True).

Esecuzione:  python3 01-file_descriptor_ereditati.py
"""
import os
import sys
import time

fd = os.open("01-diario.txt", os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o644)
print(f"Il padre ha aperto il file con il descriptor {fd}", flush=True)

pid = os.fork()
if pid == 0:                                          # figlio
    for _ in range(3):
        os.write(fd, b"figlio: riga\n")
        time.sleep(0.1)
    print("\nFile descriptor aperti dal figlio (/proc/self/fd):")
    for nome in sorted(os.listdir("/proc/self/fd"), key=int):
        try:
            print(f"  {nome} -> {os.readlink('/proc/self/fd/' + nome)}")
        except OSError:
            pass                                      # il descriptor usato da listdir è già chiuso
    os.close(fd)
    sys.stdout.flush()                                # os._exit() non svuota il buffer di print
    os._exit(0)

for _ in range(3):                                    # padre
    time.sleep(0.05)
    os.write(fd, b"padre:  riga\n")
    time.sleep(0.05)
os.close(fd)
os.wait()

print("\nContenuto di 01-diario.txt (nessuna riga sovrascritta: l'offset è condiviso):", flush=True)
os.execlp("cat", "cat", "01-diario.txt")
