# Capitolo 4 – I semafori

*Un semaforo è un contatore di permessi: chi vuole proseguire ne prende uno, e se non ce ne sono aspetta. Con questo unico strumento, inventato da Dijkstra nel 1965, si limitano gli accessi a una risorsa, si realizza la mutua esclusione, si segnalano eventi tra thread e si risolve il problema produttore-consumatore. Il capitolo presenta la classe `Semaphore` di Java e la confronta con i lock e i monitor visti finora.*

> [← Lock espliciti e variabili atomiche](03-lock_e_variabili_atomiche.md) · [Indice](README.md) · [Modulo 12 →](../C.05-java_util_concurrent/README.md)

## Obiettivi

- Spiegare che cos’è un semaforo e che cosa fanno le operazioni P (`acquire`) e V (`release`).
- Usare la classe `java.util.concurrent.Semaphore` con lo schema `acquire()` / `try` / `finally` / `release()`.
- Limitare a N gli accessi contemporanei a una risorsa con un semaforo contatore.
- Distinguere un semaforo binario da un lock.
- Usare un semaforo che parte da 0 per segnalare un evento e imporre un ordine tra thread.
- Risolvere il problema produttore-consumatore con tre semafori.
- Scegliere tra semafori, lock e monitor.

---

## Introduzione

Nei capitoli precedenti abbiamo protetto le sezioni critiche con `synchronized` e `ReentrantLock`, e abbiamo fatto aspettare i thread con `wait()`/`notify()` e con le `Condition`. Sono strumenti pensati per **un** thread alla volta: il lock ha un proprietario, e solo lui può rilasciarlo.

Molti problemi reali, però, non chiedono “uno alla volta” ma “**al massimo N** alla volta”: tre PC in un laboratorio, dieci connessioni a un database, quattro casse in un supermercato. Altri chiedono di **segnalare** che qualcosa è successo: “il dato è pronto”, “ho finito, tocca a te”. Per entrambi i casi esiste uno strumento più antico e più generale del lock: il **semaforo**. Lo abbiamo già incontrato con FreeRTOS nel [modulo A.06](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) e tra processi Linux nel [modulo B.06](../B.06-la_comunicazione_tra_processi/04-memoria_condivisa_e_semafori.md): ora lo usiamo con i thread Java.

## 4.1 Che cos’è un semaforo

Un semaforo è una variabile intera **non negativa**, il numero di **permessi**, su cui si possono fare solo due operazioni atomiche, introdotte da Edsger Dijkstra nel 1965:

| Operazione | Nome originale | In Java | Effetto |
| --- | --- | --- | --- |
| **P** | *proberen*, “provare” | `acquire()` | Se i permessi sono più di 0 ne prende uno e prosegue; altrimenti **aspetta** finché qualcuno ne restituisce uno |
| **V** | *verhogen*, “incrementare” | `release()` | Restituisce un permesso; se qualcuno aspetta, uno dei thread in attesa può proseguire |

Un’analogia utile è il **parcheggio con il tabellone dei posti liberi**: chi entra fa scendere il numero di uno (P), chi esce lo fa salire (V); quando il tabellone segna 0 le auto aspettano alla sbarra.

```
permessi:   3        2        1        0        0           1        0
            │ acquire │ acquire │ acquire │ acquire  │ release  │
            ▼   (A)   ▼   (B)   ▼   (C)   ▼  (D)     ▼   (A)    ▼  D riparte
                                          D aspetta...
```

Il valore iniziale decide che cosa rappresenta il semaforo:

| Valore iniziale | Uso | Paragrafo |
| --- | --- | --- |
| **N** | Semaforo **contatore**: al massimo N thread insieme | § 4.3 |
| **1** | Semaforo **binario**: un thread alla volta (mutua esclusione) | § 4.4 |
| **0** | Semaforo di **segnalazione**: chi fa `acquire()` aspetta un evento | § 4.5 |

Un semaforo **non ha proprietario**: `release()` può essere chiamato da qualunque thread, anche da uno che non ha mai fatto `acquire()`. È la differenza più importante rispetto a un lock, e insieme la sua forza (si possono segnalare eventi tra thread diversi) e il suo pericolo (nessuno controlla che i permessi tornino al posto giusto).

## 4.2 La classe `Semaphore`

`java.util.concurrent.Semaphore` realizza un semaforo contatore:

| Metodo | Effetto |
| --- | --- |
| `new Semaphore(n)` | Semaforo con `n` permessi iniziali, **non equo** |
| `new Semaphore(n, true)` | Semaforo **equo**: i permessi vanno ai thread nell’ordine di arrivo (come i lock equi del [§ 3.5](03-lock_e_variabili_atomiche.md#35-lock-equi-e-non-equi)) |
| `acquire()` | Prende un permesso, aspettando se necessario; interrompibile (`InterruptedException`) |
| `acquire(k)` | Prende `k` permessi tutti insieme |
| `acquireUninterruptibly()` | Come `acquire()`, ma ignora `interrupt()` |
| `tryAcquire()` | Prende un permesso **solo se** è subito disponibile; restituisce `true` o `false` |
| `tryAcquire(tempo, unità)` | Aspetta al massimo il tempo indicato |
| `release()`, `release(k)` | Restituisce uno o `k` permessi |
| `availablePermits()` | Permessi disponibili in questo momento (solo per diagnosi) |

Lo schema d’uso è lo stesso dei lock espliciti del capitolo 3: `acquire()` **prima** del `try`, `release()` nel `finally`, così il permesso torna indietro anche se la sezione protetta lancia un’eccezione.

```java
Semaphore permessi = new Semaphore(3);

permessi.acquire();              // fuori dal try: se fallisce, non c'è nulla da restituire
try {
    usaLaRisorsa();
} finally {
    permessi.release();          // sempre, anche in caso di eccezione
}
```

Con `tryAcquire` si rilascia **solo** se il permesso è stato davvero ottenuto:

```java
if (permessi.tryAcquire(1, TimeUnit.SECONDS)) {
    try {
        usaLaRisorsa();
    } finally {
        permessi.release();
    }
} else {
    System.out.println("Troppa attesa: riprovo più tardi");
}
```

## 4.3 Limitare gli accessi a una risorsa

È l’uso più tipico: un semaforo con N permessi lascia passare al massimo N thread insieme. Gli altri restano in coda dentro `acquire()`, nello stato `WAITING`, senza consumare CPU.

```java
static final Semaphore postiLiberi = new Semaphore(3);    // 3 PC nel laboratorio

static void usaUnPc(int studente) throws InterruptedException {
    postiLiberi.acquire();                                // aspetta un PC libero
    try {
        lavora(studente);                                 // al massimo 3 thread qui dentro
    } finally {
        postiLiberi.release();                            // il PC torna libero
    }
}
```

Attenzione: il semaforo **limita quanti** thread entrano, ma **non** li mette in mutua esclusione tra loro. Se i tre thread dentro modificano gli stessi dati, serve comunque un lock (o una struttura thread-safe) per quei dati.

Esempi reali: un *pool* di connessioni a un database, il numero massimo di download contemporanei, le richieste a un servizio esterno che ne accetta solo un certo numero al secondo, i posti di un parcheggio.

> 💻 **Esempio 26** – [`26-semaforo_contatore.java`](esempi/26-semaforo_contatore.java): 8 studenti e 3 PC; il programma verifica che non ci siano mai più di 3 studenti seduti.

## 4.4 Il semaforo binario e la mutua esclusione

Un semaforo con **un solo** permesso lascia entrare un thread alla volta: si comporta come un mutex.

```java
Semaphore mutex = new Semaphore(1);

mutex.acquire();
try {
    contatore++;                 // sezione critica
} finally {
    mutex.release();
}
```

Funziona, ma per la mutua esclusione in Java si preferiscono `synchronized` o `ReentrantLock`. Le differenze sono importanti:

| | `synchronized` / `ReentrantLock` | Semaforo binario |
| --- | --- | --- |
| Proprietario | Sì: solo chi ha preso il lock può rilasciarlo | No: qualunque thread può fare `release()` |
| Rientranza | Sì: chi tiene il lock può riprenderlo | **No**: un secondo `acquire()` dello stesso thread lo blocca per sempre |
| Errore di rilascio | `unlock()` senza lock lancia `IllegalMonitorStateException` | Un `release()` in più **aumenta** i permessi: da quel momento entrano due thread |
| Visibilità della memoria | Garantita | Garantita: `release()` *happens-before* l’`acquire()` che ne riceve il permesso |
| Condizioni di attesa | `wait()` / `Condition` | Non previste |

Il semaforo binario resta utile proprio dove il lock non può arrivare: quando l’“accesso” viene **aperto da un thread e chiuso da un altro**, come nei casi del prossimo paragrafo.

## 4.5 Segnalare un evento e imporre un ordine

Un semaforo che parte da **0 permessi** non protegge nulla: serve a **segnalare**. Il thread che deve aspettare fa `acquire()` e si blocca; quello che produce l’evento fa `release()` e lo sblocca. L’ordine in cui i due thread arrivano non conta: se `release()` avviene prima, il permesso resta “in deposito” e il successivo `acquire()` passa subito.

**Prima A, poi B.**

```java
Semaphore aFatto = new Semaphore(0);

// thread A                        // thread B
faiLaParteA();                     aFatto.acquire();      // aspetta il segnale
aFatto.release();   // segnale     faiLaParteB();         // sicuramente dopo A
```

È la stessa idea di `join()` e delle notifiche ai task di FreeRTOS, ma più flessibile: A può segnalare a metà del suo lavoro, e può segnalare più volte.

**Turni.** Con un semaforo per thread si può imporre un ordine ciclico. Solo il primo parte con un permesso; ogni thread aspetta il proprio turno e poi passa il permesso al successivo:

```java
Semaphore[] turno = {new Semaphore(1), new Semaphore(0), new Semaphore(0)};

// thread i (0, 1 o 2), a ogni giro:
turno[i].acquire();               // aspetta il proprio turno
stampa(parole[i]);
turno[(i + 1) % 3].release();     // passa il turno al successivo
```

**Rendezvous.** Due thread che devono aspettarsi **a vicenda** usano due semafori a 0: ognuno segnala il proprio arrivo e poi aspetta quello dell’altro.

```java
// thread A                     // thread B
aArrivato.release();            bArrivato.release();
bArrivato.acquire();            aArrivato.acquire();
// da qui entrambi sono passati dal punto di incontro
```

Per più di due thread lo stesso schema diventa una **barriera**: nel [modulo 12](../C.05-java_util_concurrent/README.md) vedremo `CountDownLatch` e `CyclicBarrier`, che lo offrono già pronto.

> 💻 **Esempio 27** – [`27-semaforo_segnalazione.java`](esempi/27-semaforo_segnalazione.java): “prima A, poi B” e tre thread che stampano `tic tac toc` sempre nello stesso ordine.

## 4.6 Produttore-consumatore con tre semafori

Nel [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/02-comunicazione_tra_thread.md#26-il-problema-produttore-consumatore) abbiamo risolto il buffer limitato con `wait()`/`notifyAll()`, e nel [§ 3.6](03-lock_e_variabili_atomiche.md#36-condition-più-code-di-attesa-sullo-stesso-lock) con due `Condition`. La soluzione originale di Dijkstra usa **tre semafori**, ognuno con un compito preciso:

| Semaforo | Valore iniziale | Conta… | Chi aspetta |
| --- | --- | --- | --- |
| `postiLiberi` | N (capacità) | i posti vuoti del buffer | i produttori, quando il buffer è pieno |
| `elementi` | 0 | gli elementi da consumare | i consumatori, quando il buffer è vuoto |
| `mutex` | 1 | – | chiunque, mentre un altro modifica l’array |

```java
void inserisci(int x) throws InterruptedException {
    postiLiberi.acquire();          // 1) aspetta un posto libero
    mutex.acquire();                // 2) entra nella sezione critica
    dati[coda] = x;
    coda = (coda + 1) % dati.length;
    mutex.release();
    elementi.release();             // 3) un elemento in più per i consumatori
}

int estrai() throws InterruptedException {
    elementi.acquire();             // aspetta un elemento
    mutex.acquire();
    int x = dati[testa];
    testa = (testa + 1) % dati.length;
    mutex.release();
    postiLiberi.release();          // un posto in più per i produttori
    return x;
}
```

Non ci sono `while` né condizioni da ricontrollare: i **contatori dei semafori sono le condizioni**. Ogni `release()` su `elementi` corrisponde esattamente a un elemento inserito, quindi un consumatore che supera `elementi.acquire()` è sicuro di trovarne uno.

L’**ordine** delle `acquire` è essenziale. Se il produttore prendesse prima `mutex` e poi aspettasse `postiLiberi`, a buffer pieno si addormenterebbe **tenendo il mutex**: i consumatori non potrebbero più entrare a liberare posti, e il programma si bloccherebbe. È un deadlock da possesso e attesa ([capitolo 2](02-problemi_classici.md#23-le-quattro-condizioni-di-coffman)). Regola: prima si aspetta la **condizione** (posti o elementi), poi si prende il **mutex**, e lo si tiene il meno possibile.

> 💻 **Esempio 28** – [`28-produttore_consumatore_semafori.java`](esempi/28-produttore_consumatore_semafori.java): due produttori e due consumatori, 100.000 elementi e controllo della somma; con `INVERTI = true` l’ordine sbagliato delle `acquire` produce il deadlock.

I semafori risolvono con eleganza anche altri problemi classici del [capitolo 2](02-problemi_classici.md): il **cameriere** dei filosofi a cena è un semaforo con N−1 permessi, e la soluzione originale del **barbiere addormentato** usa tre semafori (è l’[esercizio 21](esercizi/03-avanzato.md#esercizio-21--il-barbiere-addormentato-con-i-semafori)).

## 4.7 Semafori, lock e monitor a confronto

| Esigenza | Strumento più adatto |
| --- | --- |
| Un thread alla volta in una sezione critica | `synchronized` o `ReentrantLock` (hanno un proprietario e sono rientranti) |
| Al massimo N thread insieme | `Semaphore(N)` |
| Aspettare che una condizione sullo stato diventi vera | Monitor: `wait()`/`notifyAll()` o `Condition` |
| Segnalare un evento a un altro thread | `Semaphore(0)`; per eventi multipli `CountDownLatch` (modulo 12) |
| Rinunciare se la risorsa non arriva in tempo | `tryAcquire(tempo, unità)` o `tryLock(tempo, unità)` |
| Code di messaggi tra produttori e consumatori | `BlockingQueue` (modulo 12), che fa tutto questo da sola |

Lo stesso strumento esiste, con nomi diversi, a tutti i livelli del corso:

| | FreeRTOS ([A.06](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)) | POSIX ([B.06](../B.06-la_comunicazione_tra_processi/04-memoria_condivisa_e_semafori.md)) | Java |
| --- | --- | --- | --- |
| Creazione | `xSemaphoreCreateCounting(max, iniziale)`, `xSemaphoreCreateBinary()` | `sem_init()`, `sem_open()` | `new Semaphore(n)` |
| P | `xSemaphoreTake(s, attesa)` | `sem_wait()` | `acquire()` |
| P senza attesa | `xSemaphoreTake(s, 0)` | `sem_trywait()` | `tryAcquire()` |
| P con timeout | `xSemaphoreTake(s, tick)` | `sem_timedwait()` | `tryAcquire(tempo, unità)` |
| V | `xSemaphoreGive(s)` | `sem_post()` | `release()` |

Un semaforo è uno strumento **potente ma a basso livello**: poiché non ha proprietario, il compilatore e la JVM non possono controllare che ogni `acquire()` abbia il suo `release()`. Usalo quando il problema è davvero “N permessi” o “un segnale”; per tutto il resto preferisci lock, monitor e le classi pronte di `java.util.concurrent`.

---

## Best practice

- Usa lo schema `acquire()` prima del `try`, `release()` nel `finally`.
- Dopo `tryAcquire()` chiama `release()` **solo** se ha restituito `true`.
- Dai ai semafori nomi che dicono **che cosa contano** (`postiLiberi`, `elementiPronti`), non `s1`, `s2`.
- In un produttore-consumatore aspetta prima la condizione e poi il mutex; tieni il mutex il meno possibile.
- Per la semplice mutua esclusione preferisci `synchronized` o `ReentrantLock`.
- Ricorda che il semaforo contatore limita il numero di thread, ma non protegge i dati che quei thread condividono.

## Errori frequenti

- Dimenticare `release()`, oppure chiamarlo fuori dal `finally`: a ogni eccezione si perde un permesso, e dopo N eccezioni non entra più nessuno.
- Chiamare `release()` più volte di `acquire()`: i permessi superano il valore iniziale e il limite non vale più.
- Chiamare `release()` dopo un `tryAcquire()` fallito.
- Usare un semaforo binario in un metodo che si richiama: senza rientranza il thread si blocca da solo.
- Prendere il mutex **prima** di aspettare `postiLiberi` o `elementi`: deadlock.
- Inizializzare a 1 un semaforo di segnalazione: il primo `acquire()` passa senza aspettare l’evento.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 18 | [Il laboratorio con `Semaphore`](esercizi/01-base.md#esercizio-18--il-laboratorio-con-semaphore) | ★ base |
| 19 | [Trova l’errore: semafori](esercizi/02-intermedio.md#esercizio-19--trova-lerrore-semafori) | ★★ intermedio |
| 20 | [Ping, pong e tre giocatori](esercizi/02-intermedio.md#esercizio-20--ping-pong-e-tre-giocatori) | ★★ intermedio |
| 21 | [Il barbiere addormentato con i semafori](esercizi/03-avanzato.md#esercizio-21--il-barbiere-addormentato-con-i-semafori) | ★★★ avanzato |

---

## Domande di verifica

1. Che cosa fanno le operazioni P e V? Come si chiamano in Java?
2. Che cosa rappresenta un semaforo inizializzato a N, a 1 e a 0?
3. Indica due differenze tra un semaforo binario e un `ReentrantLock`.
4. Che cosa succede se un thread chiama `release()` senza aver fatto `acquire()`?
5. Un semaforo con 3 permessi protegge una lista condivisa da modifiche concorrenti? Perché?
6. Come si fa in modo che il thread B esegua una certa istruzione solo dopo che il thread A ne ha eseguita un’altra?
7. Nel produttore-consumatore con tre semafori, perché `postiLiberi.acquire()` va chiamato prima di `mutex.acquire()`?
8. Quando conviene un semaforo e quando un monitor con `wait()`/`notifyAll()`?

<details>
<summary>Risposte</summary>

1. P (`acquire()`) prende un permesso se ce n’è almeno uno, altrimenti aspetta; V (`release()`) restituisce un permesso e permette a un thread in attesa di proseguire.
2. N: al massimo N thread insieme (semaforo contatore). 1: un thread alla volta (semaforo binario, mutua esclusione). 0: nessuno passa finché un altro thread non fa `release()` (segnalazione di un evento).
3. Il semaforo non ha proprietario, quindi `release()` può arrivare da qualunque thread; non è rientrante; un `release()` in più aumenta i permessi invece di dare errore; non offre condizioni di attesa (bastano due).
4. Nessun errore: il numero di permessi aumenta di uno. Se era un semaforo usato per la mutua esclusione o per limitare gli accessi, da quel momento possono entrare più thread del previsto.
5. No. Il semaforo garantisce solo che nella sezione ci siano al massimo 3 thread, che però possono modificare la lista insieme. Per la lista servono un lock o una collezione thread-safe.
6. Con un semaforo inizializzato a 0: A, dopo la sua istruzione, fa `release()`; B, prima della sua, fa `acquire()` e quindi aspetta il segnale di A.
7. Perché altrimenti, a buffer pieno, il produttore si addormenterebbe tenendo il mutex: i consumatori non potrebbero entrare a liberare posti e nessuno farebbe più `release()` su `postiLiberi`. È un deadlock.
8. Il semaforo conviene quando il problema si descrive con un numero di permessi o con un segnale (N risorse, un evento, un turno). Il monitor conviene quando bisogna aspettare una condizione qualsiasi sullo stato di un oggetto (per esempio “il conto ha almeno 100 euro”), che non si riduce a un contatore.

</details>

---

## Conclusione del modulo

Ora conosci le garanzie del Java Memory Model, i problemi di vitalità e gli strumenti di sincronizzazione di basso livello di Java: lock espliciti, variabili atomiche e semafori. Prima di proseguire prova il [progetto di fine modulo](esercizi/03-avanzato.md#progetto-di-fine-modulo-il-magazzino-automatizzato).

Nel [modulo 12](../C.05-java_util_concurrent/README.md) vedremo la libreria `java.util.concurrent`. Thread pool, collezioni concorrenti e sincronizzatori sono costruiti proprio con questi strumenti, e permettono di scrivere programmi concorrenti senza gestire lock e thread a mano.

---

[← Lock espliciti e variabili atomiche](03-lock_e_variabili_atomiche.md) · [Indice](README.md) · [Modulo 12 →](../C.05-java_util_concurrent/README.md)
