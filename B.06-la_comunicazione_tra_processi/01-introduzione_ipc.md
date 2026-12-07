# Capitolo 1 – Introduzione alla comunicazione tra processi

> [← Modulo 6 – Sincronizzazione dei processi tramite segnali](../B.05-sincronizzazione_dei_processi_tramite_segnali/) · [Indice](README.md) · [Le pipe →](02-pipe.md)

## Obiettivi

- Capire perché due processi, a differenza di due thread, **non** possono scambiarsi dati semplicemente con una variabile.
- Conoscere i meccanismi di **IPC** (*Inter-Process Communication*) offerti da Linux e le loro differenze.
- Sapere che cos’è un **file descriptor** e che cosa eredita un processo figlio dopo `fork()` e dopo `exec()`.
- Vedere i limiti della comunicazione tramite file, che motivano tutti gli altri meccanismi.

---

## 1.1 Il problema: processi con memorie separate

Nel modulo 3 abbiamo visto che `fork()` crea un figlio che è una **copia** del padre. Ha lo stesso codice e le stesse variabili, ma in una memoria tutta sua. Dopo la `fork()` ogni modifica resta nel processo che l’ha fatta:

```c
int dato = 10;
pid_t pid = fork();
if (pid == 0) {          /* figlio */
    dato = 99;           /* modifica la PROPRIA copia */
    exit(0);
}
wait(NULL);
printf("%d\n", dato);    /* il padre stampa 10, non 99 */
```

È una scelta voluta del sistema operativo. Ogni processo ha il proprio **spazio di indirizzamento**, così un processo che sbaglia non può rovinare la memoria degli altri. Ma se due processi devono collaborare, per esempio uno produce dati e l’altro li elabora, serve un canale che **attraversi** questa separazione. Questo canale lo può offrire solo il **kernel**, l’unico che vede la memoria di tutti.

I segnali del modulo 6 sono un primo canale, ma trasportano solo un **numero** (quale segnale), non dati. In questo modulo vediamo i meccanismi che trasportano dati veri.

```text
   Processo A                     Processo B
 ┌────────────┐                 ┌────────────┐
 │ memoria  A │                 │ memoria  B │    🔒 i processi non vedono
 └─────┬──────┘                 └──────^─────┘    la memoria degli altri
       │ write()                read() │
───────┼───────────────────────────────┼────────── 🚧 confine utente / kernel
       │        ┌──────────────┐       │
       └───────>│    kernel    │───────┘          ⚙️ il kernel copia i dati
                │ (buffer IPC) │                  da un processo all’altro
                └──────────────┘
```


Con i **thread** (moduli 8–11) il problema non c’è: i thread dello stesso processo condividono la memoria. Ma, come vedremo, condividere la memoria porta altri problemi, e infatti anche tra processi la memoria condivisa (capitolo 4) richiede la sincronizzazione.

## 1.2 Panoramica dei meccanismi IPC

Linux offre molti meccanismi, nati in epoche diverse. In questo modulo vediamo quelli POSIX, i più usati oggi:

| Meccanismo | Come si identifica | Dati | Direzione | Capitolo |
| --- | --- | --- | --- | --- |
| **Pipe** | Nessun nome: due file descriptor ereditati con `fork()` | Flusso di byte | Una | 2 |
| **FIFO** | Un nome nel file system (`/tmp/canale`) | Flusso di byte | Una | 3 |
| **Memoria condivisa** | Un nome (`/bacheca`) oppure `mmap` prima di `fork()` | Qualsiasi: è memoria | – | 4 |
| **Semafori** | Un nome (`/mutex`) oppure in memoria condivisa | Solo un contatore | – | 4 |
| **Code di messaggi** | Un nome (`/coda`) | Messaggi interi con priorità | Una per coda | 5 |
| **Socket UNIX** | Un percorso (`/tmp/server.sock`) o `socketpair()` | Flusso di byte o messaggi | Due | 5 |

Si possono classificare secondo due criteri:

- **Chi può comunicare**. Le pipe funzionano solo tra processi **parenti**, perché si passano con `fork()`. Tutti gli altri meccanismi hanno un **nome** e collegano processi qualsiasi della stessa macchina. I socket di rete, che vedrete nel corso di reti, collegano anche macchine diverse.
- **Trasferimento o condivisione**. Pipe, FIFO, code e socket **trasferiscono** i dati: il kernel li copia dal mittente a un suo buffer e poi al destinatario, e si occupa anche della sincronizzazione (chi legge aspetta che ci siano dati). La memoria condivisa invece non copia niente: è più veloce, ma la sincronizzazione va fatta a mano con i semafori.

> Esistono anche gli IPC di **System V** (`shmget`, `semget`, `msgget`), più vecchi, che si incontrano ancora in programmi esistenti. Li citiamo nei capitoli 4 e 5.

## 1.3 I file descriptor

Quasi tutti i meccanismi IPC si usano attraverso un **file descriptor**, come i file. Un file descriptor è un piccolo intero non negativo che il processo usa per indicare al kernel un **file aperto**, cioè un file, una pipe, un socket o un terminale. Ogni processo ha una propria **tabella dei file descriptor**:

```
 Tabella dei file descriptor      Tabella dei file aperti        File, pipe,
 (una per processo)               (nel kernel)                   socket…
 ┌───┬────────┐                  ┌────────────────────┐
 │ 0 │   ●────┼────────────────> │ terminale, lettura │ ───>  /dev/pts/0
 │ 1 │   ●────┼────────────────> │ terminale, scrit.  │ ───>  /dev/pts/0
 │ 2 │   ●────┼──────┘           ├────────────────────┤
 │ 3 │   ●────┼────────────────> │ offset = 120       │ ───>  dati.txt
 │ 4 │        │                  │ modo = O_WRONLY    │
 └───┴────────┘                  └────────────────────┘
```

- I descriptor **0, 1 e 2** sono già aperti all’avvio del programma: **standard input**, **standard output** e **standard error**. `printf` scrive sul descriptor 1, `scanf` legge dal descriptor 0.
- `open()`, `pipe()`, `socket()` restituiscono **il numero libero più basso**: di solito 3, poi 4, e così via.
- Le system call di base sono sempre le stesse, qualunque sia l’oggetto: `read(fd, buffer, n)`, `write(fd, buffer, n)`, `close(fd)`.

Su Linux si vedono i descriptor di un processo nella cartella `/proc/<PID>/fd`:

```bash
$ ls -l /proc/self/fd
lrwx------ 1 studente studente 64 ... 0 -> /dev/pts/0
lrwx------ 1 studente studente 64 ... 1 -> /dev/pts/0
lrwx------ 1 studente studente 64 ... 2 -> /dev/pts/0
lr-x------ 1 studente studente 64 ... 3 -> /proc/12345/fd
```

In Python le stesse system call sono nel modulo `os`, con quasi lo stesso nome:

```python
fd = os.open("dati.txt", os.O_WRONLY | os.O_CREAT, 0o644)
os.write(fd, b"ciao\n")          # lavora con bytes, non con stringhe
os.close(fd)
```

## 1.4 Che cosa eredita il figlio

Dopo `fork()` il figlio riceve una **copia della tabella dei file descriptor**. Gli stessi numeri però puntano agli **stessi file aperti** del padre, che sono condivisi e non copiati. Padre e figlio condividono quindi anche la **posizione** (offset) nel file: se uno scrive 10 byte, l’altro scriverà dopo quei 10 byte.

```
  Padre                                        Figlio (dopo fork)
 ┌───┬───┐                                    ┌───┬───┐
 │ 3 │ ●─┼──────> ┌─────────────────┐ <───────┼─● │ 3 │
 └───┴───┘        │ offset condiviso│         └───┴───┘
                  └─────────────────┘
```

> 💻 **Esempio 01** – [`01-file_descriptor_ereditati.c`](esempi/01-file_descriptor_ereditati.c) ([versione Python](esempi/01-file_descriptor_ereditati.py)): padre e figlio scrivono a turno nello stesso file e le righe non si sovrascrivono. Il figlio elenca i propri descriptor in `/proc/self/fd`.

È proprio questo meccanismo che rende possibili le **pipe**: il padre crea il canale, chiama `fork()` e il figlio si ritrova i descriptor già aperti.

E dopo `exec()`? Il nuovo programma sostituisce codice e dati, ma la tabella dei file descriptor **resta**, tranne i descriptor marcati *close-on-exec* (flag `O_CLOEXEC` o `FD_CLOEXEC`). Per questo un programma lanciato dalla shell trova già aperti 0, 1 e 2, ed è così che la shell realizza le ridirezioni e le pipeline (capitolo 2).

| Dopo… | Memoria (variabili) | File descriptor | Offset dei file |
| --- | --- | --- | --- |
| `fork()` | Copiata: modifiche separate | Copiati, puntano agli stessi file aperti | Condiviso |
| `exec()` | Sostituita dal nuovo programma | Mantenuti (tranne close-on-exec) | Mantenuto |

> 🐍 **In Python** i descriptor creati da `os.open`, `os.pipe` e `socket` sono *non ereditabili* per default (PEP 446): sopravvivono a `fork()` ma vengono chiusi da `exec()`. Per passarli a un altro programma si usa `os.set_inheritable(fd, True)`. I descriptor 0, 1 e 2, e quelli ottenuti con `os.dup2()`, restano ereditabili.

## 1.5 Comunicare tramite un file

Il modo più ovvio per passare un dato da un processo a un altro è un **file**: uno scrive, l’altro legge.

> 💻 **Esempio 02** – [`02-comunicazione_tramite_file.c`](esempi/02-comunicazione_tramite_file.c) ([versione Python](esempi/02-comunicazione_tramite_file.py)): se il padre legge subito trova il file vuoto. Deve aspettare la fine del figlio con `waitpid()`.

Funziona, ma ha diversi limiti:

1. **Sincronizzazione**: chi legge non sa quando i dati sono pronti. Deve aspettare che lo scrittore termini, oppure controllare continuamente il file (*polling*), sprecando processore.
2. **Niente flusso**: non si possono elaborare i dati “man mano” che arrivano senza inventare un protocollo (dove sono arrivato? il resto è già stato scritto?).
3. **Lentezza e pulizia**: i dati passano dal file system e restano su disco se nessuno cancella il file.
4. **Accessi concorrenti**: se più processi scrivono nello stesso file servono i *lock* sui file (`flock`, `fcntl`), un argomento a parte.

I meccanismi IPC risolvono questi problemi in modo diverso. Pipe e FIFO, per esempio, fanno **attendere** il lettore finché i dati non arrivano, e gli segnalano la fine dei dati.

## 1.6 Come scegliere

| Situazione | Meccanismo consigliato |
| --- | --- |
| Padre e figlio, un flusso di dati in un senso (come `ls \| wc`) | Pipe |
| Due programmi indipendenti, un flusso di dati | FIFO |
| Molti dati da condividere, accesso veloce, anche casuale | Memoria condivisa + semafori |
| Messaggi separati, con urgenze diverse | Coda di messaggi |
| Client e server, dialogo nei due sensi | Socket UNIX |
| Solo “avvisare” un altro processo che è successo qualcosa | Segnali (modulo 6) |

Nel capitolo 5 confronteremo i meccanismi anche con una misura delle prestazioni.

---

## Best practice

- **Controlla sempre** il valore restituito dalle system call (`-1` indica un errore) e stampa la causa con `perror()`. In Python gli errori diventano eccezioni (`OSError` e sottoclassi).
- **Chiudi** i descriptor che non usi più, soprattutto prima di `fork()` ed `exec()`. Un descriptor dimenticato aperto causa problemi difficili da trovare, come vedremo con le pipe.
- **Svuota il buffer** di `printf` (`fflush(stdout)`) prima di `fork()`, prima di `exec()` e prima di `_exit()`: altrimenti le righe possono comparire due volte o andare perse.
- Usa `/proc/<PID>/fd`, `lsof -p <PID>` e `strace -f` per vedere che cosa sta facendo davvero un processo.

## Errori frequenti

- Pensare che una variabile globale modificata dal figlio sia visibile al padre.
- Leggere un file prodotto da un altro processo senza aspettare che sia completo.
- Dimenticare che dopo `fork()` padre e figlio condividono l’offset: due processi che scrivono nello stesso file aperto **prima** della `fork()` alternano le righe, mentre due processi che aprono il file **ognuno per conto suo** si sovrascrivono a vicenda.
- Chiamare `printf` senza `\n` o senza `fflush` prima di `fork()`: il testo nel buffer viene copiato e stampato due volte.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 01 | [Che cosa eredita il figlio](esercizi/01-base.md#esercizio-01--che-cosa-eredita-il-figlio) | ★ base |

---

## Domande di verifica

1. Perché due processi non possono comunicare attraverso una variabile globale, mentre due thread sì?
2. Che cos’è un file descriptor? Quali descriptor sono già aperti all’avvio di un programma?
3. Dopo `fork()` padre e figlio hanno lo stesso descriptor 3 aperto su un file. Se il padre scrive 10 byte, dove scriverà il figlio? Perché?
4. Che cosa succede ai file descriptor dopo `exec()`? Perché questa regola è indispensabile per la shell?
5. Indica tre limiti della comunicazione tramite file.
6. Qual è la differenza fondamentale tra memoria condivisa e pipe, dal punto di vista della sincronizzazione?
7. Quali meccanismi IPC possono collegare due programmi lanciati da terminali diversi? Quali no, e perché?

<details>
<summary>Risposte</summary>

1. Perché ogni processo ha il proprio spazio di indirizzamento: dopo `fork()` il figlio ha una copia della memoria e le modifiche restano separate. I thread dello stesso processo condividono la stessa memoria.
2. Un intero che il processo usa per indicare al kernel un file aperto (file, pipe, socket, terminale). All’avvio sono aperti 0 (standard input), 1 (standard output) e 2 (standard error).
3. Dopo quei 10 byte: i due descriptor puntano allo stesso “file aperto” del kernel, che contiene l’offset condiviso.
4. Restano aperti (tranne quelli con close-on-exec). La shell apre file e pipe, li collega a 0, 1 e 2 con `dup2()` e poi esegue il comando con `exec()`: il comando trova input e output già ridiretti senza saperlo.
5. Chi legge non sa quando i dati sono pronti; non si possono leggere i dati man mano che arrivano; i dati passano dal disco e vanno cancellati; servono lock se più processi scrivono.
6. Nella pipe il kernel sincronizza da solo: il lettore aspetta se la pipe è vuota, lo scrittore aspetta se è piena. Nella memoria condivisa non c’è alcuna sincronizzazione automatica: servono i semafori.
7. FIFO, memoria condivisa con nome, semafori con nome, code di messaggi e socket UNIX, perché hanno un nome che entrambi possono aprire. Le pipe no: non hanno nome e si passano solo per eredità con `fork()`.

</details>

---

[← Modulo 6 – Sincronizzazione dei processi tramite segnali](../B.05-sincronizzazione_dei_processi_tramite_segnali/) · [Indice](README.md) · [Le pipe →](02-pipe.md)
