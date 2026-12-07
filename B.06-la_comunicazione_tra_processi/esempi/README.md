# Modulo 7 – Esempi

Programmi completi e commentati, uno per concetto, numerati nell’ordine dei capitoli. Ogni esempio esiste in due versioni con lo **stesso nome**: in **C** (`.c`) e in **Python** (`.py`). Il commento iniziale spiega che cosa osservare e come eseguire il programma.

Le due versioni usano le stesse system call: in Python si trovano nel modulo `os` con quasi lo stesso nome (`os.fork`, `os.pipe`, `os.dup2`, `os.mkfifo`…). Python non ha nella libreria standard i semafori con nome e le code di messaggi POSIX: gli esempi 19, 21 e 22 chiamano le funzioni della libreria C con il modulo `ctypes`. Così non serve installare niente.

## Come eseguire un esempio

Servono Linux oppure WSL su Windows, `gcc` e Python 3.8 o successivo.

```bash
cd esempi

# C
gcc -Wall -Wextra -o 03-pipe_base 03-pipe_base.c
./03-pipe_base

# C con memoria condivisa, semafori o code di messaggi
gcc -Wall -Wextra -pthread -o 19-semaforo_con_nome 19-semaforo_con_nome.c -lrt

# Python
python3 03-pipe_base.py
```

Per compilare tutti gli esempi C in una volta:

```bash
for f in *.c; do gcc -Wall -Wextra -O2 -pthread -o "${f%.c}" "$f" -lrt; done
```

Gli eseguibili e i file creati dagli esempi (`01-diario.txt`, `07-uscita.txt`) sono esclusi da git con il file `.gitignore` di questa cartella.

**C e Python insieme.** Le FIFO, la memoria condivisa, le code di messaggi e i socket hanno un nome visibile a tutti i processi. Per questo le due versioni si possono mescolare: per esempio il server FIFO in C (`./13-fifo_server`) con il client in Python (`python3 14-fifo_client.py 17`). Gli esempi Python descrivono le `struct` del C con il modulo `struct` nel formato nativo (`"@"`), che aggiunge gli stessi byte di allineamento del compilatore.

## Capitolo 1 – Introduzione alla comunicazione tra processi

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 01 | [`01-file_descriptor_ereditati.c`](01-file_descriptor_ereditati.c) · [`.py`](01-file_descriptor_ereditati.py) | Dopo `fork()` padre e figlio condividono il file aperto e l’offset; i descriptor in `/proc/self/fd` |
| 02 | [`02-comunicazione_tramite_file.c`](02-comunicazione_tramite_file.c) · [`.py`](02-comunicazione_tramite_file.py) | Passare un risultato con un file: bisogna sapere quando è pronto |

## Capitolo 2 – Le pipe

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 03 | [`03-pipe_base.c`](03-pipe_base.c) · [`.py`](03-pipe_base.py) | `pipe()`, `write()`, `read()`: un flusso di byte senza confini tra i messaggi |
| 04 | [`04-pipe_padre_figlio.c`](04-pipe_padre_figlio.c) · [`.py`](04-pipe_padre_figlio.py) | Lo schema classico padre scrittore, figlio lettore, fino all’EOF |
| 05 | [`05-pipe_eof_e_chiusura.c`](05-pipe_eof_e_chiusura.c) · [`.py`](05-pipe_eof_e_chiusura.py) | Senza chiudere l’estremità di scrittura il lettore resta bloccato per sempre |
| 06 | [`06-pipe_bidirezionale.c`](06-pipe_bidirezionale.c) · [`.py`](06-pipe_bidirezionale.py) | Richieste e risposte con due pipe; numeri in binario |
| 07 | [`07-dup2_ridirezione.c`](07-dup2_ridirezione.c) · [`.py`](07-dup2_ridirezione.py) | `dup2()`: lo standard output finisce in un file, poi si ripristina |
| 08 | [`08-ls_wc.c`](08-ls_wc.c) · [`.py`](08-ls_wc.py) | `ls -1 /usr/bin \| wc -l` costruito con `pipe`, `fork`, `dup2`, `exec` |
| 09 | [`09-popen.c`](09-popen.c) · [`.py`](09-popen.py) | `popen()` in lettura e in scrittura; in Python anche `subprocess` |
| 10 | [`10-capacita_pipe.c`](10-capacita_pipe.c) · [`.py`](10-capacita_pipe.py) | Capacità della pipe (64 KiB), scrittura non bloccante, `SIGPIPE` ed `EPIPE` |

## Capitolo 3 – Le FIFO

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 11 | [`11-fifo_scrittore.c`](11-fifo_scrittore.c) · [`.py`](11-fifo_scrittore.py) | `mkfifo()`, apertura bloccante in scrittura, righe da tastiera |
| 12 | [`12-fifo_lettore.c`](12-fifo_lettore.c) · [`.py`](12-fifo_lettore.py) | Lettura fino all’EOF e rimozione con `unlink()` |
| 13 | [`13-fifo_server.c`](13-fifo_server.c) · [`.py`](13-fifo_server.py) | Server con una FIFO pubblica di richiesta; scritture atomiche entro `PIPE_BUF` |
| 14 | [`14-fifo_client.c`](14-fifo_client.c) · [`.py`](14-fifo_client.py) | Client con una FIFO privata di risposta per ogni processo |

## Capitolo 4 – Memoria condivisa e semafori

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 15 | [`15-mmap_anonima.c`](15-mmap_anonima.c) · [`.py`](15-mmap_anonima.py) | Variabile normale (copiata) e variabile in memoria condivisa dopo `fork()` |
| 16 | [`16-shm_scrittore.c`](16-shm_scrittore.c) · [`.py`](16-shm_scrittore.py) | `shm_open`, `ftruncate`, `mmap`: una “bacheca” che resta in `/dev/shm` |
| 17 | [`17-shm_lettore.c`](17-shm_lettore.c) · [`.py`](17-shm_lettore.py) | Lettura in sola lettura e `shm_unlink()` |
| 18 | [`18-race_tra_processi.c`](18-race_tra_processi.c) · [`.py`](18-race_tra_processi.py) | Più processi incrementano un contatore condiviso e perdono incrementi |
| 19 | [`19-semaforo_con_nome.c`](19-semaforo_con_nome.c) · [`.py`](19-semaforo_con_nome.py) | Lo stesso contatore protetto da un semaforo con nome usato come mutex |
| 20 | [`20-produttore_consumatore_shm.c`](20-produttore_consumatore_shm.c) · [`.py`](20-produttore_consumatore_shm.py) | Buffer circolare condiviso con i semafori `vuoti`, `pieni`, `mutex` |

## Capitolo 5 – Code di messaggi e socket locali

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 21 | [`21-mq_invia.c`](21-mq_invia.c) · [`.py`](21-mq_invia.py) | `mq_open`, `mq_send` con priorità; i messaggi aspettano nella coda |
| 22 | [`22-mq_ricevi.c`](22-mq_ricevi.c) · [`.py`](22-mq_ricevi.py) | `mq_timedreceive`: i messaggi escono in ordine di priorità |
| 23 | [`23-socketpair.c`](23-socketpair.c) · [`.py`](23-socketpair.py) | Un solo canale per dialogare nei due sensi |
| 24 | [`24-unix_socket_server.c`](24-unix_socket_server.c) · [`.py`](24-unix_socket_server.py) | `socket`, `bind`, `listen`, `accept` e un figlio per ogni client |
| 25 | [`25-unix_socket_client.c`](25-unix_socket_client.c) · [`.py`](25-unix_socket_client.py) | `connect` e dialogo con il server |
| 26 | [`26-confronto_prestazioni.c`](26-confronto_prestazioni.c) · [`.py`](26-confronto_prestazioni.py) | Velocità di pipe, FIFO, socket, code di messaggi e memoria condivisa |

## Pulizia

FIFO, memorie condivise, semafori con nome, code di messaggi e socket hanno un nome nel sistema. Se un esempio viene interrotto con Ctrl+C prima della fine, il nome può restare. Per vederli e cancellarli:

```bash
ls -l /tmp/tpsit_* /dev/shm /dev/mqueue
rm -f /tmp/tpsit_* /dev/shm/tpsit_* /dev/shm/sem.tpsit_* /dev/mqueue/tpsit_*
```

---

[← Indice del modulo](../README.md)
