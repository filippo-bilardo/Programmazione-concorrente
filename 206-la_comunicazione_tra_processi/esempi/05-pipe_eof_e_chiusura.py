"""
Esempio 05 – Perché bisogna chiudere le estremità inutilizzate (capitolo 2) – versione Python

Se il figlio lettore non chiude la PROPRIA copia dell'estremità di scrittura,
os.read() non restituisce mai EOF: c'è sempre uno scrittore aperto (lui
stesso). Un allarme dopo 2 secondi sblocca la prova 1.

Esecuzione:  python3 05-pipe_eof_e_chiusura.py
"""
import os
import signal


def allarme(sig, frame):
    os.write(1, b"  [figlio] 2 secondi senza EOF: sono bloccato in read()! Esco.\n")
    os._exit(1)


def prova(chiudi_scrittura):
    r, w = os.pipe()
    pid = os.fork()
    if pid == 0:
        signal.signal(signal.SIGALRM, allarme)
        signal.alarm(2)
        if chiudi_scrittura:
            os.close(w)                               # la riga che fa la differenza
        letti = 0
        while os.read(r, 1):
            letti += 1
        print(f"  [figlio] EOF ricevuto dopo {letti} byte", flush=True)
        os._exit(0)

    os.close(r)
    os.write(w, b"dati")
    os.close(w)                                       # il padre chiude correttamente
    _, stato = os.waitpid(pid, 0)
    print(f"  [padre] il figlio è terminato con codice {os.waitstatus_to_exitcode(stato)}", flush=True)


print("Prova 1: il figlio dimentica di chiudere la scrittura", flush=True)
prova(False)
print("Prova 2: il figlio chiude la scrittura", flush=True)
prova(True)
