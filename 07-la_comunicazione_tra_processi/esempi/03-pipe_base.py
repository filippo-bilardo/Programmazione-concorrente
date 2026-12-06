"""
Esempio 03 – La pipe più semplice (capitolo 2) – versione Python

os.pipe() restituisce la coppia (lettura, scrittura), come pipe(fd) in C.
os.write() e os.read() lavorano con BYTE (bytes), non con stringhe: per
questo si usa b"..." oppure .encode() e .decode().

Esecuzione:  python3 03-pipe_base.py
"""
import os

r, w = os.pipe()
print(f"Pipe creata: lettura = {r}, scrittura = {w}")

for messaggio in ["primo ", "secondo ", "terzo"]:
    n = os.write(w, messaggio.encode())
    print(f'Scritti {n} byte: "{messaggio}"')

dati = os.read(r, 100)                                # legge tutto ciò che c'è (al massimo 100 byte)
print(f'Letti {len(dati)} byte in una sola read(): "{dati.decode()}"')
print("Nota: la pipe trasporta BYTE, non messaggi: i confini tra le write() si perdono.")

os.close(r)
os.close(w)
