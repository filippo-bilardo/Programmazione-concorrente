"""
Esempio 07 – Ridirigere lo standard output con dup2() (capitolo 2) – versione Python

os.dup2(fd_file, 1) fa puntare il descriptor 1 (standard output) al file:
print() scrive in sys.stdout, che usa il descriptor 1, quindi finisce nel
file. Prima di ridirigere bisogna svuotare il buffer con sys.stdout.flush().

Esecuzione:  python3 07-dup2_ridirezione.py
"""
import os
import sys

print("1) Questa riga va sul terminale")
sys.stdout.flush()                                    # svuota il buffer PRIMA di ridirigere

fd = os.open("07-uscita.txt", os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o644)
stdout_salvato = os.dup(1)                            # copia del terminale
os.dup2(fd, 1)                                        # ora 1 = 07-uscita.txt
os.close(fd)
print("2) Questa riga finisce nel file 07-uscita.txt")
print("3) Anche questa")
sys.stdout.flush()

os.dup2(stdout_salvato, 1)                            # ripristina il terminale
os.close(stdout_salvato)
print("4) Di nuovo sul terminale. Contenuto del file:", flush=True)
os.execlp("cat", "cat", "07-uscita.txt")
