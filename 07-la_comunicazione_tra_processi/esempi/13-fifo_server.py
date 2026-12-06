"""
Esempio 13 – Un server con le FIFO (capitolo 3) – versione Python

Stesso protocollo della versione C, quindi si possono mescolare: server
Python con client C, o il contrario. Le struct sono descritte con il modulo
struct nel formato nativo ("@"), che aggiunge gli stessi byte di
allineamento del compilatore C:
    richiesta  "@iq"   pid (int) + 4 byte di riempimento + numero (long) = 16 byte
    risposta   "@qii"  numero (long) + divisori (int) + primo (int)      = 16 byte

Esecuzione:  python3 13-fifo_server.py [numero_massimo_di_richieste]
             poi, in altri terminali:  python3 14-fifo_client.py 17 100 7919
Si ferma con Ctrl+C.
"""
import os
import select
import struct
import sys

FIFO_SERVER = "/tmp/tpsit_server"
RICHIESTA = struct.Struct("@iq")
RISPOSTA = struct.Struct("@qii")


def calcola(n):
    divisori, d = 0, 1
    while d * d <= n:
        if n % d == 0:
            divisori += 1 if d * d == n else 2
        d += 1
    return divisori, divisori == 2


massimo = int(sys.argv[1]) if len(sys.argv) > 1 else -1
try:
    os.mkfifo(FIFO_SERVER, 0o622)
except FileExistsError:
    pass
print(f"[server {os.getpid()}] in ascolto su {FIFO_SERVER} "
      f"(una richiesta = {RICHIESTA.size} byte, PIPE_BUF = {select.PIPE_BUF})", flush=True)

servite = 0
try:
    fd = os.open(FIFO_SERVER, os.O_RDONLY)            # aspetta il primo client
    finto = os.open(FIFO_SERVER, os.O_WRONLY)         # evita EOF quando i client chiudono
    while massimo < 0 or servite < massimo:
        dati = os.read(fd, RICHIESTA.size)
        if len(dati) != RICHIESTA.size:
            continue
        pid, numero = RICHIESTA.unpack(dati)
        try:
            fc = os.open(f"/tmp/tpsit_client_{pid}", os.O_WRONLY)
        except OSError as e:
            print(f"[server] client {pid} non raggiungibile: {e.strerror}")
            continue
        divisori, primo = calcola(numero)
        os.write(fc, RISPOSTA.pack(numero, divisori, int(primo)))
        os.close(fc)
        servite += 1
        print(f"[server] client {pid}: {numero} ha {divisori} divisori{' (primo)' if primo else ''}",
              flush=True)
except KeyboardInterrupt:                             # Ctrl+C
    pass
finally:
    print(f"[server] chiudo dopo {servite} richieste")
    os.unlink(FIFO_SERVER)
