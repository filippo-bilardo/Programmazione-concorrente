"""
Esempio 09 – popen(): pipe e fork in una sola chiamata (capitolo 2) – versione Python

os.popen() è l'equivalente di popen() del C. Oggi in Python si preferisce il
modulo subprocess: non passa dalla shell (niente rischio di iniezione di
comandi) e permette di collegare stdin, stdout e stderr. Qui li vediamo tutti
e due.

Esecuzione:  python3 09-popen.py
"""
import os
import subprocess

# 1) leggere l'output di un comando
with os.popen("uname -sr") as f:
    print("Il sistema è:", f.readline().strip())

# 2) scrivere nell'input di un comando
print("Mando cinque nomi a sort:", flush=True)
with os.popen("sort", "w") as f:
    for nome in ["Zeno", "Anna", "Marco", "Bea", "Carlo"]:
        f.write(nome + "\n")
# all'uscita dal with la pipe si chiude: sort riceve EOF, ordina e stampa

# 3) lo stesso con subprocess: input e output in una sola chiamata
risultato = subprocess.run(["sort", "-r"], input="Zeno\nAnna\nMarco\n",
                           capture_output=True, text=True)
print("subprocess, ordine inverso:", risultato.stdout.split())
