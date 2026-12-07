# Modulo 7 – Esercizi di livello intermedio ★★

> [← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)

Esercizi che combinano più concetti: protocolli su pipe, pipeline di più comandi, client-server su FIFO, memoria condivisa con semafori e code di messaggi. Ognuno richiede da 45 a 90 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 04 | [Calcolatrice client-server](#esercizio-04--calcolatrice-client-server) | 2 | Codice |
| 05 | [Pipeline a tre comandi](#esercizio-05--pipeline-a-tre-comandi) | 2 | Codice |
| 06 | [Trova l’errore: pipe](#esercizio-06--trova-lerrore-pipe) | 2 | Teoria |
| 08 | [Server di log](#esercizio-08--server-di-log) | 3 | Codice |
| 09 | [Contatore condiviso](#esercizio-09--contatore-condiviso) | 4 | Codice e misure |
| 11 | [Coda di stampa](#esercizio-11--coda-di-stampa) | 5 | Codice |

**Come consegnare**: un file `NN-nome_esercizio.c` (o `.py`) che si compila senza avvisi con `gcc -Wall -Wextra`, più le risposte alle domande. Per gli esercizi con le misure riporta i risultati in una tabella.


> 🔒 Le soluzioni (programmi C e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 04 – Calcolatrice client-server

**Capitolo 2** · Codice · *Concetti: due pipe, protocollo a messaggi fissi, terminazione*

Il padre fa da **client** e il figlio da **server di calcolo**. Il padre legge dalla tastiera operazioni come `12 * 7` o `100 / 8`, le manda al figlio con una pipe e riceve il risultato con un’altra.

1. Le richieste e le risposte sono `struct` di **lunghezza fissa**, scritte e lette con una sola `write()`/`read()`:

   ```c
   struct richiesta { double a, b; char op; };          /* op: + - * / */
   struct risposta  { double risultato; int errore; };  /* errore: 0 = ok, 1 = divisione per zero, 2 = operatore sconosciuto */
   ```

2. Il figlio esegue un ciclo: legge una richiesta, calcola, scrive la risposta. Termina quando riceve EOF.
3. Il padre stampa il risultato o un messaggio di errore chiaro. Termina con `fine` o Ctrl+D, chiude la pipe delle richieste e attende il figlio.
4. Alla fine il **figlio** stampa quante operazioni ha eseguito, per tipo.

Output possibile:

```
> 12 * 7
= 84
> 100 / 0
errore: divisione per zero
> 3 ^ 2
errore: operatore sconosciuto
> fine
[server] operazioni eseguite: + 0, - 0, * 1, / 1, errori 2
```

**Domande**:

1. Perché con le `struct` di lunghezza fissa non serve un separatore tra i messaggi?
2. Perché il padre deve chiudere la pipe delle richieste **prima** di chiamare `wait()`?
3. Il protocollo funzionerebbe anche se client e server fossero su due computer diversi? Che problemi potrebbero nascere con i `double` e con l’allineamento delle `struct`?

---

## Esercizio 05 – Pipeline a tre comandi

**Capitolo 2** · Codice · *Concetti: due pipe, tre figli, `dup2()`, chiusura di tutti i descriptor*

Scrivi un programma che esegue

```bash
ps aux | grep bash | wc -l
```

con **due pipe** e **tre figli**:

```
   ps ──> pipe 1 ──> grep ──> pipe 2 ──> wc
```

1. Il figlio `grep` ha **stdin** dalla pipe 1 e **stdout** sulla pipe 2.
2. **Ogni** processo, compreso il padre, deve chiudere **tutti** i descriptor delle pipe che non usa: sono 4 descriptor in totale. Uno solo dimenticato blocca la pipeline.
3. Il padre attende i tre figli e stampa il codice di uscita di ciascuno, in ordine di terminazione.

**Seconda parte** – generalizza: il programma riceve i comandi sulla riga di comando separati da `+` e costruisce una pipeline di lunghezza qualsiasi (N comandi, N−1 pipe):

```
$ ./05-pipeline ps aux + grep bash + wc -l
3
```

Suggerimento: crea **tutte** le pipe in un array prima delle `fork()`, poi in ogni figlio collega quelle giuste e chiudile tutte.

```c
int pipe_fd[MAX][2];
for (int i = 0; i < n - 1; i++) pipe(pipe_fd[i]);
for (int i = 0; i < n; i++) {
    if (fork() == 0) {
        if (i > 0)     dup2(pipe_fd[i - 1][0], STDIN_FILENO);   /* input dal comando precedente */
        if (i < n - 1) dup2(pipe_fd[i][1], STDOUT_FILENO);      /* output al comando successivo */
        /* chiudi TUTTI i descriptor delle pipe, poi exec */
    }
}
/* il padre chiude tutto e aspetta */
```

**Domande**:

1. Quanti descriptor delle pipe deve chiudere il padre? E ciascun figlio, dopo i `dup2()`?
2. Perché il risultato di `ps aux | grep bash | wc -l` è sempre almeno 1, anche se non ci sono shell aperte?
3. In che ordine terminano i tre figli? È sempre lo stesso?

---

## Esercizio 06 – Trova l’errore: pipe

**Capitolo 2** · Teoria · *Concetti: EOF, chiusura, deadlock, buffer di stdio*

Ogni frammento contiene un errore. Per ognuno spiega **che cosa succede** quando lo si esegue (si blocca? stampa qualcosa di sbagliato?), **perché** e **come correggerlo**. I controlli sugli errori sono omessi per brevità.

**Frammento A**

```c
int fd[2];
pipe(fd);
if (fork() == 0) {
    char c;
    while (read(fd[0], &c, 1) > 0) putchar(c);
    exit(0);
}
close(fd[0]);
write(fd[1], "ciao\n", 5);
close(fd[1]);
wait(NULL);
```

**Frammento B**

```c
int fd[2];
if (fork() == 0) {
    pipe(fd);
    write(fd[1], "dati", 4);
    exit(0);
}
pipe(fd);
char buf[10];
read(fd[0], buf, sizeof buf);
```

**Frammento C**

```c
int a[2], b[2];
pipe(a); pipe(b);
if (fork() == 0) {                   /* figlio */
    int x;
    read(a[0], &x, sizeof x);        /* aspetta un numero dal padre */
    x = x * 2;
    write(b[1], &x, sizeof x);
    exit(0);
}
int y;
read(b[0], &y, sizeof y);            /* padre: aspetta il risultato */
int x = 21;
write(a[1], &x, sizeof x);
```

**Frammento D**

```c
int fd[2];
pipe(fd);
if (fork() == 0) {
    dup2(fd[1], 1);
    close(fd[0]); close(fd[1]);
    execlp("ls", "ls", NULL);
}
if (fork() == 0) {
    dup2(fd[0], 0);
    close(fd[0]); close(fd[1]);
    execlp("sort", "sort", NULL);
}
wait(NULL);
wait(NULL);
close(fd[0]); close(fd[1]);
```

**Frammento E** – il programma scrive in un file `log.txt` con `./prog > log.txt`

```c
printf("Avvio del programma\n");
for (int i = 0; i < 3; i++) {
    if (fork() == 0) {
        printf("figlio %d\n", i);
        exit(0);
    }
}
while (wait(NULL) > 0) ;
```

Quante volte compare “Avvio del programma” nel file? E se il programma stampa sul terminale?

**Frammento F**

```c
int fd[2];
pipe(fd);
if (fork() == 0) {
    close(fd[1]);
    char buf[100];
    int n = read(fd[0], buf, sizeof buf);
    printf("ricevuto: %s\n", buf);
    exit(0);
}
close(fd[0]);
write(fd[1], "ciao", 4);
```

---

## Esercizio 08 – Server di log

**Capitolo 3** · Codice · *Concetti: FIFO con più scrittori, messaggi atomici, segnali, file*

Un **server di log** riceve messaggi da molti programmi e li scrive in un unico file, ognuno con data, ora e mittente. È ciò che fanno servizi come `syslog`.

**Server** (`08-server_di_log.c`):

1. Crea la FIFO `/tmp/tpsit_log` con permessi `0622` e la apre in lettura (e anche in scrittura, per non ricevere EOF tra un client e l’altro).
2. Legge messaggi di lunghezza fissa:

   ```c
   struct messaggio {
       pid_t pid;
       int   livello;          /* 0 = INFO, 1 = AVVISO, 2 = ERRORE */
       char  testo[200];
   };                           /* 208 byte < PIPE_BUF: ogni write() è atomica */
   ```

3. Per ogni messaggio aggiunge una riga al file `server.log`:

   ```
   2026-12-06 18:30:12 [pid 4242] AVVISO: spazio su disco quasi esaurito
   ```

   e la scrive subito su disco con `fflush()`.
4. Con Ctrl+C (`SIGINT`) il server stampa quanti messaggi ha ricevuto per livello, chiude il file e cancella la FIFO.

**Client** (`08-client_log.c`): `./08-client_log livello "testo"` manda un messaggio; con l’opzione `-n 100` ne manda 100 numerati, per le prove di carico. Se il server non è attivo, lo dice e termina (apri la FIFO con `O_NONBLOCK` e controlla l’errore `ENXIO`).

Prova di carico: avvia 5 client insieme con `-n 1000` e verifica che `server.log` contenga **esattamente** 5000 righe complete, nessuna spezzata.

```bash
for i in 1 2 3 4 5; do ./08-client_log 0 "prova" -n 1000 & done; wait
wc -l server.log
```

**Domande**:

1. Perché le righe di client diversi non si mescolano? Che cosa succederebbe con messaggi da 10.000 byte?
2. Perché il server apre la FIFO anche in scrittura?
3. Il gestore di `SIGINT` può chiamare `fprintf()` e `fclose()`? Come hai organizzato la chiusura del server?

---

## Esercizio 09 – Contatore condiviso

**Capitolo 4** · Codice e misure · *Concetti: memoria condivisa, race condition, semafori, granularità*

N processi incrementano un contatore in memoria condivisa, K volte ciascuno. Il programma si usa così: `./09-contatore_condiviso N K`.

1. **Prova 1 – senza protezione**: ogni processo esegue `(*contatore)++` K volte. Stampa il valore atteso, quello ottenuto e la percentuale di incrementi persi.
2. **Prova 2 – semaforo per ogni incremento**: `sem_wait()` e `sem_post()` intorno a **ogni** incremento.
3. **Prova 3 – semaforo per blocchi**: ogni processo somma K incrementi in una variabile **locale** e poi aggiunge il totale al contatore condiviso in una sola sezione critica.
4. Per ogni prova misura il tempo con `clock_gettime(CLOCK_MONOTONIC, …)`.

```c
volatile long *contatore = mmap(NULL, sizeof(long), PROT_READ | PROT_WRITE,
                                MAP_SHARED | MAP_ANONYMOUS, -1, 0);
sem_t *mutex = sem_open("/tpsit_contatore", O_CREAT | O_EXCL, 0600, 1);
```

Riempi la tabella per N = 2, 4, 8 e K = 1.000.000:

| N | Prova | Atteso | Ottenuto | Tempo |
| --- | --- | --- | --- | --- |
| 4 | senza protezione | 4.000.000 | | |
| 4 | semaforo per incremento | 4.000.000 | | |
| 4 | semaforo per blocchi | 4.000.000 | | |

**Bonus**: aggiungi una quarta prova con l’operazione atomica del compilatore `__atomic_fetch_add(contatore, 1, __ATOMIC_SEQ_CST)`, senza semaforo. Com’è il tempo rispetto alle altre?

**Domande**:

1. Perché nella prova 1 si perdono incrementi anche se ogni processo esegue codice corretto?
2. Perché la prova 2 è così lenta? Che cosa succede ogni volta che un processo trova il semaforo occupato?
3. La prova 3 è sempre applicabile? Fai un esempio in cui non si può accumulare il risultato in locale.
4. Con N = 1 la prova 1 perde incrementi? Perché?

---

## Esercizio 11 – Coda di stampa

**Capitolo 5** · Codice · *Concetti: coda di messaggi, priorità, messaggio di fine*

Simula una **stampante condivisa**: più processi mandano “documenti” a una coda di messaggi; la stampante li stampa uno alla volta, **prima quelli urgenti**.

1. Il programma principale crea la coda `/tpsit_stampa` e poi:
   - un processo **stampante**, che riceve i documenti e li “stampa” aspettando 100 ms per pagina;
   - 4 processi **utente**, che mandano ciascuno 3 documenti a intervalli casuali tra 50 e 300 ms.
2. Ogni documento è un messaggio:

   ```c
   struct documento {
       pid_t utente;
       int   pagine;            /* 1–5 */
       char  nome[64];          /* es. "relazione_3.pdf" */
   };
   ```

   I documenti normali hanno priorità 1, quelli **urgenti** (circa uno su quattro, a caso) priorità 10.
3. Quando tutti gli utenti hanno finito, il programma principale manda un documento speciale `FINE` con priorità **0**: la stampante lo riceverà solo dopo tutti gli altri e terminerà.
4. La stampante stampa per ogni documento il tempo di attesa in coda; alla fine stampa l’attesa media dei documenti urgenti e di quelli normali.

Output possibile:

```
[utente 4251] invia relazione_1.pdf (3 pag.)
[utente 4252] invia URGENTE verbale_1.pdf (1 pag.)
[stampante] stampa verbale_1.pdf (URGENTE, 1 pag.) dopo 12 ms di attesa
...
[stampante] FINE: 12 documenti, 31 pagine
            attesa media urgenti: 85 ms, normali: 640 ms
```

**Domande**:

1. Perché il messaggio `FINE` con priorità 0 arriva sempre per ultimo? Funzionerebbe con una pipe?
2. Che cosa succede se gli utenti mandano più documenti di quanti la coda ne può contenere (`mq_maxmsg`)?
3. Se arrivassero di continuo documenti urgenti, che cosa succederebbe a quelli normali? Come si chiama il problema e come lo risolveresti?

---

[← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)
