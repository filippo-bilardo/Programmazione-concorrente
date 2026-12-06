"""
Esempio 08 – Come la shell esegue  ls -1 /usr/bin | wc -l  (capitolo 2) – versione Python

Stessi passi del C: pipe, due fork, dup2 nei figli, exec, il padre chiude
entrambe le estremità e attende. (In un programma Python "vero" si userebbe
subprocess, che fa tutto questo per noi: vedi l'esempio 09.)

Esecuzione:  python3 08-ls_wc.py
"""
import os

r, w = os.pipe()

ls = os.fork()
if ls == 0:
    os.dup2(w, 1)                                     # stdout → pipe
    os.close(r)
    os.close(w)
    os.execlp("ls", "ls", "-1", "/usr/bin")

wc = os.fork()
if wc == 0:
    os.dup2(r, 0)                                     # pipe → stdin
    os.close(r)
    os.close(w)
    os.execlp("wc", "wc", "-l")

os.close(r)                                           # il padre non usa la pipe
os.close(w)
for nome, pid in (("ls", ls), ("wc", wc)):
    _, stato = os.waitpid(pid, 0)
    print(f"{nome} terminato con codice {os.waitstatus_to_exitcode(stato)}")
