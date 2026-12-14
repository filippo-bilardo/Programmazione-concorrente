# Capitolo 4 – Memoria condivisa e semafori

> [← Le FIFO](03-fifo.md) · [Indice](README.md) · [Code di messaggi e socket locali →](05-code_di_messaggi_e_socket.md)

## Obiettivi

- Condividere memoria tra padre e figlio con `mmap()` e tra processi qualsiasi con `shm_open()`.
- Riconoscere la **race condition** tra processi che accedono alla stessa memoria.
- Usare i **semafori POSIX**, con nome e senza nome, per la mutua esclusione e la sincronizzazione.
- Risolvere il problema **produttore-consumatore** tra processi con un buffer circolare in memoria condivisa.
- Conoscere gli strumenti per vedere e ripulire gli oggetti IPC (`/dev/shm`, `ipcs`, `ipcrm`).

---

## 4.1 L’idea: la stessa memoria fisica per più processi

Pipe e FIFO **copiano** i dati: dal mittente al kernel e dal kernel al destinatario. Con la **memoria condivisa** il kernel fa una cosa diversa: mappa le **stesse pagine di memoria fisica** nello spazio di indirizzamento di più processi. Quello che un processo scrive, gli altri lo vedono subito, senza system call e senza copie.

```
  Processo A                                    Processo B
 ┌───────────────┐                             ┌───────────────┐
 │ codice, dati  │                             │ codice, dati  │
 │ ...           │      ┌─────────────────┐    │ ...           │
 │ zona mappata ─┼────> │ pagine di RAM   │ <──┼─ zona mappata │
 └───────────────┘      │ condivise       │    └───────────────┘
                        └─────────────────┘
```

È il meccanismo **più veloce** (lo misureremo nel capitolo 5), ma ha un prezzo: il kernel **non sincronizza** niente. Non c’è un `read()` che aspetta i dati, né un EOF. Se due processi scrivono nello stesso momento, si ha una race condition, esattamente come con i thread del modulo 10. Per questo la memoria condivisa si usa quasi sempre insieme ai **semafori**.

## 4.2 `mmap()` anonima tra padre e figlio

Il modo più semplice per avere memoria condivisa tra processi parenti è `mmap()` con i flag `MAP_SHARED | MAP_ANONYMOUS`, **prima** di `fork()`:

```c
#include <sys/mman.h>

int *condivisa = mmap(NULL, sizeof(int),            /* indirizzo scelto dal kernel, dimensione */
                      PROT_READ | PROT_WRITE,       /* leggibile e scrivibile */
                      MAP_SHARED | MAP_ANONYMOUS,   /* condivisa con i figli, non legata a un file */
                      -1, 0);
if (condivisa == MAP_FAILED) { perror("mmap"); exit(1); }
*condivisa = 10;
if (fork() == 0) { *condivisa = 99; exit(0); }     /* il padre vedrà 99 */
```

Dopo `fork()` le pagine normali del processo vengono **copiate** (in realtà con il *copy-on-write*: si copiano solo quando qualcuno le modifica). Le pagine `MAP_SHARED` invece restano le **stesse** per padre e figlio.

> 💻 **Esempio 15** – [`15-mmap_anonima.c`](esempi/15-mmap_anonima.c) ([versione Python](esempi/15-mmap_anonima.py)): il figlio scrive 99 in una variabile normale e in una condivisa; il padre vede il 99 solo nella seconda.

In Python `mmap.mmap(-1, dimensione)` crea memoria anonima condivisa. Con `ctypes` si “appoggia” sopra un tipo C: `n = ctypes.c_int.from_buffer(m)`, poi si usa `n.value`.

## 4.3 La memoria condivisa POSIX

Per processi **non parenti** serve un oggetto con un **nome**, come per le FIFO. La memoria condivisa POSIX si usa in quattro passi:

```c
#include <sys/mman.h>
#include <fcntl.h>

/* 1) creare o aprire l'oggetto: restituisce un file descriptor */
int fd = shm_open("/bacheca", O_CREAT | O_RDWR, 0644);

/* 2) fissarne la dimensione (un oggetto nuovo è lungo 0 byte) */
ftruncate(fd, sizeof(struct bacheca));

/* 3) mapparlo in memoria */
struct bacheca *b = mmap(NULL, sizeof *b, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
close(fd);                               /* la mappatura resta valida */

/* 4) usarlo come una normale struct ... e alla fine */
munmap(b, sizeof *b);                    /* stacca la memoria da QUESTO processo */
shm_unlink("/bacheca");                  /* cancella l'oggetto (quando non serve più a nessuno) */
```

- Il nome comincia con `/` e non contiene altre `/`.
- Su Linux l’oggetto compare come file in **`/dev/shm`** (un file system in RAM): `ls -l /dev/shm`.
- L’oggetto **sopravvive** ai processi: resta finché qualcuno non chiama `shm_unlink()` o finché non si riavvia il sistema. È utile per passare dati a un processo che parte più tardi, ma attenzione agli avanzi.
- Con le versioni di glibc precedenti alla 2.34 si compila con `-lrt`.

> 💻 **Esempio 16** – [`16-shm_scrittore.c`](esempi/16-shm_scrittore.c) ([versione Python](esempi/16-shm_scrittore.py)) ed **Esempio 17** – [`17-shm_lettore.c`](esempi/17-shm_lettore.c) ([versione Python](esempi/17-shm_lettore.py)): lo scrittore lascia un avviso in una “bacheca” condivisa e termina; il lettore, lanciato dopo, lo legge e con `-r` cancella la bacheca.

Nella memoria condivisa vanno messi solo **dati**, mai **puntatori**: la stessa zona può essere mappata a indirizzi diversi nei vari processi, quindi un puntatore valido in un processo non ha senso nell’altro. Per questo la bacheca contiene un array `char testo[200]` e non un `char *`.

> 🐍 **In Python** su Linux `shm_open("/bacheca")` equivale ad aprire il file `/dev/shm/bacheca`: gli esempi lo aprono con `os.open()` e lo mappano con `mmap`. Il modulo `multiprocessing.shared_memory` offre la stessa funzione in modo portabile.

## 4.4 Race condition tra processi

Che cosa succede se più processi modificano gli **stessi** dati condivisi senza coordinarsi?

```c
for (long k = 0; k < 1000000; k++)
    (*contatore)++;                      /* lettura, somma, scrittura: NON atomico */
```

`(*contatore)++` sono in realtà tre operazioni: leggere il valore, sommare 1, scriverlo. Se due processi leggono lo stesso valore (per esempio 41) e scrivono entrambi 42, un incremento va perso.

> 💻 **Esempio 18** – [`18-race_tra_processi.c`](esempi/18-race_tra_processi.c) ([versione Python](esempi/18-race_tra_processi.py)): con 4 processi da un milione di incrementi ciascuno si ottiene spesso circa la metà del risultato atteso.

È la stessa race condition dei thread (modulo 10). Anche la soluzione è la stessa: rendere la sezione critica **mutuamente esclusiva**. Tra processi non si può usare `synchronized` di Java, ma il kernel offre i **semafori**.

> Il contatore dell’esempio è dichiarato `volatile` solo per impedire al compilatore di tenerlo in un registro e scriverlo in memoria una volta sola alla fine. `volatile` **non** rende atomico l’incremento.

## 4.5 I semafori POSIX

Un **semaforo** (Dijkstra, 1965) è un contatore intero non negativo gestito dal kernel, con due operazioni **atomiche**:

| Operazione | Nome classico | Che cosa fa |
| --- | --- | --- |
| `sem_wait(s)` | P, *wait*, *down* | Se il valore è > 0 lo decrementa e prosegue; se è 0 **aspetta** che diventi > 0 |
| `sem_post(s)` | V, *signal*, *up* | Incrementa il valore; se qualcuno aspettava, uno di loro viene risvegliato |

Con il valore iniziale si decide l’uso:

- **valore 1 → mutex** (semaforo binario): un solo processo alla volta supera `sem_wait()`; la sezione critica sta tra `sem_wait()` e `sem_post()`;
- **valore N → contatore di risorse**: al massimo N processi insieme (N posti in un parcheggio, N posizioni libere in un buffer);
- **valore 0 → segnalazione**: un processo aspetta con `sem_wait()` finché un altro non fa `sem_post()` per avvisarlo che un evento è avvenuto.

Sono gli stessi semafori di FreeRTOS del modulo 1 (`xSemaphoreTake` / `xSemaphoreGive`) e di `java.util.concurrent.Semaphore` (modulo 11).

### Semafori con nome

Come la memoria condivisa, un semaforo con nome si apre con un nome che tutti i processi conoscono:

```c
#include <semaphore.h>

sem_t *mutex = sem_open("/tpsit_mutex", O_CREAT, 0600, 1);   /* valore iniziale 1 */
if (mutex == SEM_FAILED) { perror("sem_open"); exit(1); }

sem_wait(mutex);          /* ---- inizio sezione critica */
(*contatore)++;
sem_post(mutex);          /* ---- fine sezione critica */

sem_close(mutex);         /* chiude il semaforo per questo processo */
sem_unlink("/tpsit_mutex");   /* lo cancella (lo fa uno solo, alla fine) */
```

Su Linux compare in `/dev/shm` come `sem.tpsit_mutex`. Si compila con `-pthread`.

> 💻 **Esempio 19** – [`19-semaforo_con_nome.c`](esempi/19-semaforo_con_nome.c) ([versione Python](esempi/19-semaforo_con_nome.py)): l’esempio 18 corretto, il risultato è sempre esatto.

Nell’esempio ogni processo entra nella sezione critica una volta ogni 1000 incrementi. Entrare e uscire a ogni incremento è corretto ma molto più lento, perché ogni `sem_wait()`/`sem_post()` contesa costa una system call. È lo stesso compromesso sulla **granularità** dei lock visto con i thread.

### Semafori senza nome

Un semaforo **senza nome** è una variabile di tipo `sem_t` che si mette **dentro la memoria condivisa** e si inizializza con `sem_init()`:

```c
struct buffer {
    int   dati[5];
    int   in, out;
    sem_t vuoti, pieni, mutex;            /* i semafori stanno nella memoria condivisa */
};
sem_init(&b->mutex, 1, 1);                /* 1 = condiviso tra PROCESSI (0 = solo tra thread) */
...
sem_destroy(&b->mutex);
```

Il secondo argomento di `sem_init()` è fondamentale: con 0 il semaforo funziona solo tra i thread di un processo; con 1 funziona tra processi, **a condizione** che stia in memoria condivisa.

> 🐍 **In Python** la libreria standard offre `multiprocessing.Semaphore` e `multiprocessing.Lock`: sono semafori POSIX senza nome, che un processo figlio eredita con `fork()`. I semafori con nome non ci sono: l’esempio 19 chiama `sem_open()` della libreria C con `ctypes` (fuori dalla libreria standard esiste il pacchetto `posix_ipc`).

## 4.6 Produttore-consumatore tra processi

Il problema del **produttore-consumatore** (o del buffer limitato) l’abbiamo già risolto con i thread e `wait()`/`notify()` nel modulo 10. Tra processi la soluzione classica usa un buffer circolare in memoria condivisa e **tre semafori**:

| Semaforo | Valore iniziale | Significato |
| --- | --- | --- |
| `vuoti` | N (dimensione del buffer) | Posizioni libere: il produttore aspetta se è 0 |
| `pieni` | 0 | Posizioni occupate: il consumatore aspetta se è 0 |
| `mutex` | 1 | Mutua esclusione sugli indici `in` e `out` |

```c
void inserisci(struct buffer *b, int x) {        int preleva(struct buffer *b) {
    sem_wait(&b->vuoti);                             sem_wait(&b->pieni);
    sem_wait(&b->mutex);                             sem_wait(&b->mutex);
    b->dati[b->in] = x;                              int x = b->dati[b->out];
    b->in = (b->in + 1) % N;                         b->out = (b->out + 1) % N;
    sem_post(&b->mutex);                             sem_post(&b->mutex);
    sem_post(&b->pieni);                             sem_post(&b->vuoti);
}                                                    return x;
                                                 }
```

```
             in                     out
             ▼                       ▼
   ┌────┬────┬────┬────┬────┐
   │ 7  │    │    │ 5  │ 6  │      buffer circolare di 5 posizioni:
   └────┴────┴────┴────┴────┘      vuoti = 2, pieni = 3
```

L’**ordine** dei `sem_wait()` è essenziale. Se il produttore facesse prima `sem_wait(&mutex)` e poi `sem_wait(&vuoti)` con il buffer pieno, resterebbe bloccato **tenendo il mutex**. Il consumatore non potrebbe più prelevare e si avrebbe un deadlock.

> 💻 **Esempio 20** – [`20-produttore_consumatore_shm.c`](esempi/20-produttore_consumatore_shm.c) ([versione Python](esempi/20-produttore_consumatore_shm.py)): un produttore veloce e due consumatori lenti; il buffer si riempie e il produttore aspetta. Per terminare, il produttore inserisce un valore speciale (`-1`) per ogni consumatore.

## 4.7 Cenni a System V e strumenti

Prima di POSIX, UNIX System V aveva introdotto i propri IPC, ancora diffusi nei programmi esistenti:

| | POSIX (questo modulo) | System V |
| --- | --- | --- |
| Memoria condivisa | `shm_open`, `mmap`, `shm_unlink` | `shmget`, `shmat`, `shmdt`, `shmctl` |
| Semafori | `sem_open`, `sem_wait`, `sem_post` | `semget`, `semop`, `semctl` (insiemi di semafori) |
| Code di messaggi | `mq_open`, `mq_send`, `mq_receive` | `msgget`, `msgsnd`, `msgrcv` |
| Identificazione | Un nome (`/nome`) | Una chiave numerica, spesso creata con `ftok()` |
| Dove si vedono | `/dev/shm`, `/dev/mqueue` | `ipcs` (e si cancellano con `ipcrm`) |

Le interfacce POSIX sono più semplici e coerenti con i file descriptor; per i programmi nuovi si preferiscono.

Per controllare che cosa resta nel sistema dopo le prove:

```bash
ls -l /dev/shm          # memorie condivise POSIX e semafori con nome (sem.*)
ipcs                    # oggetti System V
rm /dev/shm/tpsit_*     # cancellare gli avanzi POSIX (equivale a shm_unlink)
```

---

## Best practice

- Crea la memoria condivisa anonima **prima** di `fork()`; quella con nome va aperta da ogni processo con lo **stesso nome** e la **stessa dimensione**.
- Metti nella memoria condivisa solo dati “piatti” (numeri, array, `struct` senza puntatori).
- Proteggi **ogni** accesso ai dati condivisi modificabili con un semaforo; tieni le sezioni critiche brevi.
- Nel produttore-consumatore fai **prima** il `sem_wait()` sulla risorsa (`vuoti` o `pieni`) e **poi** quello sul `mutex`.
- Inizializza i semafori senza nome con `pshared = 1` e solo **una volta**, prima di creare i processi.
- Decidi chi fa `shm_unlink()` e `sem_unlink()` (di solito chi ha creato l’oggetto), e cancella anche gli avanzi di esecuzioni precedenti all’avvio.

## Errori frequenti

- Pensare che una variabile globale normale sia condivisa dopo `fork()`.
- Dimenticare `ftruncate()`: l’oggetto è lungo 0 byte e l’accesso alla memoria mappata causa `SIGBUS`.
- Mettere un puntatore (per esempio `char *nome`) nella memoria condivisa.
- Usare `sem_init(&s, 0, 1)` tra processi: con `pshared = 0` il semaforo non funziona tra processi.
- Invertire l’ordine dei `sem_wait()` nel produttore-consumatore: deadlock con il buffer pieno o vuoto.
- Dimenticare un `sem_post()` su un percorso di uscita (per esempio dopo un errore): gli altri processi restano bloccati per sempre.
- Lasciare in `/dev/shm` semafori con valore sbagliato da un’esecuzione interrotta: alla volta successiva `sem_open()` senza `O_EXCL` riapre il vecchio semaforo con il vecchio valore.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 09 | [Contatore condiviso](esercizi/02-intermedio.md#esercizio-09--contatore-condiviso) | ★★ intermedio |
| 10 | [Produttori e consumatori tra processi](esercizi/03-avanzato.md#esercizio-10--produttori-e-consumatori-tra-processi) | ★★★ avanzato |

---

## Domande di verifica

1. Perché la memoria condivisa è più veloce di una pipe? Che cosa non fa il kernel, che invece fa per le pipe?
2. Che differenza c’è tra `mmap(MAP_SHARED | MAP_ANONYMOUS)` e `shm_open()` + `mmap()`? Quando si usa l’una e quando l’altra?
3. A che cosa serve `ftruncate()` dopo `shm_open()`?
4. Perché nella memoria condivisa non si devono mettere puntatori?
5. Che cosa fanno `sem_wait()` e `sem_post()`? Che cosa si ottiene con valore iniziale 1, N e 0?
6. Che cosa indica il secondo argomento di `sem_init()`? Dove deve stare un semaforo senza nome usato tra processi?
7. Nel produttore-consumatore con tre semafori, che cosa succede se il produttore fa `sem_wait(&mutex)` prima di `sem_wait(&vuoti)`?
8. Un programma che usa `shm_open()` viene interrotto con Ctrl+C. Che cosa resta nel sistema? Come lo vedi e come lo cancelli?

<details>
<summary>Risposte</summary>

1. Perché i dati non vengono copiati: i processi leggono e scrivono le stesse pagine di memoria fisica, senza system call. Il kernel però non sincronizza: niente attesa dei dati, niente EOF, niente mutua esclusione.
2. La prima crea una zona senza nome, che si condivide solo con i figli creati dopo; la seconda crea un oggetto con nome, che possono aprire processi qualsiasi e che sopravvive ai processi. La prima per padre e figli, la seconda per programmi indipendenti.
3. A stabilire la dimensione dell’oggetto, che appena creato è lungo 0 byte.
4. Perché la memoria condivisa può essere mappata a indirizzi diversi in ogni processo, e un puntatore punta comunque nella memoria privata di chi l’ha creato.
5. `sem_wait()` decrementa il valore se è positivo, altrimenti aspetta; `sem_post()` lo incrementa e sveglia chi aspetta. Con 1 si ottiene un mutex, con N un contatore di risorse (al massimo N insieme), con 0 un meccanismo di segnalazione di un evento.
6. Se il semaforo è condiviso tra processi (1) o solo tra i thread dello stesso processo (0). Deve stare in memoria condivisa tra i processi.
7. Con il buffer pieno il produttore si blocca su `vuoti` tenendo il mutex; il consumatore si blocca su `mutex` e non può liberare posizioni: deadlock.
8. Restano gli oggetti con nome: la memoria condivisa (e gli eventuali semafori con nome) in `/dev/shm`. Si vedono con `ls -l /dev/shm` e si cancellano con `rm /dev/shm/nome` o con `shm_unlink()` e `sem_unlink()`.

</details>

---

[← Le FIFO](03-fifo.md) · [Indice](README.md) · [Code di messaggi e socket locali →](05-code_di_messaggi_e_socket.md)
