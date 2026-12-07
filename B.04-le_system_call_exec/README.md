# Modulo 5 – Le system call exec

*La famiglia `exec()`: come un processo sostituisce il proprio programma con un altro, da solo o insieme a `fork()`.*

---

## Capitoli

1. [`exec()`, sostituzione dell’immagine di processo](<01-exec(),_sostituzione_dell’immagine_di_processo.md>)

## Esempi

Ogni esempio in C ha, quando esiste, la versione Python con lo stesso nome preceduto da `py`.

| Esempio in C | Versione Python |
| --- | --- |
| [`exec01_execl.c`](esempi/exec01_execl.c) | [`pyexec01_execl.py`](esempi/pyexec01_execl.py) |
| [`exec02_nomagicnumber.c`](esempi/exec02_nomagicnumber.c) | [`pyexec02_nomagicnumber.py`](esempi/pyexec02_nomagicnumber.py) |
| [`exec03_exec_fork.c`](esempi/exec03_exec_fork.c) | [`pyexec03_exec_fork.py`](esempi/pyexec03_exec_fork.py) |
| [`exec04_exec_fork_fail.c`](esempi/exec04_exec_fork_fail.c) | [`pyexec04_exec_fork_fail.py`](esempi/pyexec04_exec_fork_fail.py) |
| [`exec05_exec_fork_error.c`](esempi/exec05_exec_fork_error.c) | [`pyexec05_exec_fork_error.py`](esempi/pyexec05_exec_fork_error.py) |
| [`exec06_execve.c`](esempi/exec06_execve.c) | [`pyexec06_execve.py`](esempi/pyexec06_execve.py) |
| [`exec07_stringhe_exev.c`](esempi/exec07_stringhe_exev.c) | [`pyexec07_stringhe_exev.py`](esempi/pyexec07_stringhe_exev.py) |
| [`exec08_scanf.c`](esempi/exec08_scanf.c) | [`pyexec08_scanf.py`](esempi/pyexec08_scanf.py) |
| [`exec09_scanf.b.c`](esempi/exec09_scanf.b.c) | – |
| [`exec09_scanf.c`](esempi/exec09_scanf.c) | [`pyexec09_scanf.py`](esempi/pyexec09_scanf.py) |
| [`exec09_step1.c`](esempi/exec09_step1.c) | [`pyexec09_step1.py`](esempi/pyexec09_step1.py) |
| [`exec09_step2.c`](esempi/exec09_step2.c) | [`pyexec09_step2.py`](esempi/pyexec09_step2.py) |
| [`exec09_step2b.c`](esempi/exec09_step2b.c) | – |
| [`exec09_step3.c`](esempi/exec09_step3.c) | [`pyexec09_step3.py`](esempi/pyexec09_step3.py) |
| [`exec_execv_scanf.c`](esempi/exec_execv_scanf.c) | – |

Per compilare ed eseguire un esempio in C:

```bash
cd esempi
gcc -Wall -o exec01_execl exec01_execl.c
./exec01_execl
```

---

[⬅ Modulo 4 – Le system call exit e wait](../B.03-le_system_call_exit_e_wait/README.md) · [Indice del corso](../README.md) · [Modulo 6 – Sincronizzazione dei processi tramite segnali ➡](../B.05-sincronizzazione_dei_processi_tramite_segnali/README.md)
