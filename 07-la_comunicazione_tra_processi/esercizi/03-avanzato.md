# Modulo 7 – Esercizi di livello avanzato ★★★

> [← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)

Esercizi di progettazione e di misura, e il progetto di fine modulo. Ognuno richiede da una a due ore; il progetto è pensato anche per un lavoro di gruppo.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 10 | [Produttori e consumatori tra processi](#esercizio-10--produttori-e-consumatori-tra-processi) | 4 | Codice e misure |
| 13 | [Misurare la latenza](#esercizio-13--misurare-la-latenza) | 5 | Codice e misure |
| – | [Progetto di fine modulo: la mini shell](#progetto-di-fine-modulo-la-mini-shell) | 1–3 | Progetto |

**Come consegnare**: i file sorgente, compilabili senza avvisi con `gcc -Wall -Wextra`, e una breve relazione (una o due pagine) con le scelte di progetto, le tabelle delle misure e le risposte alle domande.


> 🔒 Le soluzioni (programmi C e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 10 – Produttori e consumatori tra processi

**Capitolo 4** · Codice e misure · *Concetti: buffer circolare condiviso, tre semafori, terminazione, verifica*

Estendi l’esempio 20 a **P produttori** e **C consumatori**, tutti processi, e **verifica** che nessun elemento vada perso o venga consumato due volte.

1. Il programma si usa così: `./10-produttori_consumatori P C N DIM`, dove ogni produttore produce N elementi e il buffer ha DIM posizioni.
2. Ogni elemento identifica chi l’ha prodotto:

   ```c
   struct elemento { int produttore; int numero; };   /* numero da 0 a N-1 */
   ```

3. La memoria condivisa contiene il buffer, gli indici, i tre semafori **senza nome** e una tabella di verifica:

   ```c
   struct condivisa {
       struct elemento buffer[DIM_MAX];
       int   in, out, dim;
       sem_t vuoti, pieni, mutex;
       int   consumato[P_MAX][N_MAX];   /* quante volte è stato consumato ogni elemento */
       long  per_consumatore[C_MAX];    /* quanti elementi ha consumato ciascun consumatore */
   };
   ```

4. **Terminazione**: il padre aspetta la fine di **tutti i produttori**, poi inserisce C “pillole avvelenate” (`produttore = -1`), una per consumatore, e aspetta i consumatori.
5. Alla fine il padre controlla che **ogni** elemento sia stato consumato **esattamente una volta** e stampa quanti elementi ha consumato ciascun consumatore.
6. **Misure**: con P = 3, C = 3, N = 100.000, misura il tempo totale con DIM = 1, 4, 16, 64, 256.

Output possibile:

```
3 produttori, 3 consumatori, 100000 elementi ciascuno, buffer di 16 posizioni
Consumatore 0: 101234 elementi
Consumatore 1:  99011 elementi
Consumatore 2:  99755 elementi
Verifica: 300000 elementi consumati esattamente una volta. Nessun errore.
Tempo: 0.742 s
```

**Domande**:

1. Perché le pillole avvelenate si inseriscono solo dopo la fine di **tutti** i produttori? Che cosa succederebbe se ogni produttore ne inserisse una alla fine?
2. Come cambia il tempo al crescere di DIM? Perché oltre una certa dimensione non migliora più?
3. Togli il `mutex` (lasciando `vuoti` e `pieni`): la verifica trova errori? Con un solo produttore e un solo consumatore il `mutex` serve?
4. La tabella `consumato` è aggiornata da più consumatori: serve proteggerla? Perché?

---

## Esercizio 13 – Misurare la latenza

**Capitolo 5** · Codice e misure · *Concetti: latenza e throughput, ping-pong, costo del risveglio*

L’esempio 26 misura il **throughput**: quanti MB al secondo passano da un processo all’altro. Spesso però conta la **latenza**: quanto tempo impiega un messaggio **piccolo** ad andare e tornare. Per misurarla si usa il **ping-pong**: il padre manda un messaggio di 8 byte, il figlio risponde subito, e così via per R volte. La latenza media di un “giro” è `tempo totale / R`.

Realizza il ping-pong con quattro meccanismi:

| Meccanismo | Andata | Ritorno |
| --- | --- | --- |
| Pipe | pipe 1 | pipe 2 |
| Socket | `socketpair()`, stesso canale | stesso canale |
| Code di messaggi | coda `/ping` | coda `/pong` |
| Memoria condivisa | un `long` in memoria condivisa + semaforo `ping` | stesso `long` + semaforo `pong` |

```c
/* memoria condivisa: il padre */
for (long i = 0; i < R; i++) {
    m->valore = i;
    sem_post(&m->ping);          /* "tocca a te" */
    sem_wait(&m->pong);          /* aspetta la risposta */
    if (m->valore != i + 1) errore("risposta sbagliata");
}
```

1. Usa R = 100.000 giri e stampa per ogni meccanismo il tempo totale e la latenza media in **microsecondi**.
2. Ripeti le misure con i due processi **legati allo stesso core** e poi a **core diversi** (comando `taskset -c 0 ./13-latenza` oppure, nel programma, `sched_setaffinity()`).
3. **Bonus**: aggiungi una quinta versione con memoria condivisa **senza semafori**, in cui il figlio aspetta controllando in continuazione una variabile (*attesa attiva*, con `__atomic_load_n`). Come cambia la latenza? Quanto processore consuma?

Riempi la tabella:

| Meccanismo | Latenza (stesso core) | Latenza (core diversi) |
| --- | --- | --- |
| Pipe | | |
| Socket | | |
| Code di messaggi | | |
| Memoria condivisa + semafori | | |
| Memoria condivisa, attesa attiva (bonus) | | |

**Domande**:

1. Perché nell’esempio 26 la memoria condivisa era molto più veloce degli altri meccanismi, mentre qui la differenza è piccola?
2. Perché con l’attesa attiva la latenza è bassissima su core diversi ma pessima sullo stesso core?
3. Quale meccanismo sceglieresti per un’applicazione che manda pochi messaggi piccoli? E per una che trasferisce video?

---

## Progetto di fine modulo: la mini shell

**Capitoli 1–3** · Progetto · *Concetti: `fork()`, `exec()`, `wait()`, `pipe()`, `dup2()`, segnali*

Realizza **`minish`**, un interprete di comandi semplificato, come la shell che usi tutti i giorni. È il progetto che riassume tutto ciò che hai visto sui processi: ogni comando è un processo figlio, le ridirezioni sono `dup2()`, le pipeline sono pipe.

### Requisiti di base

1. **Prompt e lettura**: il programma mostra il prompt `minish> `, legge una riga con `fgets()` e termina con `exit` o Ctrl+D.
2. **Comandi con argomenti**: divide la riga in parole separate da spazi (`strtok()`), crea un figlio ed esegue il comando con `execvp()`, poi aspetta che termini. Se il comando non esiste stampa `minish: comando: comando non trovato`.
3. **Comandi interni** (eseguiti dalla shell stessa, **senza** `fork()`): `exit`, `cd cartella` (con `chdir()`) e `pwd`.
4. **Ridirezioni**: `comando < file`, `comando > file` e `comando >> file` (in aggiunta), realizzate nel figlio con `open()` + `dup2()` prima di `execvp()`.
5. **Pipeline**: `cmd1 | cmd2 | … | cmdN` con N−1 pipe, come nell’esercizio 05. La ridirezione `<` vale per il primo comando, `>` e `>>` per l’ultimo.
6. **Stato di uscita**: se l’ultimo comando termina con codice diverso da 0, o per un segnale, la shell lo segnala:

   ```
   minish> ls /cartella_inesistente
   ls: cannot access '/cartella_inesistente': No such file or directory
   [codice di uscita 2]
   minish> sleep 10
   ^C
   [terminato dal segnale 2: Interrupt]
   ```

7. **Ctrl+C**: deve interrompere il comando in esecuzione, **non** la shell. La shell ignora `SIGINT`; i figli, prima di `execvp()`, ripristinano l’azione predefinita (`signal(SIGINT, SIG_DFL)`).

### Struttura consigliata

```c
#define MAX_PAROLE  64
#define MAX_COMANDI 16

struct comando {
    char *argv[MAX_PAROLE];      /* argv[0] = nome del comando, ultimo = NULL */
};

struct linea {
    struct comando cmd[MAX_COMANDI];
    int  n;                      /* numero di comandi nella pipeline */
    char *input;                 /* file dopo "<",  oppure NULL */
    char *output;                /* file dopo ">" o ">>", oppure NULL */
    int  aggiungi;               /* 1 se ">>" */
};

int  analizza(char *riga, struct linea *l);   /* restituisce -1 se la sintassi è sbagliata */
int  esegui_interno(struct linea *l);         /* 1 se era un comando interno */
void esegui(struct linea *l);                 /* fork, pipe, dup2, execvp, wait */
```

Per semplicità i simboli `<`, `>`, `>>` e `|` devono essere separati da spazi (`ls -l > out.txt`, non `ls -l>out.txt`).

### Esempio di sessione

```
minish> pwd
/home/studente
minish> cd /etc
minish> ls | grep conf | wc -l
42
minish> sort < /etc/passwd | head -3 > primi.txt
minish> cat primi.txt
_apt:x:105:65534::/nonexistent:/usr/sbin/nologin
backup:x:34:34:backup:/var/backups:/usr/sbin/nologin
bin:x:2:2:bin:/bin:/usr/sbin/nologin
minish> comandoinesistente
minish: comandoinesistente: comando non trovato
[codice di uscita 127]
minish> exit
```

### Estensioni facoltative

- **Comandi in background** con `&` alla fine: la shell non aspetta, stampa `[1] 4242` e raccoglie i figli terminati con un gestore di `SIGCHLD` (modulo 6), stampando `[1] terminato`.
- **Ridirezione dello standard error** con `2>`.
- **Sequenze** di comandi con `;` e esecuzione condizionale con `&&` e `||`.
- **Variabili d’ambiente**: sostituzione di `$HOME`, `$USER` e simili con `getenv()`.
- **Cronologia** dei comandi con il comando interno `history`.

### Come verificare

Prepara un file `test.txt` con una serie di comandi e lancia `./minish < test.txt`: la shell legge i comandi dal file. Confronta l’output con quello di `bash < test.txt`. Per trovare i descriptor dimenticati aperti esegui `ls -l /proc/self/fd` **dentro** la mini shell: il comando deve vedere solo 0, 1, 2 e il descriptor usato da `ls` per leggere la cartella.

### Domande per la relazione

1. Perché `cd` deve essere un comando interno e non può essere eseguito da un processo figlio?
2. Perché la shell crea **tutti** i figli di una pipeline prima di aspettarli, invece di aspettare ognuno subito dopo averlo creato? Che cosa succederebbe con un comando che produce molto output?
3. Come hai fatto in modo che Ctrl+C fermi il comando ma non la shell?
4. Quanti processi crea la tua shell per eseguire `a | b | c`? E bash?

---

[← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)
