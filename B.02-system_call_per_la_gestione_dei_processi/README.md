# Modulo 3 – System call per la gestione dei processi

*La creazione dei processi con `fork()`: come si distinguono padre e figlio e che cosa ciascuno eredita, con esempi in C e in Python.*

---

## Capitoli

1. [La system call `fork()`](<01-La_system_call_fork().md>)
2. [Differenziare tra processo padre e figlio](02-Differenziare_tra_processo_padre_e_figlio.md)

## Slide

- [_sot1516-ProcessiUnix.pdf](<Slide2-Creazione e Gestione dei Processi/_sot1516-ProcessiUnix.pdf>)

## Esempi

Ogni esempio in C ha, quando esiste, la versione Python con lo stesso nome preceduto da `py`.

| Esempio in C | Versione Python |
| --- | --- |
| [`fork01.c`](esempi/fork01.c) | [`pyfork01.py`](esempi/pyfork01.py) |
| [`fork02.c`](esempi/fork02.c) | [`pyfork02.py`](esempi/pyfork02.py) |
| [`fork03.c`](esempi/fork03.c) | [`pyfork03.py`](esempi/pyfork03.py) |
| [`fork03b.c`](esempi/fork03b.c) | [`pyfork03b.py`](esempi/pyfork03b.py) |
| [`fork04.c`](esempi/fork04.c) | [`pyfork04.py`](esempi/pyfork04.py) |
| [`fork05.c`](esempi/fork05.c) | [`pyfork05.py`](esempi/pyfork05.py) |
| [`fork06.c`](esempi/fork06.c) | [`pyfork06.py`](esempi/pyfork06.py) |
| [`mappa_memoria.c`](esempi/mappa_memoria.c) | – |
| – | [`pyfork01b.py`](esempi/pyfork01b.py) |
| – | [`pyfork02b.py`](esempi/pyfork02b.py) |
| – | [`pyfork03a.py`](esempi/pyfork03a.py) |
| – | [`pyfork03ab.py`](esempi/pyfork03ab.py) |
| – | [`pyfork03abc.py`](esempi/pyfork03abc.py) |

Per compilare ed eseguire un esempio in C:

```bash
cd esempi
gcc -Wall -o fork01 fork01.c
./fork01
```

## Esercizi

- [`lampeggio_led.c`](esercizi/lampeggio_led.c)
- [`lampeggio_led.py`](esercizi/lampeggio_led.py)
- [`lampeggio_led2.c`](esercizi/lampeggio_led2.c)
- [`lampeggio_led2.py`](esercizi/lampeggio_led2.py)

---

[⬅ Modulo 2 – Dal programma al processo](../B.01-dal_programma_al_processo/README.md) · [Indice del corso](../README.md) · [Modulo 4 – Le system call exit e wait ➡](../B.03-le_system_call_exit_e_wait/README.md)
