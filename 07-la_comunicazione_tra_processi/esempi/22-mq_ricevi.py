"""
Esempio 22 – Ricevere da una coda di messaggi POSIX (capitolo 5) – versione Python

Riceve i messaggi dalla coda "/tpsit_coda" in ordine di PRIORITÀ e smette
dopo 3 secondi senza messaggi (mq_timedreceive). Con -r rimuove la coda.
Le funzioni della libreria C sono chiamate con ctypes, come nell'esempio 21.

Esecuzione:  python3 22-mq_ricevi.py [-r]
"""
import ctypes
import ctypes.util
import errno
import os
import sys
import time

NOME_CODA = b"/tpsit_coda"
ATTESA_S = 3


class MqAttr(ctypes.Structure):
    _fields_ = [("mq_flags", ctypes.c_long), ("mq_maxmsg", ctypes.c_long),
                ("mq_msgsize", ctypes.c_long), ("mq_curmsgs", ctypes.c_long),
                ("riservato", ctypes.c_long * 4)]


class Timespec(ctypes.Structure):
    _fields_ = [("tv_sec", ctypes.c_long), ("tv_nsec", ctypes.c_long)]


librt = ctypes.CDLL(ctypes.util.find_library("rt"), use_errno=True)
librt.mq_open.argtypes = [ctypes.c_char_p, ctypes.c_int, ctypes.c_uint, ctypes.POINTER(MqAttr)]
librt.mq_getattr.argtypes = [ctypes.c_int, ctypes.POINTER(MqAttr)]
librt.mq_timedreceive.restype = ctypes.c_ssize_t
librt.mq_timedreceive.argtypes = [ctypes.c_int, ctypes.c_char_p, ctypes.c_size_t,
                                  ctypes.POINTER(ctypes.c_uint), ctypes.POINTER(Timespec)]
librt.mq_unlink.argtypes = [ctypes.c_char_p]

attr = MqAttr(mq_maxmsg=10, mq_msgsize=256)
coda = librt.mq_open(NOME_CODA, os.O_CREAT | os.O_RDONLY, 0o644, ctypes.byref(attr))
if coda == -1:
    sys.exit(f"mq_open: {os.strerror(ctypes.get_errno())}")

librt.mq_getattr(coda, ctypes.byref(attr))            # gli attributi veri della coda
print(f"Coda {NOME_CODA.decode()}: al massimo {attr.mq_maxmsg} messaggi da "
      f"{attr.mq_msgsize} byte, ora ne contiene {attr.mq_curmsgs}")
buffer = ctypes.create_string_buffer(attr.mq_msgsize) # almeno mq_msgsize byte

ricevuti = 0
while True:
    scadenza = Timespec(int(time.time()) + ATTESA_S, 0)   # istante assoluto (CLOCK_REALTIME)
    priorita = ctypes.c_uint()
    n = librt.mq_timedreceive(coda, buffer, attr.mq_msgsize, ctypes.byref(priorita),
                              ctypes.byref(scadenza))
    if n == -1:
        if ctypes.get_errno() == errno.ETIMEDOUT:
            break
        sys.exit(f"mq_timedreceive: {os.strerror(ctypes.get_errno())}")
    testo = buffer.raw[:n].rstrip(b"\0").decode()
    print(f'Ricevuto (priorità {priorita.value}, {n} byte): "{testo}"')
    ricevuti += 1

print(f"Nessun messaggio da {ATTESA_S} secondi: ricevuti {ricevuti} messaggi")
librt.mq_close(coda)
if len(sys.argv) > 1 and sys.argv[1] == "-r":
    librt.mq_unlink(NOME_CODA)
    print(f"Coda {NOME_CODA.decode()} rimossa")
