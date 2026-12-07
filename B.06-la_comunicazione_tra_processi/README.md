# Modulo 7 – La comunicazione tra processi

*Guida al modulo: come si scambiano dati processi che, a differenza dei thread, non condividono la memoria. Pipe, FIFO, memoria condivisa, semafori, code di messaggi e socket locali nei sistemi Linux, con esempi in C e in Python, best practice, esercizi, domande di verifica e un progetto finale.*

Nei moduli precedenti abbiamo creato processi con `fork()`, fatto eseguire loro altri programmi con `exec()`, atteso la loro fine con `wait()` e li abbiamo sincronizzati con i **segnali**. Ma un segnale trasporta solo un numero, non dati. Dopo `fork()` padre e figlio hanno ciascuno la **propria copia** della memoria: se il figlio modifica una variabile, il padre non vede la modifica.

Per scambiarsi dati i processi devono chiedere aiuto al **sistema operativo**, che mette a disposizione i meccanismi di **IPC** (*Inter-Process Communication*):

| Meccanismo | Idea | Tra quali processi |
| --- | --- | --- |
| **Pipe** | Un “tubo” a senso unico gestito dal kernel: un processo scrive, l’altro legge | Parenti (padre e figli) |
| **FIFO** (*named pipe*) | Una pipe con un nome nel file system | Qualsiasi processo sulla stessa macchina |
| **Memoria condivisa** | Una zona di memoria visibile a più processi: la comunicazione più veloce, ma va sincronizzata | Qualsiasi |
| **Semafori** | Contatori del kernel per la mutua esclusione e la sincronizzazione tra processi | Qualsiasi |
| **Code di messaggi** | Il kernel conserva messaggi interi, con una priorità, finché qualcuno non li riceve | Qualsiasi |
| **Socket locali** (`AF_UNIX`) | Canale bidirezionale tra client e server, con la stessa interfaccia dei socket di rete | Qualsiasi (stessa macchina) |

---

## Obiettivi del modulo

Al termine del modulo saprai:

- spiegare perché i processi hanno bisogno del sistema operativo per comunicare e confrontare i meccanismi di IPC;
- usare i **file descriptor** e capire che cosa eredita un figlio dopo `fork()` e che cosa resta dopo `exec()`;
- far comunicare padre e figli con le **pipe**, chiudendo correttamente le estremità inutilizzate, e ridirigere input e output con `dup2()` (come fa la shell con `|`);
- far comunicare processi indipendenti con le **FIFO**, anche secondo lo schema client-server;
- condividere memoria tra processi con `shm_open()` e `mmap()` e proteggerla con i **semafori POSIX**;
- scambiare messaggi con le **code di messaggi POSIX** e con i **socket di dominio UNIX**;
- scegliere il meccanismo adatto a un problema e gestire gli errori delle system call.

**Prerequisiti**: [processo e thread](../B.01-dal_programma_al_processo/06-differenze_tra_processo_e_thread.md) e [system call](../B.01-dal_programma_al_processo/04-panoramica_sulle_system_call.md) (modulo 2); `fork()`, `exit()`, `wait()` ed `exec()` ([moduli 3](../B.02-system_call_per_la_gestione_dei_processi/)–[5](../B.04-le_system_call_exec/)); i segnali ([modulo 6](../B.05-sincronizzazione_dei_processi_tramite_segnali/)); programmazione in C (puntatori, stringhe, `struct`).

---

## Struttura della cartella

```
B.06-la_comunicazione_tra_processi/
├── README.md        ← sei qui: indice del modulo
├── 01-…md … 05-…md  ← GUIDA in 5 capitoli
├── esempi/          ← 26 programmi commentati, ognuno in C (01-…c) e in Python (01-…py)
└── esercizi/        ← 13 esercizi in tre file (base, intermedio, avanzato) e progetto di fine modulo
    └── soluzioni/   ← soluzioni per il docente: escluse dal repository con .gitignore
```

---

## 📘 Guida

| # | Capitolo | Argomenti principali | Esempi | Esercizi |
| --- | --- | --- | --- | --- |
| 1 | [Introduzione alla comunicazione tra processi](01-introduzione_ipc.md) | Perché i processi non condividono la memoria; panoramica dei meccanismi IPC; file descriptor e tabella dei file aperti; che cosa si eredita dopo `fork()` e `exec()`; comunicare tramite un file e i suoi limiti; criteri di scelta | 01–02 | 01 |
| 2 | [Le pipe](02-pipe.md) | `pipe()`, `read()` e `write()`; comunicazione padre-figlio; chiudere le estremità inutilizzate; EOF e `SIGPIPE`; capacità della pipe e scritture atomiche; due pipe per i due sensi; `dup2()` e ridirezione; `ls \| wc -l` con `fork()` + `exec()`; `popen()` e `subprocess` | 03–10 | 02–06 |
| 3 | [Le FIFO (named pipe)](03-fifo.md) | `mkfifo` da terminale e da programma; apertura bloccante; permessi; più scrittori e `PIPE_BUF`; schema client-server con FIFO pubblica e FIFO private; `unlink()` | 11–14 | 07–08 |
| 4 | [Memoria condivisa e semafori](04-memoria_condivisa_e_semafori.md) | `mmap()` anonima tra padre e figlio; memoria condivisa POSIX (`shm_open`, `ftruncate`, `mmap`, `shm_unlink`); race condition tra processi; semafori POSIX con nome e senza nome; produttore-consumatore con buffer circolare; cenni a System V; `/dev/shm`, `ipcs` | 15–20 | 09–10 |
| 5 | [Code di messaggi e socket locali](05-code_di_messaggi_e_socket.md) | Code di messaggi POSIX e priorità; `socketpair()`; socket di dominio UNIX (`socket`, `bind`, `listen`, `accept`, `connect`) con un figlio per client; confronto dei meccanismi e misura delle prestazioni | 21–26 | 11–13 |

**Struttura di ogni capitolo**: obiettivi, teoria con esempi di codice commentati, best practice, errori frequenti, elenco degli esercizi del capitolo e domande di verifica con le risposte. Il testo completo degli esercizi è nella cartella `esercizi/`, diviso per livello (★ base, ★★ intermedio, ★★★ avanzato).

📂 **[Esempi](esempi/README.md)** (in C e in Python) · 🛠 **[Esercizi](esercizi/README.md)**: [★ base](esercizi/01-base.md) · [★★ intermedio](esercizi/02-intermedio.md) · [★★★ avanzato](esercizi/03-avanzato.md) · 🐚 **[Progetto di fine modulo: la mini shell](esercizi/03-avanzato.md#progetto-di-fine-modulo-la-mini-shell)**

---

## Percorso consigliato

1. Con il capitolo 1 esegui l’esempio 01 e osserva i file descriptor di un processo con `ls -l /proc/<PID>/fd`. Risolvi l’esercizio 01.
2. Con il capitolo 2 parti dalla pipe più semplice (esempio 03), poi prova l’esempio 05: dimenticare una `close()` fa restare il lettore in attesa per sempre. Ricostruisci `ls | wc -l` con l’esempio 08 e risolvi gli esercizi 02, 03 e 06.
3. Con il capitolo 3 apri **due terminali**: in uno esegui il lettore della FIFO, nell’altro lo scrittore. Poi prova server e client (esempi 13 e 14) e risolvi l’esercizio 07.
4. Con il capitolo 4 esegui l’esempio 18 (contatore condiviso che perde incrementi, come i thread del modulo 9) e poi la versione corretta con un semaforo (esempio 19). Risolvi l’esercizio 09.
5. Con il capitolo 5 confronta le code di messaggi con le pipe, prova il server a socket con più client e misura le prestazioni dei meccanismi (esempio 26). Risolvi gli esercizi 11 e 12.
6. Concludi con il progetto della mini shell e prosegui con il [modulo 8](../C.01-i_thread_java/README.md), dove i **thread** condividono la memoria senza bisogno di IPC.

---

## Quale meccanismo scelgo?

| Esigenza | Meccanismo | Capitolo |
| --- | --- | --- |
| Passare l’output di un comando a un altro, tra padre e figli | Pipe | 2 |
| Un flusso di dati tra due programmi indipendenti | FIFO | 3 |
| Tanti dati condivisi, letti e scritti spesso | Memoria condivisa + semafori | 4 |
| Mutua esclusione o conteggio di risorse tra processi | Semafori POSIX | 4 |
| Messaggi separati con urgenze diverse | Coda di messaggi | 5 |
| Client e server che dialogano nei due sensi | Socket UNIX | 5 |
| Solo avvisare un processo che è successo qualcosa | Segnali | Modulo 6 |

---

## Come compilare ed eseguire gli esempi

Gli esempi usano le system call di Linux (POSIX): servono Linux oppure WSL su Windows. Su macOS funzionano pipe, FIFO, memoria condivisa e socket, ma non le code di messaggi POSIX e i semafori senza nome. Ogni esempio esiste in C e in Python con lo stesso nome:

```bash
cd esempi
gcc -Wall -Wextra -o 03-pipe_base 03-pipe_base.c
./03-pipe_base
python3 03-pipe_base.py

# memoria condivisa, semafori e code di messaggi
gcc -Wall -Wextra -pthread -o 19-semaforo_con_nome 19-semaforo_con_nome.c -lrt
```

Con le versioni recenti della libreria C (glibc 2.34 e successive) `-lrt` non è più necessario, ma non dà fastidio.

Strumenti utili per osservare l’IPC:

| Comando | Che cosa mostra |
| --- | --- |
| `ls -l /proc/<PID>/fd` | I file descriptor aperti da un processo (pipe, FIFO, socket) |
| `lsof -p <PID>` | Tutti i file aperti da un processo |
| `ls -l /dev/shm`, `ls -l /dev/mqueue` | Memorie condivise, semafori con nome e code di messaggi POSIX |
| `ipcs`, `ipcrm` | Oggetti IPC di System V |
| `strace -f ./programma` | Le system call eseguite, anche dai processi figli |
| `mkfifo nome`, `cat`, `echo` | Provare una FIFO direttamente dal terminale |

---

## Da C a Python e ai thread

Gli stessi meccanismi si usano da Python con i moduli `os`, `socket`, `mmap` e `multiprocessing`: le versioni `.py` degli esempi li mostrano tutti. Nei moduli successivi ritornano anche tra i thread Java, dove la memoria è già condivisa:

| C (questo modulo) | Python | Thread Java (moduli 8–11) |
| --- | --- | --- |
| `pipe()`, `read()`, `write()` | `os.pipe()`, `multiprocessing.Pipe()` | Un oggetto condiviso con `wait()`/`notify()` |
| `mkfifo()` | `os.mkfifo()` | – |
| `shm_open()` + `mmap()` | `multiprocessing.shared_memory`, `Value`, `Array` | Memoria condivisa per natura (heap) |
| `sem_open()`, `sem_wait()`, `sem_post()` | `multiprocessing.Semaphore`, `Lock` (con nome: `ctypes` o `posix_ipc`) | `synchronized`, `Semaphore` |
| `mq_send()`, `mq_receive()` | `multiprocessing.Queue` (code POSIX: `ctypes` o `posix_ipc`) | `BlockingQueue` |
| Socket `AF_UNIX` | `socket.socket(socket.AF_UNIX)` | Socket di rete (`java.net`) |

Anche il modulo 1 aveva gli stessi strumenti in versione embedded: le **code** di FreeRTOS corrispondono alle code di messaggi e alle pipe, i **semafori** e i **mutex** ai semafori POSIX, le variabili globali condivise tra task alla memoria condivisa ([comunicazione e sincronizzazione tra task](../A.01-introduzione_alla_programmazione_concorrente/08-comunicazione-sincronizzazione.md)).

---

## Per approfondire

- Pagine di manuale: `man 7 pipe`, `man 7 fifo`, `man 7 shm_overview`, `man 7 sem_overview`, `man 7 mq_overview`, `man 7 unix`, `man 2 dup2`.
- Michael Kerrisk, *The Linux Programming Interface*, capitoli 43–57 (IPC).
- W. Richard Stevens, Stephen Rago, *Advanced Programming in the UNIX Environment*, capitoli 15 e 17.
- Documentazione Python: [`os`](https://docs.python.org/3/library/os.html), [`multiprocessing`](https://docs.python.org/3/library/multiprocessing.html), [`multiprocessing.shared_memory`](https://docs.python.org/3/library/multiprocessing.shared_memory.html).

---

[⬅ Modulo 6 – Sincronizzazione dei processi tramite segnali](../B.05-sincronizzazione_dei_processi_tramite_segnali/) · [Indice del corso](../README.md) · [Modulo 8 – I thread in Java: le basi ➡](../C.01-i_thread_java/README.md)
