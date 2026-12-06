# Modulo 7 – Esercizi di livello base ★

> [Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)

Esercizi per verificare di aver capito i concetti fondamentali del modulo: file descriptor ereditati, pipe, FIFO e criteri di scelta dei meccanismi IPC. Ognuno richiede da 20 a 45 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 01 | [Che cosa eredita il figlio](#esercizio-01--che-cosa-eredita-il-figlio) | 1 | Teoria |
| 02 | [Un messaggio dal figlio](#esercizio-02--un-messaggio-dal-figlio) | 2 | Codice |
| 03 | [Conta le righe](#esercizio-03--conta-le-righe) | 2 | Codice |
| 07 | [Chat su FIFO](#esercizio-07--chat-su-fifo) | 3 | Codice |
| 12 | [Quale meccanismo scegliere?](#esercizio-12--quale-meccanismo-scegliere) | 5 | Teoria |

**Come consegnare**: per gli esercizi di codice un file `NN-nome_esercizio.c` (oppure `NN-nome_esercizio.py`, se il docente lo permette) che si compila senza avvisi con `gcc -Wall -Wextra`; per quelli di teoria un breve testo con le risposte motivate.


> 🔒 Le soluzioni (programmi C e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 01 – Che cosa eredita il figlio

**Capitolo 1** · Teoria · *Concetti: memoria separata, file descriptor, offset condiviso, `exec()`*

Per ciascun frammento scrivi **che cosa stampa** (o che cosa contiene il file alla fine) e **perché**. Prova a rispondere prima di eseguirli, poi verifica.

**Frammento A**

```c
int x = 1;
if (fork() == 0) {
    x = x + 10;
    printf("figlio: %d\n", x);
    exit(0);
}
wait(NULL);
x = x + 100;
printf("padre: %d\n", x);
```

**Frammento B** – che cosa contiene `b.txt` alla fine?

```c
int fd = open("b.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
if (fork() == 0) {
    write(fd, "AAAA", 4);
    exit(0);
}
wait(NULL);
write(fd, "BB", 2);
close(fd);
```

**Frammento C** – che cosa contiene `c.txt` alla fine? Che cosa cambia rispetto a B?

```c
if (fork() == 0) {
    int fd = open("c.txt", O_WRONLY | O_CREAT, 0644);
    write(fd, "AAAA", 4);
    exit(0);
}
wait(NULL);
int fd = open("c.txt", O_WRONLY | O_CREAT, 0644);
write(fd, "BB", 2);
close(fd);
```

**Frammento D** – quante volte compare `Ciao`? E se si aggiunge `\n` dopo `Ciao`, eseguendo il programma sul terminale? E se l’output viene ridiretto in un file con `./prog > out.txt`?

```c
printf("Ciao ");
fork();
printf("mondo\n");
```

**Frammento E** – il programma `ls` lanciato con `exec` stampa sul terminale o nel file? Perché?

```c
int fd = open("elenco.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
dup2(fd, 1);
close(fd);
execlp("ls", "ls", "-l", NULL);
```

**Domanda finale**: completa la tabella.

| Che cosa | Dopo `fork()` | Dopo `exec()` |
| --- | --- | --- |
| Variabili globali e locali | | |
| File descriptor aperti | | |
| Offset dei file aperti | | |
| PID | | |
| Gestori dei segnali | | |

---

## Esercizio 02 – Un messaggio dal figlio

**Capitolo 2** · Codice · *Concetti: `pipe()`, `fork()`, chiusura delle estremità, EOF*

Il figlio fa da “tastiera” e il padre da “schermo”:

1. Il **figlio** legge righe dalla tastiera con `fgets()` e le scrive nella pipe, finché l’utente non scrive `fine` o preme Ctrl+D.
2. Il **padre** legge dalla pipe e stampa ogni riga **in maiuscolo**, preceduta dal numero di riga.
3. Alla fine il padre stampa quante righe e quanti caratteri ha ricevuto e il codice di uscita del figlio.

```c
int fd[2];
pipe(fd);
pid_t pid = fork();
if (pid == 0) {
    close(fd[0]);                       /* il figlio SCRIVE */
    char riga[256];
    while (fgets(riga, sizeof riga, stdin) != NULL && strcmp(riga, "fine\n") != 0)
        write(fd[1], riga, strlen(riga));
    close(fd[1]);
    exit(0);
}
close(fd[1]);                           /* il padre LEGGE */
/* ... leggi con read() o, più comodo, con fdopen(fd[0], "r") e fgets() ... */
```

`fdopen(fd, "r")` trasforma un file descriptor in un `FILE *`, così il padre può leggere **righe** intere con `fgets()` invece di blocchi di byte.

Output possibile:

```
ciao a tutti
[1] CIAO A TUTTI
la pipe funziona
[2] LA PIPE FUNZIONA
fine
Ricevute 2 righe, 30 caratteri. Il figlio è terminato con codice 0.
```

**Domande**:

1. Che cosa succede se il padre dimentica `close(fd[1])`? Prova e descrivi.
2. Perché conviene leggere con `fgets()` sul `FILE *` invece che con una sola `read()`?
3. Il figlio legge dalla tastiera anche se è un processo diverso dal padre: perché?

---

## Esercizio 03 – Conta le righe

**Capitolo 2** · Codice · *Concetti: `dup2()`, `exec()`, pipeline*

Scrivi un programma che esegue l’equivalente del comando

```bash
cat file.txt | wc -l
```

dove `file.txt` è passato sulla riga di comando: `./03-conta_righe dati.txt`.

1. Il padre crea la pipe e due figli.
2. Il primo figlio collega il suo **stdout** alla pipe con `dup2()` ed esegue `cat` con `execlp()`.
3. Il secondo figlio collega il suo **stdin** alla pipe ed esegue `wc -l`.
4. Il padre chiude **entrambe** le estremità, aspetta i figli e stampa il loro codice di uscita.
5. Se il file non esiste, `cat` stampa un errore e termina con codice diverso da 0: il padre deve segnalarlo.

Parti dall’esempio 08 e confronta il risultato con il comando vero:

```
$ ./03-conta_righe /etc/passwd
32
cat: uscito con codice 0
wc:  uscito con codice 0
$ cat /etc/passwd | wc -l
32
```

**Variante**: aggiungi un terzo argomento facoltativo per scegliere l’opzione di `wc` (`-l`, `-w` o `-c`).

**Domande**:

1. Perché dopo `dup2(fd[1], 1)` il figlio chiude sia `fd[0]` sia `fd[1]`?
2. Che cosa succede se il padre non chiude `fd[1]`? E se non chiude `fd[0]`?
3. Lo stesso risultato si ottiene con `wc -l < file.txt`, senza pipe: quale `dup2()` servirebbe?

---

## Esercizio 07 – Chat su FIFO

**Capitolo 3** · Codice · *Concetti: `mkfifo()`, apertura bloccante, deadlock nell’apertura, `fork()`*

Due utenti, in due terminali, si scambiano messaggi con **due FIFO**, una per direzione:

```
  terminale 1: ./07-chat_fifo A            terminale 2: ./07-chat_fifo B
       A scrive ──▶ /tmp/chat_ab ──▶ B legge
       A legge  ◀── /tmp/chat_ba ◀── B scrive
```

1. Un solo programma: l’argomento `A` o `B` decide quale FIFO usare per scrivere e quale per leggere.
2. Il programma crea le due FIFO (se esistono già va bene) e le apre.
3. Per scrivere e leggere **contemporaneamente**, fai `fork()`: il **figlio** legge dalla FIFO in arrivo e stampa i messaggi; il **padre** legge dalla tastiera e scrive nella FIFO in uscita.
4. Quando l’utente scrive `/esci`, il programma chiude la FIFO in uscita; l’altro utente riceve EOF e anche il suo programma termina.

Attenzione all’**ordine delle `open()`**. Se A e B aprono per prima la FIFO in lettura, si bloccano entrambi aspettando uno scrittore che non arriverà mai.

```c
if (strcmp(argv[1], "A") == 0) {
    out = open("/tmp/chat_ab", O_WRONLY);   /* A: prima la scrittura... */
    in  = open("/tmp/chat_ba", O_RDONLY);   /* ...poi la lettura */
} else {
    in  = open("/tmp/chat_ab", O_RDONLY);   /* B: ordine opposto */
    out = open("/tmp/chat_ba", O_WRONLY);
}
```

Output possibile (terminale A):

```
[chat A] in attesa dell'altro utente...
[chat A] collegato. Scrivi /esci per uscire.
ciao B!
                                   B: ciao A, come va?
/esci
[chat A] fine
```

**Domande**:

1. Che cosa succede se entrambi i programmi aprono prima la FIFO in lettura? Come si chiama questa situazione?
2. Perché serve `fork()`? Che cosa succederebbe con un solo processo che alterna `fgets()` e `read()`?
3. Chi deve cancellare le FIFO alla fine?

---

## Esercizio 12 – Quale meccanismo scegliere?

**Capitolo 5** · Teoria · *Concetti: confronto dei meccanismi IPC*

Per ogni situazione scegli il meccanismo IPC più adatto tra pipe, FIFO, memoria condivisa con semafori, coda di messaggi, socket UNIX e segnali. **Motiva** la scelta in una o due righe e indica un meccanismo che **non** sarebbe adatto, spiegando perché.

1. Un programma lancia `gzip` e gli passa i dati da comprimere.
2. Un sensore, gestito da un processo, aggiorna 1000 volte al secondo una tabella di 10.000 misure che tre processi di visualizzazione leggono in continuazione.
3. Più programmi, lanciati in momenti diversi, mandano a un servizio di notifica brevi avvisi; quelli di “allarme” devono essere trattati prima degli altri.
4. Un programma deve avvisare un altro programma che il file di configurazione è cambiato e va riletto.
5. Un’applicazione di chat locale con un server e molti client che inviano e ricevono messaggi.
6. Uno script di shell scrive righe di testo che un programma in C, sempre in esecuzione, deve elaborare.
7. Un padre crea 4 figli che calcolano parti diverse di una somma e devono restituirgli il proprio risultato parziale.
8. Un server deve poter essere spostato in futuro su un’altra macchina della rete senza riscrivere il codice di comunicazione.

---

[Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)
