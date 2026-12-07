# Modulo 4 – Le system call exit e wait

*La terminazione dei processi con `exit()`, l’attesa dei figli con `wait()` e `waitpid()`, il codice di uscita e la gestione degli errori nelle system call.*

---

## Capitoli

1. [Terminazione dei processi](01-Terminazione_dei_processi.md)
2. [La chiamata `wait()` e la sincronizzazione tra processi](<02-La_chiamata_wait()_e_la_sincronizzazione_tra_processi.md>)
3. [Gestione degli errori nelle system call](03-Gestione_degli_errori_nelle_system_call.md)

## Esempi

Ogni esempio in C ha, quando esiste, la versione Python con lo stesso nome preceduto da `py`.

| Esempio in C | Versione Python |
| --- | --- |
| [`forkexit01.c`](esempi/forkexit01.c) | [`pyforkexit01.py`](esempi/pyforkexit01.py) |
| [`forkexit02.c`](esempi/forkexit02.c) | [`pyforkexit02.py`](esempi/pyforkexit02.py) |
| [`forkwait01.c`](esempi/forkwait01.c) | [`pyforkwait01.py`](esempi/pyforkwait01.py) |
| [`forkwait02.c`](esempi/forkwait02.c) | [`pyforkwait02.py`](esempi/pyforkwait02.py) |
| [`forkwait03.c`](esempi/forkwait03.c) | [`pyforkwait03.py`](esempi/pyforkwait03.py) |
| [`forkwait04.c`](esempi/forkwait04.c) | [`pyforkwait04.py`](esempi/pyforkwait04.py) |
| [`forkwait05.c`](esempi/forkwait05.c) | [`pyforkwait05.py`](esempi/pyforkwait05.py) |
| [`perror01.c`](esempi/perror01.c) | – |
| [`perror01b.c`](esempi/perror01b.c) | – |

Per compilare ed eseguire un esempio in C:

```bash
cd esempi
gcc -Wall -o forkexit01 forkexit01.c
./forkexit01
```

---

[⬅ Modulo 3 – System call per la gestione dei processi](../B.02-system_call_per_la_gestione_dei_processi/README.md) · [Indice del corso](../README.md) · [Modulo 5 – Le system call exec ➡](../B.04-le_system_call_exec/README.md)
