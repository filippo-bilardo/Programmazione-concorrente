# Modulo 6 – Sincronizzazione dei processi tramite segnali

*I segnali Linux: gestori, azioni predefinite, `SIGCHLD`, `kill()`, `alarm()` e `pause()`, per sincronizzare i processi tra loro.*

---

## Capitoli

1. [Sincronizzazione dei processi tramite Segnali Linux](01-Sincronizzazione_processi_tramite_Segnali.md)

## Slide

- [01-6-SegnaliUnix.pdf](<Slide3-Sincronizzazione dei processi tramite Segnali/01-6-SegnaliUnix.pdf>)
- [02-sys-04-signals.pdf](<Slide3-Sincronizzazione dei processi tramite Segnali/02-sys-04-signals.pdf>)

## Esempi

Ogni esempio in C ha, quando esiste, la versione Python con lo stesso nome preceduto da `py`.

| Esempio in C | Versione Python |
| --- | --- |
| [`sig01-no_handler.c`](esempi/sig01-no_handler.c) | [`pysig01-no_handler.py`](esempi/pysig01-no_handler.py) |
| [`sig02-handler.c`](esempi/sig02-handler.c) | – |
| [`sig02b.c`](esempi/sig02b.c) | – |
| [`sig03-SIG_DFL.c`](esempi/sig03-SIG_DFL.c) | [`pysig03-SIG_DFL.py`](esempi/pysig03-SIG_DFL.py) |
| [`sig04-SIG_IGN.b.c`](esempi/sig04-SIG_IGN.b.c) | – |
| [`sig04-SIG_IGN.c`](esempi/sig04-SIG_IGN.c) | [`pysig04-SIG_IGN.py`](esempi/pysig04-SIG_IGN.py) |
| [`sig05-single_handler.c`](esempi/sig05-single_handler.c) | [`pysig05-single_handler.py`](esempi/pysig05-single_handler.py) |
| [`sig06-SIGCHLD.b.c`](esempi/sig06-SIGCHLD.b.c) | – |
| [`sig06-SIGCHLD.c`](esempi/sig06-SIGCHLD.c) | [`pysig06-SIGCHLD.py`](esempi/pysig06-SIGCHLD.py) |
| [`sig07-SIGCHLD.b.c`](esempi/sig07-SIGCHLD.b.c) | – |
| [`sig07-SIGCHLD.c`](esempi/sig07-SIGCHLD.c) | [`pysig07-SIGCHLD.py`](esempi/pysig07-SIGCHLD.py) |
| [`sig08-exec.c`](esempi/sig08-exec.c) | [`pysig08-exec.py`](esempi/pysig08-exec.py) |
| [`sig08-fork.c`](esempi/sig08-fork.c) | [`pysig08-fork.py`](esempi/pysig08-fork.py) |
| [`sig09-exec.c`](esempi/sig09-exec.c) | – |
| [`sig10-exec.c`](esempi/sig10-exec.c) | – |
| [`sig10-kill.c`](esempi/sig10-kill.c) | [`pysig10-kill.py`](esempi/pysig10-kill.py) |
| [`sig11-kill.c`](esempi/sig11-kill.c) | [`pysig11-kill.py`](esempi/pysig11-kill.py) |
| [`sig11-sleep.c`](esempi/sig11-sleep.c) | [`pysig11-sleep.py`](esempi/pysig11-sleep.py) |
| [`sig12-alarm.c`](esempi/sig12-alarm.c) | [`pysig12-alarm.py`](esempi/pysig12-alarm.py) |
| [`sig13-pause.c`](esempi/sig13-pause.c) | [`pysig13-pause.py`](esempi/pysig13-pause.py) |
| [`sig14-sleep.c`](esempi/sig14-sleep.c) | [`pysig14-sleep.py`](esempi/pysig14-sleep.py) |
| – | [`pysig02a-handler.py`](esempi/pysig02a-handler.py) |
| – | [`pysig02b-handler.py`](esempi/pysig02b-handler.py) |
| – | [`pysig02c.py`](esempi/pysig02c.py) |

Altri file: [sig10_kill - IMG_20170403_101557.jpg](<esempi/sig10_kill - IMG_20170403_101557.jpg>)

Per compilare ed eseguire un esempio in C:

```bash
cd esempi
gcc -Wall -o sig01-no_handler sig01-no_handler.c
./sig01-no_handler
```

## Esercizi

- [Esercizi sui Segnali Unix/Linux](esercizi/01-Esercizi-Segnali.md)

---

[⬅ Modulo 5 – Le system call exec](../B.04-le_system_call_exec/README.md) · [Indice del corso](../README.md) · [Modulo 7 – La comunicazione tra processi ➡](../B.06-la_comunicazione_tra_processi/README.md)
