# Capitolo 3 – Le FIFO (named pipe)

> [← Le pipe](02-pipe.md) · [Indice](README.md) · [Memoria condivisa e semafori →](04-memoria_condivisa_e_semafori.md)

## Obiettivi

- Creare una FIFO da terminale e da programma, e capire in che cosa differisce da una pipe.
- Conoscere il comportamento dell’apertura di una FIFO (bloccante finché non c’è l’altra parte).
- Far scrivere più processi nella stessa FIFO senza mescolare i messaggi.
- Realizzare uno schema **client-server** con una FIFO pubblica e una FIFO privata per ogni client.

---

## 3.1 Una pipe con un nome

La pipe del capitolo 2 non ha nome: per usarla bisogna averla **ereditata**, quindi funziona solo tra processi parenti. Una **FIFO** (o *named pipe*) è una pipe che compare nel **file system** con un nome, come un file. Qualsiasi processo che ha i permessi può aprirla con `open()`, anche se è stato lanciato da un altro terminale o da un altro utente.

Proviamola subito dal terminale:

```bash
$ mkfifo /tmp/canale
$ ls -l /tmp/canale
prw-r--r-- 1 studente studente 0 ... /tmp/canale      ← "p" = pipe, dimensione 0
```

```bash
# terminale 1                         # terminale 2
$ cat /tmp/canale                     $ echo "ciao dal terminale 2" > /tmp/canale
ciao dal terminale 2
```

Il file ha dimensione 0 e resta 0: i dati **non vanno su disco**. Passano nel buffer del kernel esattamente come in una pipe, e il nome serve solo a trovarla. Quando non serve più si cancella con `rm` o, da programma, con `unlink()`.

Da programma la FIFO si crea con `mkfifo()`:

```c
#include <sys/stat.h>

if (mkfifo("/tmp/canale", 0666) == -1 && errno != EEXIST) {   /* se esiste già, va bene */
    perror("mkfifo");
    exit(1);
}
int fd = open("/tmp/canale", O_WRONLY);   /* poi si usa con read(), write(), close() */
```

In Python: `os.mkfifo("/tmp/canale", 0o666)`, poi `open()` come un file normale.

| | Pipe | FIFO |
| --- | --- | --- |
| Creazione | `pipe(fd)` | `mkfifo(nome, permessi)` + `open()` |
| Nome nel file system | No | Sì (tipo `p`) |
| Chi può usarla | Solo processi parenti (eredità con `fork()`) | Qualsiasi processo con i permessi |
| Dati | Buffer del kernel, flusso di byte, 64 KiB | Uguale |
| Fine vita | Quando tutti i descriptor sono chiusi | Il nome resta finché non si fa `unlink()` |

## 3.2 L’apertura bloccante

Una FIFO ha una particolarità: **`open()` si blocca** finché non c’è anche l’altra parte.

- `open(nome, O_RDONLY)` aspetta che qualcuno apra la FIFO in scrittura;
- `open(nome, O_WRONLY)` aspetta che qualcuno la apra in lettura.

È un “appuntamento” tra i due processi, ed è comodo: quando `open()` ritorna, la comunicazione è pronta. Con `O_NONBLOCK` il comportamento cambia: l’apertura in lettura ritorna subito; l’apertura in scrittura fallisce con l’errore `ENXIO` se non c’è nessun lettore. Un client lo può usare per capire che il server non è attivo.

Dopo l’apertura valgono tutte le regole delle pipe: `read()` restituisce EOF quando **tutti** gli scrittori hanno chiuso, chi scrive senza lettori riceve `SIGPIPE`.

> 💻 **Esempio 11** – [`11-fifo_scrittore.c`](esempi/11-fifo_scrittore.c) ([versione Python](esempi/11-fifo_scrittore.py)) ed **Esempio 12** – [`12-fifo_lettore.c`](esempi/12-fifo_lettore.c) ([versione Python](esempi/12-fifo_lettore.py)). Aprili in **due terminali**: il primo che parte resta bloccato in `open()` finché non parte l’altro. Lo scrittore manda le righe scritte da tastiera; il lettore le numera, riceve EOF quando lo scrittore scrive `fine` e cancella la FIFO.

Le versioni C e Python usano la stessa FIFO `/tmp/tpsit_fifo`, quindi si possono mescolare: per esempio il lettore in C con lo scrittore in Python. Prova anche a scrivere nella FIFO direttamente dal terminale con `echo ciao > /tmp/tpsit_fifo`.

## 3.3 Permessi

Il secondo argomento di `mkfifo()` sono i **permessi**, come per i file (`0666` = lettura e scrittura per tutti), ridotti dalla `umask` del processo. Decidono chi può aprire la FIFO in lettura e in scrittura. Un server che vuole ricevere richieste da tutti gli utenti ma essere l’unico a leggerle userà `0622`: lettura e scrittura per il proprietario, solo scrittura per gli altri.

## 3.4 Più scrittori: le scritture atomiche

Una FIFO può avere **più scrittori**: tanti client che mandano richieste a un unico server. I loro dati finiscono nello stesso flusso di byte. Si mescolano?

Il kernel garantisce che ogni `write()` di **al massimo `PIPE_BUF` byte** (4096 su Linux, almeno 512 per POSIX) sia **atomica**: i suoi byte finiscono nella FIFO tutti di seguito, senza byte di altri scrittori in mezzo. Quindi:

- se ogni messaggio è scritto con **una sola** `write()` di al massimo `PIPE_BUF` byte, i messaggi non si mescolano mai;
- se un messaggio è più lungo, o è scritto con più `write()` (per esempio con `fprintf` senza controllo del buffer), può essere spezzato e mescolato con quelli degli altri.

Per questo nei protocolli su FIFO si usano spesso **messaggi di lunghezza fissa** (una `struct`), letti con `read(fd, &msg, sizeof msg)`.

## 3.5 Lo schema client-server

Con una sola FIFO i dati vanno in un senso. Come fa il server a rispondere a **quel** client, se i client sono tanti? Lo schema classico usa:

- una FIFO **pubblica**, di nome noto (`/tmp/tpsit_server`), dove tutti i client scrivono le richieste;
- una FIFO **privata** per ogni client, il cui nome contiene il PID del client (`/tmp/tpsit_client_4242`), dove il server scrive le risposte.

```
   Client 4242 ──┐  richiesta {pid=4242, numero=17}
                 ├──────────────>  /tmp/tpsit_server  ──────>  ┌────────┐
   Client 4250 ──┘                 (FIFO pubblica)             │ Server │
                                                               └───┬────┘
   Client 4242 <────── /tmp/tpsit_client_4242 <── risposta ───────┤
   Client 4250 <────── /tmp/tpsit_client_4250 <── risposta ───────┘
```

La richiesta è una `struct` che contiene il PID del mittente, così il server sa in quale FIFO rispondere:

```c
struct richiesta { pid_t pid; long numero; };          /* 16 byte < PIPE_BUF: atomica */
struct risposta  { long numero; int divisori; int primo; };
```

Il ciclo del server:

```c
int fd = open(FIFO_SERVER, O_RDONLY);       /* aspetta il primo client */
int finto = open(FIFO_SERVER, O_WRONLY);    /* vedi sotto */
while (read(fd, &req, sizeof req) == sizeof req) {
    snprintf(nome, sizeof nome, "/tmp/tpsit_client_%d", req.pid);
    int fc = open(nome, O_WRONLY);
    struct risposta r = calcola(req.numero);
    write(fc, &r, sizeof r);
    close(fc);
}
```

Un dettaglio importante: quando l’ultimo client chiude la FIFO pubblica, il server riceverebbe **EOF** e uscirebbe dal ciclo, anche se un attimo dopo arriva un altro client. Il trucco è che il server apre la FIFO pubblica **anche in scrittura** (`finto`), senza usarla: c’è sempre almeno uno scrittore, quindi `read()` aspetta il prossimo client invece di restituire EOF.

> 💻 **Esempio 13** – [`13-fifo_server.c`](esempi/13-fifo_server.c) ([versione Python](esempi/13-fifo_server.py)) ed **Esempio 14** – [`14-fifo_client.c`](esempi/14-fifo_client.c) ([versione Python](esempi/14-fifo_client.py)). Il server dice quanti divisori ha un numero e se è primo. Avvia il server, poi più client insieme:
>
> ```bash
> ./13-fifo_server &
> for i in 1 2 3; do ./14-fifo_client $((i*1000+7)) & done; wait
> ```

Le versioni Python descrivono le `struct` con il modulo `struct` nel formato nativo (`"@iq"`), che aggiunge gli stessi 4 byte di allineamento del compilatore C. Per questo un client Python funziona con il server C e viceversa.

## 3.6 Rimuovere le FIFO

Il nome di una FIFO resta nel file system anche quando nessuno la usa, come un file vuoto. Se un programma termina senza cancellarla, la volta dopo `mkfifo()` fallisce con `EEXIST`. Per questo negli esempi `EEXIST` non è considerato un errore. Regole pratiche:

- chi **crea** la FIFO la **cancella** con `unlink()` alla fine: il server la propria, ogni client la propria;
- se il programma si può interrompere con Ctrl+C, gestisci `SIGINT` e cancella la FIFO prima di uscire (come fa l’esempio 13);
- per gli avanzi delle prove: `rm -f /tmp/tpsit_*`.

`unlink()` toglie solo il **nome**: i processi che hanno già aperto la FIFO continuano a usarla normalmente.

---

## Best practice

- Considera `EEXIST` di `mkfifo()` un caso normale, non un errore.
- Usa messaggi di **lunghezza fissa** e al massimo `PIPE_BUF` byte, scritti con **una sola** `write()`, quando più processi scrivono nella stessa FIFO.
- Nel server, tieni aperta la FIFO pubblica anche in scrittura per non ricevere EOF tra un client e l’altro.
- Nel client, apri la FIFO del server con `O_NONBLOCK` per accorgerti subito (`ENXIO`) se il server non è attivo.
- Cancella sempre le FIFO che hai creato, anche quando il programma viene interrotto.
- Metti le FIFO in `/tmp` o in una cartella del programma, non nella cartella di un file system condiviso in rete (le FIFO non funzionano tra macchine diverse).

## Errori frequenti

- Aprire la FIFO in lettura **e** in scrittura nello stesso processo, nell’ordine sbagliato: `open(O_RDONLY)` si blocca per sempre perché lo scrittore è il processo stesso, che non arriva mai alla seconda `open()`.
- Due processi che aprono due FIFO in ordine opposto (A apre prima `f1` poi `f2`, B prima `f2` poi `f1`): ognuno aspetta l’altro in `open()`, un deadlock.
- Credere che i dati di una FIFO restino su disco: se il lettore non c’è, lo scrittore resta bloccato in `open()` o in `write()`.
- Usare `fprintf` su una FIFO condivisa senza `fflush`: i messaggi restano nel buffer o vengono spezzati.
- Dimenticare `unlink()`: la cartella `/tmp` si riempie di FIFO abbandonate.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 07 | [Chat su FIFO](esercizi/01-base.md#esercizio-07--chat-su-fifo) | ★ base |
| 08 | [Server di log](esercizi/02-intermedio.md#esercizio-08--server-di-log) | ★★ intermedio |

Il [progetto di fine modulo, la mini shell](esercizi/03-avanzato.md#progetto-di-fine-modulo-la-mini-shell), usa gli argomenti dei capitoli 1–3.

---

## Domande di verifica

1. Qual è la differenza principale tra una pipe e una FIFO? Che cosa hanno in comune?
2. Dove vengono conservati i dati scritti in una FIFO? Perché `ls -l` mostra dimensione 0?
3. Che cosa succede se un processo apre una FIFO in sola lettura e nessuno la apre in scrittura? E con `O_NONBLOCK`?
4. Perché i messaggi di più client che scrivono nella stessa FIFO non si mescolano? A quale condizione?
5. Nello schema client-server, perché ogni client ha una propria FIFO di risposta? Come fa il server a sapere quale usare?
6. Perché il server apre la propria FIFO anche in scrittura?
7. Che cosa fa `unlink()` su una FIFO che un altro processo sta usando?

<details>
<summary>Risposte</summary>

1. La FIFO ha un nome nel file system, quindi la possono aprire processi qualsiasi; la pipe non ha nome e si passa solo per eredità. In comune hanno il funzionamento: buffer nel kernel, flusso di byte a senso unico, EOF e `SIGPIPE`.
2. Nel buffer del kernel, come per le pipe. Il file nel file system serve solo come nome: non contiene dati, quindi la dimensione è 0.
3. `open()` si blocca finché un altro processo non la apre in scrittura. Con `O_NONBLOCK` l’apertura in lettura ritorna subito (mentre l’apertura in scrittura senza lettori fallisce con `ENXIO`).
4. Perché ogni `write()` di al massimo `PIPE_BUF` byte è atomica. Condizione: ogni messaggio deve essere scritto con una sola `write()` di al massimo `PIPE_BUF` byte.
5. Perché se le risposte passassero da una FIFO comune, ogni client potrebbe leggere la risposta destinata a un altro. Il server legge il PID del client nella richiesta e costruisce il nome `/tmp/tpsit_client_<PID>`.
6. Per non ricevere EOF quando l’ultimo client chiude: finché il server stesso tiene aperta un’estremità di scrittura, `read()` aspetta i client successivi.
7. Toglie solo il nome dal file system: chi l’ha già aperta continua a usarla; nessun nuovo processo può più aprirla con quel nome.

</details>

---

[← Le pipe](02-pipe.md) · [Indice](README.md) · [Memoria condivisa e semafori →](04-memoria_condivisa_e_semafori.md)
