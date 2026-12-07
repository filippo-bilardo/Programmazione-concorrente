"""
Esempio 21 – Inviare messaggi su una coda di messaggi POSIX (capitolo 5) – versione Python

La libreria standard di Python non offre le code di messaggi POSIX: qui le
funzioni mq_open, mq_send, mq_getattr e mq_close della libreria C si chiamano
con ctypes, con gli stessi argomenti del C. La coda è la stessa della
versione C: si può inviare con Python e ricevere con C, o il contrario.
(Fuori dalla libreria standard c'è il pacchetto posix_ipc; per far
comunicare processi Python tra loro si usa di solito multiprocessing.Queue.)

Esecuzione:  python3 21-mq_invia.py                       (5 messaggi di prova)
             python3 21-mq_invia.py 7 "testo" 2 "altro"   (coppie priorità testo)
             python3 22-mq_ricevi.py
"""
import ctypes
import ctypes.util
import os
import sys

NOME_CODA = b"/tpsit_coda"


class MqAttr(ctypes.Structure):                       # struct mq_attr della libreria C
    _fields_ = [("mq_flags", ctypes.c_long), ("mq_maxmsg", ctypes.c_long),
                ("mq_msgsize", ctypes.c_long), ("mq_curmsgs", ctypes.c_long),
                ("riservato", ctypes.c_long * 4)]


librt = ctypes.CDLL(ctypes.util.find_library("rt"), use_errno=True)
librt.mq_open.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_uint, ctypes.POINTER(MqAttr)]
librt.mq_send.argtypes = [ctypes.c_int, ctypes.c_char_p, ctypes.c_size_t, ctypes.c_uint]
librt.mq_getattr.argtypes = [ctypes.c_int, ctypes.POINTER(MqAttr)]


def controlla(risultato, funzione):
    if risultato == -1:
        sys.exit(f"{funzione}: {os.strerror(ctypes.get_errno())}")
    return risultato


attr = MqAttr(mq_maxmsg=10, mq_msgsize=256)
coda = controlla(librt.mq_open(NOME_CODA, os.O_CREAT | os.O_WRONLY, 0o644, ctypes.byref(attr)),
                 "mq_open")

argomenti = sys.argv[1:] or ["1", "lavare i piatti", "5", "studiare per la verifica",
                             "1", "riordinare la camera", "9", "IL GATTO HA FAME",
                             "5", "fare gli esercizi"]
if len(argomenti) % 2:
    sys.exit(f"Uso: {sys.argv[0]} [priorità testo]...")

for priorita, testo in zip(argomenti[0::2], argomenti[1::2]):
    messaggio = testo.encode() + b"\0"                # con il terminatore, come la versione C
    controlla(librt.mq_send(coda, messaggio, len(messaggio), int(priorita)), "mq_send")
    print(f'Inviato con priorità {priorita}: "{testo}"')

stato = MqAttr()
librt.mq_getattr(coda, ctypes.byref(stato))
print(f"Messaggi in attesa nella coda {NOME_CODA.decode()}: {stato.mq_curmsgs} su {stato.mq_maxmsg}")
librt.mq_close(coda)                                  # la coda e i messaggi restano
