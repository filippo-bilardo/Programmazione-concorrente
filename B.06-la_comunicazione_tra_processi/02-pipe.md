# Capitolo 2 – Le pipe

> [← Introduzione alla comunicazione tra processi](01-introduzione_ipc.md) · [Indice](README.md) · [Le FIFO →](03-fifo.md)

## Obiettivi

- Creare una pipe con `pipe()` e usarla con `read()` e `write()`.
- Far comunicare padre e figlio, chiudendo correttamente le estremità inutilizzate.
- Capire quando `read()` restituisce la fine dei dati (EOF) e quando arriva `SIGPIPE`.
- Ridirigere lo standard input e lo standard output con `dup2()` e ricostruire una pipeline della shell come `ls | wc -l`.
- Usare `popen()` per lanciare un comando e leggerne l’output.

---

## 2.1 Che cos’è una pipe

Una **pipe** (“tubo”) è un canale di comunicazione **a senso unico** gestito dal kernel. Un processo scrive a un’estremità, un altro legge dall’altra, e i byte escono **nello stesso ordine** in cui sono entrati (FIFO, *first in, first out*). È lo strumento che la shell usa per il simbolo `|`:

```bash
ls -1 /usr/bin | wc -l        # l'output di ls diventa l'input di wc
```

Si crea con la system call `pipe()`, che riempie un array di **due file descriptor**:

```c
int fd[2];
if (pipe(fd) == -1) { perror("pipe"); exit(1); }
/* fd[0] = estremità di LETTURA    fd[1] = estremità di SCRITTURA */
```

```
              write(fd[1], ...)                    read(fd[0], ...)
  scrittore ────────────────────> ┌──────────────────┐ ────────────────> lettore
                                  │ buffer nel kernel │
                                  │  (64 KiB su Linux)│
                                  └──────────────────┘
```

Un modo per ricordarlo: come per 0 (stdin) e 1 (stdout), **0 è per leggere e 1 è per scrivere**.

In Python: `r, w = os.pipe()`.

> 💻 **Esempio 03** – [`03-pipe_base.c`](esempi/03-pipe_base.c) ([versione Python](esempi/03-pipe_base.py)): tre `write()` e una sola `read()` che restituisce tutto insieme.

L’esempio mostra una proprietà importante: una pipe trasporta un **flusso di byte**, non messaggi. Tre `write()` di 6, 8 e 5 byte possono essere lette con una sola `read()` di 19 byte, o con 19 `read()` di un byte. Se servono messaggi separati bisogna stabilire un **protocollo**: un carattere separatore (per esempio `\n`), messaggi di lunghezza fissa, oppure la lunghezza scritta prima del messaggio.

## 2.2 Pipe tra padre e figlio

Una pipe usata da un solo processo serve a poco. Il trucco è crearla **prima** di `fork()`: il figlio eredita entrambi i descriptor (capitolo 1) e i due processi si ritrovano collegati.

```
 1) pipe(fd)              2) fork()                    3) close() delle estremità inutili
                                                          (padre scrive, figlio legge)
   Padre                    Padre        Figlio           Padre               Figlio
  fd[0] fd[1]             fd[0] fd[1]  fd[0] fd[1]        fd[1] ──> pipe ──> fd[0]
    ▲    │                  ▲    │       ▲    │
    └pipe┘                  └─pipe (una sola!)┘
```

```c
int fd[2];
pipe(fd);
pid_t pid = fork();
if (pid == 0) {                       /* figlio: LETTORE */
    close(fd[1]);                     /* non scrive: chiude la scrittura */
    char buf[64];
    ssize_t n;
    while ((n = read(fd[0], buf, sizeof buf)) > 0)
        write(STDOUT_FILENO, buf, n);
    close(fd[0]);
    exit(0);
}
close(fd[0]);                         /* padre: SCRITTORE, chiude la lettura */
write(fd[1], "ciao figlio\n", 12);
close(fd[1]);                         /* il figlio riceverà EOF */
wait(NULL);
```

> 💻 **Esempio 04** – [`04-pipe_padre_figlio.c`](esempi/04-pipe_padre_figlio.c) ([versione Python](esempi/04-pipe_padre_figlio.py)): il padre manda tre righe a distanza di un secondo, il figlio le stampa in maiuscolo appena arrivano.

Il comportamento di `read()` e `write()` su una pipe è la base di tutta la sincronizzazione:

| Situazione | `read()` | `write()` |
| --- | --- | --- |
| Ci sono dati / c’è spazio | Restituisce subito i byte disponibili (al massimo quanti richiesti) | Scrive e ritorna |
| Pipe **vuota**, qualche scrittore ancora aperto | **Si blocca** finché arrivano dati | – |
| Pipe **piena** (64 KiB) | – | **Si blocca** finché il lettore libera spazio |
| Pipe vuota, **nessuno** scrittore aperto | Restituisce **0**: fine dei dati (EOF) | – |
| **Nessun** lettore aperto | – | Il processo riceve **`SIGPIPE`** (o errore `EPIPE`) |

È la stessa logica del produttore-consumatore che vedrete con i thread (modulo 10). Qui il buffer e le attese li gestisce il kernel.

## 2.3 Chiudere le estremità inutilizzate

L’ultima colonna della tabella spiega la regola più importante delle pipe: **ogni processo chiude subito l’estremità che non usa**.

`read()` restituisce EOF solo quando **tutti** i descriptor di scrittura della pipe sono chiusi, in **tutti** i processi. Se il figlio lettore dimentica di chiudere la **propria** copia di `fd[1]`, c’è sempre uno scrittore aperto: lui stesso. Quando il padre ha finito e chiude, il figlio resta bloccato in `read()` **per sempre**, in attesa di dati che solo lui potrebbe scrivere.

> 💻 **Esempio 05** – [`05-pipe_eof_e_chiusura.c`](esempi/05-pipe_eof_e_chiusura.c) ([versione Python](esempi/05-pipe_eof_e_chiusura.py)): senza `close(fd[1])` il figlio resta bloccato e viene sbloccato da un allarme dopo 2 secondi; con la `close()` riceve EOF subito.

Lo stesso vale nell’altro senso: se lo scrittore non chiude la lettura, non riceverà mai `SIGPIPE` quando il lettore se ne va, perché c’è ancora un lettore aperto: lui stesso.

## 2.4 Capacità della pipe e `SIGPIPE`

Il buffer di una pipe è limitato: su Linux di solito **64 KiB** (si legge con `fcntl(fd, F_GETPIPE_SZ)`). Quando è pieno, `write()` **blocca** lo scrittore finché il lettore non legge: un produttore veloce viene rallentato automaticamente al ritmo del consumatore. Con il flag `O_NONBLOCK` la scrittura non si blocca e fallisce con l’errore `EAGAIN`.

Scrivere in una pipe che **nessuno può più leggere** è un errore: il kernel manda allo scrittore il segnale **`SIGPIPE`**, che per default lo **termina**. È il motivo per cui `yes | head -1` termina: quando `head` esce, `yes` riceve `SIGPIPE`. Se il programma ignora `SIGPIPE` (`signal(SIGPIPE, SIG_IGN)`), `write()` restituisce -1 con `errno = EPIPE` e il programma può gestire la situazione. I server lo fanno sempre, per non morire quando un client si disconnette.

> 💻 **Esempio 10** – [`10-capacita_pipe.c`](esempi/10-capacita_pipe.c) ([versione Python](esempi/10-capacita_pipe.py)): misura la capacità della pipe (65536 byte) e mostra un figlio ucciso da `SIGPIPE`.

> 🐍 **In Python** `SIGPIPE` è ignorato per default dall’interprete: scrivere in una pipe senza lettori solleva l’eccezione `BrokenPipeError`.

Due regole sull’**atomicità**: una `write()` di al massimo `PIPE_BUF` byte (4096 su Linux) è **atomica**, cioè i suoi byte non si mescolano con quelli di altri scrittori. Una `write()` più grande può essere spezzata e mescolata. Questo conta quando più processi scrivono nella stessa pipe o FIFO (capitolo 3).

## 2.5 Comunicazione nei due sensi

Una pipe va in un solo senso. Per un dialogo (richiesta e risposta) servono **due pipe**:

```
            richieste[1] ──> pipe 1 ──> richieste[0]
   Padre                                                Figlio
            risposte[0]  <── pipe 2 <── risposte[1]
```

> 💻 **Esempio 06** – [`06-pipe_bidirezionale.c`](esempi/06-pipe_bidirezionale.c) ([versione Python](esempi/06-pipe_bidirezionale.py)): il padre manda numeri, il figlio risponde con il quadrato. I numeri viaggiano in binario (`write(fd, &x, sizeof x)`), cosa possibile perché i due processi sono sulla stessa macchina.

Con due pipe bisogna stare attenti al **deadlock**. Se entrambi i processi cominciano con una `read()`, aspettano per sempre un messaggio che l’altro non manderà mai. Lo stesso succede se entrambi scrivono molti dati senza leggere, finché le due pipe sono piene. Il protocollo deve stabilire **chi parla per primo**.

## 2.6 Ridirezione con `dup2()`

Come fa la shell a far scrivere `ls` in una pipe, se `ls` scrive semplicemente su stdout (descriptor 1)? Con **`dup2()`**:

```c
dup2(vecchio, nuovo);   /* "nuovo" diventa una copia di "vecchio" (chiudendolo prima se era aperto) */
```

Dopo `dup2(fd, 1)` il descriptor 1 punta allo stesso file aperto di `fd`: tutto ciò che il programma scrive su stdout (`printf`, `puts`, `write(1, …)`) finisce lì. È ciò che fa la shell con `comando > file`:

```
  prima di dup2(fd, 1)             dopo dup2(fd, 1) e close(fd)
  1 ──> terminale                  1 ──> uscita.txt
  3 ──> uscita.txt                 3     (chiuso)
```

> 💻 **Esempio 07** – [`07-dup2_ridirezione.c`](esempi/07-dup2_ridirezione.c) ([versione Python](esempi/07-dup2_ridirezione.py)): stdout ridiretto in un file con `dup2()` e poi ripristinato grazie a una copia salvata con `dup()`.

Prima di ridirigere ricordati di chiamare `fflush(stdout)`: altrimenti le righe ancora nel buffer di `printf` finiscono nel posto sbagliato.

## 2.7 Ricostruire `ls | wc -l`

Mettendo insieme `pipe()`, `fork()`, `dup2()` ed `exec()` si ottiene esattamente ciò che fa la shell per una pipeline:

```c
int fd[2];
pipe(fd);

if (fork() == 0) {                 /* primo figlio: ls */
    dup2(fd[1], STDOUT_FILENO);    /* stdout → pipe */
    close(fd[0]); close(fd[1]);    /* dopo dup2 non servono più */
    execlp("ls", "ls", "-1", "/usr/bin", NULL);
    perror("exec ls"); _exit(1);
}
if (fork() == 0) {                 /* secondo figlio: wc */
    dup2(fd[0], STDIN_FILENO);     /* pipe → stdin */
    close(fd[0]); close(fd[1]);
    execlp("wc", "wc", "-l", NULL);
    perror("exec wc"); _exit(1);
}
close(fd[0]); close(fd[1]);        /* IMPORTANTE: il padre chiude tutto */
wait(NULL); wait(NULL);
```

```
            ┌──────┐  stdout = fd[1]   ┌──────┐   fd[0] = stdin  ┌──────┐
  shell ──> │  ls  │ ────────────────> │ pipe │ ───────────────> │  wc  │ ──> terminale
            └──────┘                   └──────┘                  └──────┘
```

> 💻 **Esempio 08** – [`08-ls_wc.c`](esempi/08-ls_wc.c) ([versione Python](esempi/08-ls_wc.py)): stampa lo stesso numero di `ls -1 /usr/bin | wc -l`.

Né `ls` né `wc` sanno di essere collegati da una pipe: leggono e scrivono su 0 e 1 come sempre. È la forza della filosofia UNIX: programmi piccoli che si combinano.

Tre dimenticanze tipiche bloccano la pipeline:

- il padre non chiude `fd[1]`, quindi `wc` non riceve mai EOF e non stampa il risultato;
- il figlio `wc` non chiude `fd[1]` dopo `dup2`, con lo stesso effetto;
- manca il `_exit()` dopo un `exec()` fallito, quindi il figlio continua a eseguire il codice del padre.

## 2.8 `popen()`

Per il caso più comune, lanciare un comando e leggerne l’output (o scrivergli l’input), la libreria C offre **`popen()`**. Crea la pipe, fa `fork()`, ed esegue il comando con la shell (`sh -c`):

```c
FILE *f = popen("uname -sr", "r");      /* "r": leggo l'output del comando */
fgets(riga, sizeof riga, f);
int stato = pclose(f);                   /* chiude, attende il figlio, restituisce lo stato */
```

> 💻 **Esempio 09** – [`09-popen.c`](esempi/09-popen.c) ([versione Python](esempi/09-popen.py)): legge l’output di `uname` e manda cinque nomi a `sort`.

Siccome `popen()` passa dalla shell, **non** va usata con testo inserito dall’utente: un nome come `x; rm -rf ~` verrebbe eseguito come comando (*command injection*). In Python si preferisce il modulo **`subprocess`**, che non usa la shell se non lo si chiede esplicitamente:

```python
r = subprocess.run(["sort", "-r"], input="b\na\nc\n", capture_output=True, text=True)
print(r.stdout)
```

---

## Best practice

- **Subito dopo `fork()`**, ogni processo chiude le estremità della pipe che non usa. Subito dopo `dup2()`, chiude anche il descriptor originale.
- Stabilisci un **protocollo**: separatore (`\n`), lunghezza fissa o lunghezza in testa. Non contare sul fatto che una `read()` restituisca esattamente ciò che ha scritto una `write()`.
- Controlla il valore restituito da `read()` e `write()`: possono trasferire **meno** byte di quelli richiesti, per esempio per un segnale o una pipe quasi piena in modalità non bloccante.
- Nei programmi che scrivono su pipe o socket di altri processi, ignora `SIGPIPE` e gestisci l’errore `EPIPE`.
- Dopo `exec()` scrivi sempre `perror()` e `_exit(1)`: se `exec()` ritorna, ha fallito.
- Usa `popen()` e `subprocess` per lanciare comandi, ma **mai** con input dell’utente passato alla shell.

## Errori frequenti

- Creare la pipe **dopo** `fork()`: padre e figlio hanno due pipe diverse e non comunicano.
- Dimenticare una `close()`: il lettore non riceve mai EOF e il programma resta appeso (esempio 05).
- Usare una sola pipe per i due sensi: un processo legge i propri messaggi.
- Due processi che fanno `read()` per primi sulle due pipe: deadlock.
- Leggere una stringa con `read()` e usarla senza aggiungere il terminatore `'\0'`.
- Dimenticare `fflush(stdout)` prima di `dup2()` o `fork()`.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 02 | [Un messaggio dal figlio](esercizi/01-base.md#esercizio-02--un-messaggio-dal-figlio) | ★ base |
| 03 | [Conta le righe](esercizi/01-base.md#esercizio-03--conta-le-righe) | ★ base |
| 04 | [Calcolatrice client-server](esercizi/02-intermedio.md#esercizio-04--calcolatrice-client-server) | ★★ intermedio |
| 05 | [Pipeline a tre comandi](esercizi/02-intermedio.md#esercizio-05--pipeline-a-tre-comandi) | ★★ intermedio |
| 06 | [Trova l’errore: pipe](esercizi/02-intermedio.md#esercizio-06--trova-lerrore-pipe) | ★★ intermedio |

---

## Domande di verifica

1. Che cosa contengono `fd[0]` e `fd[1]` dopo `pipe(fd)`? Perché la pipe va creata prima di `fork()`?
2. In quali casi `read()` su una pipe si blocca? Quando restituisce 0?
3. Perché un figlio lettore che non chiude `fd[1]` resta bloccato per sempre?
4. Che cosa succede a un processo che scrive in una pipe senza lettori? Come può evitare di terminare?
5. Che cosa garantisce il kernel per le scritture di al massimo `PIPE_BUF` byte?
6. Tre `write()` di 5 byte su una pipe: quanti byte può restituire la prima `read(fd, buf, 100)`? Che cosa se ne deduce?
7. Che cosa fa `dup2(fd, 1)`? Scrivi la sequenza di chiamate che usa la shell per `sort < dati.txt`.
8. Nell’esempio `ls | wc -l`, che cosa succede se il padre dimentica `close(fd[1])`?
9. Perché `popen()` è pericolosa con l’input dell’utente?

<details>
<summary>Risposte</summary>

1. `fd[0]` è l’estremità di lettura, `fd[1]` quella di scrittura. Va creata prima perché il figlio eredita i descriptor già aperti: se la si crea dopo, ognuno ha una pipe diversa.
2. Si blocca se la pipe è vuota e almeno un processo ha ancora aperta l’estremità di scrittura. Restituisce 0 (EOF) se la pipe è vuota e tutte le estremità di scrittura sono chiuse.
3. Perché l’EOF arriva solo quando tutti i descriptor di scrittura sono chiusi: la copia del figlio resta aperta, quindi c’è sempre un “possibile scrittore”, lui stesso.
4. Riceve `SIGPIPE`, che per default lo termina. Può ignorare il segnale (`signal(SIGPIPE, SIG_IGN)`): allora `write()` restituisce -1 con `errno = EPIPE`.
5. Che sono atomiche: i byte di quella `write()` arrivano tutti insieme, senza mescolarsi con quelli di altri scrittori.
6. Da 5 a 15, a seconda di quante scritture sono già avvenute. La pipe è un flusso di byte e non conserva i confini dei messaggi: serve un protocollo.
7. Fa puntare il descriptor 1 (stdout) allo stesso file aperto di `fd`. Per `sort < dati.txt`: `fork()`; nel figlio `fd = open("dati.txt", O_RDONLY)`, `dup2(fd, 0)`, `close(fd)`, `execlp("sort", "sort", NULL)`; il padre fa `wait()`.
8. `wc` non riceve mai EOF, perché il padre tiene aperta un’estremità di scrittura: resta bloccato in `read()` e non stampa il risultato; il padre resta bloccato in `wait()`.
9. Perché il comando viene eseguito dalla shell: caratteri come `;`, `|`, `$( )` nell’input dell’utente farebbero eseguire altri comandi.

</details>

---

[← Introduzione alla comunicazione tra processi](01-introduzione_ipc.md) · [Indice](README.md) · [Le FIFO →](03-fifo.md)
