# Capitolo 5 – Code di messaggi e socket locali

> [← Memoria condivisa e semafori](04-memoria_condivisa_e_semafori.md) · [Indice](README.md) · [Modulo 8 – I thread in Java →](../C.01-i_thread_java/README.md)

## Obiettivi

- Scambiare **messaggi** con priorità usando le code di messaggi POSIX.
- Creare un canale bidirezionale tra padre e figlio con `socketpair()`.
- Scrivere un server e un client con i **socket di dominio UNIX**, servendo più client con `fork()`.
- Confrontare tutti i meccanismi IPC del modulo per velocità, semplicità e campo d’uso.

---

## 5.1 Le code di messaggi POSIX

Pipe e FIFO trasportano un **flusso di byte**: chi legge deve ricostruire i messaggi. Una **coda di messaggi** invece conserva **messaggi interi**, ciascuno con una **priorità**:

- `mq_send()` deposita un messaggio intero nella coda;
- `mq_receive()` restituisce **un** messaggio intero: sempre quello di **priorità più alta**, e tra quelli con la stessa priorità il più vecchio;
- i messaggi restano nella coda anche se nessun processo la tiene aperta, finché qualcuno non li riceve o non cancella la coda.

```
  mittenti                 coda "/tpsit_coda" (nel kernel)               destinatario
                ┌──────────────────────────────────────────────────┐
  mq_send ────> │ [9] IL GATTO HA FAME  [5] studiare  [5] esercizi │ ────> mq_receive
                │ [1] piatti            [1] camera                 │       (prima il 9)
                └──────────────────────────────────────────────────┘
```

```c
#include <mqueue.h>

struct mq_attr attr = {0};
attr.mq_maxmsg  = 10;                  /* messaggi al massimo nella coda */
attr.mq_msgsize = 256;                 /* byte al massimo per messaggio */

mqd_t coda = mq_open("/tpsit_coda", O_CREAT | O_WRONLY, 0644, &attr);
mq_send(coda, "ciao", 5, 3);           /* testo, lunghezza, priorità */
mq_close(coda);
```

```c
mqd_t coda = mq_open("/tpsit_coda", O_RDONLY);
char buffer[256];                       /* almeno mq_msgsize byte, altrimenti EMSGSIZE */
unsigned priorita;
ssize_t n = mq_receive(coda, buffer, sizeof buffer, &priorita);
mq_close(coda);
mq_unlink("/tpsit_coda");               /* cancella la coda */
```

Come per le pipe, il kernel sincronizza da solo: `mq_receive()` **aspetta** se la coda è vuota e `mq_send()` **aspetta** se la coda è piena (`mq_maxmsg` messaggi). Con `O_NONBLOCK` restituiscono invece l’errore `EAGAIN`. Con `mq_timedreceive()` e `mq_timedsend()` si può aspettare al massimo fino a un certo istante.

Su Linux le code compaiono in **`/dev/mqueue`**, dove `cat /dev/mqueue/tpsit_coda` mostra quanti byte contiene. Un utente normale può avere code di al massimo 10 messaggi da 8 KiB ciascuno (`/proc/sys/fs/mqueue/msg_max` e `msgsize_max`).

> 💻 **Esempio 21** – [`21-mq_invia.c`](esempi/21-mq_invia.c) ([versione Python](esempi/21-mq_invia.py)) ed **Esempio 22** – [`22-mq_ricevi.c`](esempi/22-mq_ricevi.c) ([versione Python](esempi/22-mq_ricevi.py)). L’invio deposita 5 messaggi e termina; la ricezione, lanciata dopo, li estrae in ordine di priorità: prima `IL GATTO HA FAME` (9), poi i due con priorità 5, infine quelli con priorità 1.

> 🐍 **In Python** la libreria standard non offre le code POSIX: gli esempi 21 e 22 chiamano le funzioni C con `ctypes`. Per far comunicare processi Python tra loro si usa di solito `multiprocessing.Queue`, che però è costruita su una pipe e non ha priorità.

Le code di **System V** (`msgget`, `msgsnd`, `msgrcv`) hanno al posto della priorità un **tipo** numerico: il destinatario può chiedere il primo messaggio di un certo tipo. Si vedono con `ipcs -q`.

## 5.2 `socketpair()`: un canale nei due sensi

Nel capitolo 2 per un dialogo tra padre e figlio servivano **due** pipe. `socketpair()` crea invece una coppia di **socket** già collegati tra loro, e ciascuno si usa sia per scrivere sia per leggere:

```c
#include <sys/socket.h>

int sv[2];
socketpair(AF_UNIX, SOCK_STREAM, 0, sv);   /* sv[0] e sv[1] sono collegati */
if (fork() == 0) {
    close(sv[0]);
    /* il figlio legge e scrive su sv[1] */
} else {
    close(sv[1]);
    /* il padre legge e scrive su sv[0] */
}
```

```
   Padre  sv[0] <═════════════════════> sv[1]  Figlio      un solo canale, due sensi
```

Valgono le stesse regole di EOF delle pipe: quando un’estremità è chiusa, `read()` sull’altra restituisce 0. Con `SOCK_DGRAM` o `SOCK_SEQPACKET` al posto di `SOCK_STREAM` il socket conserva anche i **confini dei messaggi**.

> 💻 **Esempio 23** – [`23-socketpair.c`](esempi/23-socketpair.c) ([versione Python](esempi/23-socketpair.py)): il padre manda parole, il figlio le rimanda rovesciate sullo stesso canale.

In Python: `a, b = socket.socketpair()`.

## 5.3 I socket di dominio UNIX

Un **socket** è un’estremità di comunicazione che si usa con le stesse funzioni sia in locale sia in rete. I socket del **dominio UNIX** (`AF_UNIX`) collegano processi della **stessa macchina**, e il loro indirizzo è un **percorso nel file system**. Quelli del dominio Internet (`AF_INET`), che vedrete nel corso di reti, collegano macchine diverse con un indirizzo IP e una porta. Le funzioni sono le stesse: chi impara i socket UNIX sa già usare quelli di rete.

Lo schema client-server con i socket:

```
        SERVER                                       CLIENT
  socket(AF_UNIX, SOCK_STREAM)                 socket(AF_UNIX, SOCK_STREAM)
  bind("/tmp/tpsit_socket")
  listen(5)
  accept()  <───── connessione ───────────────  connect("/tmp/tpsit_socket")
     │ restituisce un NUOVO socket
     ▼    per parlare con quel client
  read()/write()  <══════ dialogo ═════════>  write()/read()
  close()                                      close()
```

| Funzione | Chi | Che cosa fa |
| --- | --- | --- |
| `socket()` | Entrambi | Crea il socket e restituisce un file descriptor |
| `bind()` | Server | Gli assegna l’indirizzo (crea il file del socket) |
| `listen()` | Server | Lo mette in ascolto; il numero è la lunghezza della coda delle connessioni in attesa |
| `accept()` | Server | Aspetta un client e restituisce un **nuovo** socket dedicato a lui |
| `connect()` | Client | Si collega al server |
| `read()`/`write()` (o `recv()`/`send()`) | Entrambi | Dialogo nei due sensi |

L’indirizzo si scrive in una `struct sockaddr_un`:

```c
#include <sys/un.h>

struct sockaddr_un ind;
memset(&ind, 0, sizeof ind);
ind.sun_family = AF_UNIX;
strncpy(ind.sun_path, "/tmp/tpsit_socket", sizeof ind.sun_path - 1);
unlink(ind.sun_path);                     /* bind() fallisce se il file esiste già */
bind(server, (struct sockaddr *) &ind, sizeof ind);
```

Per servire **più client insieme**, il server crea un **processo figlio per ogni connessione**, proprio con la `fork()` del modulo 3:

```c
for (;;) {
    int client = accept(server, NULL, NULL);
    if (fork() == 0) {           /* figlio: parla con questo client */
        close(server);
        servi(client);
        _exit(0);
    }
    close(client);               /* padre: torna ad aspettare il prossimo */
}
```

Il padre ignora `SIGCHLD` (`signal(SIGCHLD, SIG_IGN)`), così i figli terminati non restano **zombie** (modulo 6). È lo stesso schema dei server di rete tradizionali. Nel modulo 8 vedremo che si può fare lo stesso con un **thread** per client, più leggero di un processo.

> 💻 **Esempio 24** – [`24-unix_socket_server.c`](esempi/24-unix_socket_server.c) ([versione Python](esempi/24-unix_socket_server.py)) ed **Esempio 25** – [`25-unix_socket_client.c`](esempi/25-unix_socket_client.c) ([versione Python](esempi/25-unix_socket_client.py)). Il server rimanda ogni messaggio in maiuscolo; avvia più client insieme e osserva i figli del server che li servono in parallelo.

I socket UNIX sono usati ovunque in Linux: il server grafico, `systemd`, Docker (`/var/run/docker.sock`), i database come PostgreSQL e MySQL quando client e server sono sulla stessa macchina. Si vedono con `ss -x` (o `netstat -x`).

## 5.4 Confronto dei meccanismi

| Meccanismo | Chi comunica | Dati | Direzione | Sincronizzazione | Velocità |
| --- | --- | --- | --- | --- | --- |
| Pipe | Parenti | Flusso di byte | Una | Automatica (attesa, EOF) | Buona |
| FIFO | Qualsiasi, con il nome | Flusso di byte | Una | Automatica | Buona |
| Memoria condivisa | Parenti (`mmap`) o qualsiasi (`shm_open`) | Qualsiasi struttura | – | **Manuale** (semafori) | **La più alta** |
| Coda di messaggi | Qualsiasi, con il nome | Messaggi con priorità | Una per coda | Automatica | Buona, messaggi piccoli |
| Socket UNIX | Parenti (`socketpair`) o qualsiasi | Flusso o messaggi | **Due** | Automatica | Buona |
| Segnali | Qualsiasi (stesso utente) | Solo il numero del segnale | Una | – | – |

Per avere un’idea concreta delle differenze di velocità, l’esempio 26 trasferisce la stessa quantità di dati con ogni meccanismo:

> 💻 **Esempio 26** – [`26-confronto_prestazioni.c`](esempi/26-confronto_prestazioni.c) ([versione Python](esempi/26-confronto_prestazioni.py)).

Un risultato tipico (256 MB, su un computer a due core):

```
Meccanismo                  Tempo       Velocità  Controllo
pipe                      0.115 s       2235 MB/s  ok
FIFO                      0.097 s       2643 MB/s  ok
socket UNIX               0.048 s       5384 MB/s  ok
coda di messaggi          0.077 s       3337 MB/s  ok
memoria condivisa         0.016 s      15556 MB/s  ok
```

I numeri cambiano molto da una macchina all’altra, ma l’ordine resta: la **memoria condivisa** è nettamente la più veloce, perché i dati non passano dal kernel; pipe, FIFO, code e socket si somigliano, perché copiano tutti due volte i dati. In molti programmi però la velocità non è il criterio principale. Contano di più la semplicità e la sicurezza: una pipe o un socket non possono avere race condition sui dati, la memoria condivisa sì.

**Come scegliere**, riassumendo:

- comando che produce dati per un altro comando → **pipe**;
- programmi indipendenti, flusso semplice in un senso → **FIFO**;
- messaggi separati, magari con urgenze diverse, tra programmi indipendenti → **coda di messaggi**;
- client e server che dialogano, in previsione anche in rete → **socket**;
- grandi quantità di dati condivisi, letti e scritti spesso → **memoria condivisa + semafori**.

---

## Best practice

- Dimensiona il buffer di `mq_receive()` con `mq_getattr()` (almeno `mq_msgsize` byte).
- Usa le priorità delle code solo quando servono davvero: con molti messaggi urgenti, quelli a bassa priorità possono non essere mai ricevuti (*starvation*).
- Nel server a socket fai `unlink()` del percorso prima di `bind()` e alla fine; ignora `SIGPIPE` e `SIGCHLD`.
- Nel processo figlio del server chiudi il socket di ascolto; nel padre chiudi il socket del client.
- Con `SOCK_STREAM` ricorda che, come nelle pipe, i confini dei messaggi non sono garantiti: definisci un protocollo (righe terminate da `\n`, lunghezza in testa).
- Scegli il meccanismo per **semplicità** prima che per velocità, e misura prima di ottimizzare.

## Errori frequenti

- Passare a `mq_receive()` un buffer più piccolo di `mq_msgsize`: fallisce con `EMSGSIZE`.
- Chiedere a `mq_open()` attributi oltre i limiti di sistema (più di 10 messaggi o 8 KiB per un utente normale): fallisce con `EINVAL`.
- Dimenticare `mq_unlink()`: i vecchi messaggi restano in coda e vengono ricevuti alla prova successiva.
- Usare `bind()` su un percorso che esiste ancora da un’esecuzione precedente: `EADDRINUSE`.
- Parlare con il client usando il socket di ascolto invece del socket restituito da `accept()`.
- Non raccogliere i figli del server: si accumulano processi zombie.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 11 | [Coda di stampa](esercizi/02-intermedio.md#esercizio-11--coda-di-stampa) | ★★ intermedio |
| 12 | [Quale meccanismo scegliere?](esercizi/01-base.md#esercizio-12--quale-meccanismo-scegliere) | ★ base |
| 13 | [Misurare la latenza](esercizi/03-avanzato.md#esercizio-13--misurare-la-latenza) | ★★★ avanzato |

---

## Domande di verifica

1. Qual è la differenza fondamentale tra una coda di messaggi e una pipe? In quale ordine `mq_receive()` restituisce i messaggi?
2. Che cosa succede ai messaggi di una coda se il processo che li ha inviati termina?
3. Che cosa fa `mq_receive()` se la coda è vuota? E `mq_send()` se è piena?
4. Che vantaggio ha `socketpair()` rispetto a due pipe?
5. Elenca in ordine le chiamate di un server a socket UNIX e di un client. Che cosa restituisce `accept()`?
6. Perché il server dell’esempio 24 crea un figlio per ogni client? Perché ignora `SIGCHLD`?
7. Perché la memoria condivisa è il meccanismo più veloce? Quale prezzo si paga?
8. Due programmi indipendenti devono scambiarsi brevi comandi con urgenze diverse. Quale meccanismo scegli? E per passare l’output di un comando a un altro?

<details>
<summary>Risposte</summary>

1. La coda conserva messaggi interi e separati, con una priorità; la pipe un flusso di byte senza confini. I messaggi escono in ordine di priorità decrescente e, a parità di priorità, in ordine di arrivo.
2. Restano nella coda: la coda esiste nel kernel finché non viene cancellata con `mq_unlink()` (o fino al riavvio), anche se nessuno la tiene aperta.
3. `mq_receive()` aspetta che arrivi un messaggio; `mq_send()` aspetta che si liberi un posto. Con `O_NONBLOCK` entrambe falliscono con `EAGAIN`.
4. Un solo canale per i due sensi: un descriptor per parte invece di quattro, meno `close()` da ricordare e meno occasioni di errore.
5. Server: `socket`, `bind`, `listen`, poi in ciclo `accept`, `read`/`write`, `close`. Client: `socket`, `connect`, `write`/`read`, `close`. `accept()` restituisce un nuovo socket collegato a quel client; il socket di ascolto resta disponibile per altri client.
6. Per servire più client contemporaneamente: mentre un figlio dialoga con un client, il padre torna subito ad `accept()`. Ignorando `SIGCHLD` i figli terminati vengono eliminati dal kernel senza diventare zombie.
7. Perché i dati non vengono copiati dal kernel: i processi accedono direttamente alle stesse pagine. Il prezzo è la sincronizzazione manuale con i semafori, e il rischio di race condition.
8. Una coda di messaggi, per i messaggi separati e le priorità. Per l’output di un comando, una pipe.

</details>

---

## Conclusione del modulo

In questo modulo hai visto come processi con memorie separate possono collaborare grazie al kernel:

- con **pipe** e **FIFO**, che trasportano flussi di byte e sincronizzano da sole lettori e scrittori;
- con la **memoria condivisa**, velocissima ma da proteggere con i **semafori**;
- con le **code di messaggi** e i **socket**, che trasportano messaggi e permettono lo schema client-server.

Il progetto di fine modulo, la [mini shell](esercizi/03-avanzato.md#progetto-di-fine-modulo-la-mini-shell), mette insieme `fork()`, `exec()`, `wait()`, `pipe()` e `dup2()`.

Nel [modulo 8](../C.01-i_thread_java/README.md) passiamo ai **thread**. Condividono già la memoria del processo, quindi per comunicare non serve IPC. I problemi visti qui però si ripresentano tutti: race condition, mutua esclusione, produttore-consumatore, deadlock.

---

[← Memoria condivisa e semafori](04-memoria_condivisa_e_semafori.md) · [Indice](README.md) · [Modulo 8 – I thread in Java →](../C.01-i_thread_java/README.md)
