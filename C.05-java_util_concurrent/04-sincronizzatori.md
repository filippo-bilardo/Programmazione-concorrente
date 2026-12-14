# Capitolo 4 – Sincronizzatori

*Molti problemi di coordinamento si ripetono uguali in programmi diversi: aspettare che N compiti siano finiti, far partire più thread nello stesso istante, far ritrovare un gruppo di thread alla fine di ogni passo, scambiare dati tra due thread. Per ognuno `java.util.concurrent` offre un **sincronizzatore** già pronto: `CountDownLatch`, `CyclicBarrier`, `Phaser`, `Exchanger` e il `Semaphore` già incontrato nel modulo 11. Il capitolo li presenta e aiuta a scegliere quello giusto.*

> [← Collezioni concorrenti](03-collezioni_concorrenti.md) · [Indice](README.md)

## Obiettivi

- Spiegare che cos’è un sincronizzatore e quali schemi di coordinamento risolve.
- Usare `CountDownLatch` per aspettare N eventi e per far partire più thread insieme.
- Usare `CyclicBarrier` per far ritrovare un gruppo di thread a ogni passo di un calcolo.
- Usare `Phaser` quando il numero di partecipanti cambia durante l’esecuzione.
- Usare `Exchanger` per scambiare dati tra due thread.
- Scegliere tra sincronizzatori, `Semaphore`, `join()`, `invokeAll()` e `CompletableFuture.allOf()`.

---

## 4.1 Che cosa sono i sincronizzatori

Un **sincronizzatore** è un oggetto il cui stato decide se i thread che lo usano possono proseguire o devono aspettare. Ne abbiamo già costruiti a mano: il monitor con `wait()`/`notifyAll()` del [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/02-comunicazione_tra_thread.md), il semaforo dell’[esercizio 13 del modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/esercizi/02-intermedio.md#esercizio-13--semaforo-fatto-a-mano), i turni e il rendezvous con i [semafori del modulo 11](../C.04-sincronizzazione_avanzata_in_java/04-semafori.md#45-segnalare-un-evento-e-imporre-un-ordine). Le classi di `java.util.concurrent` offrono gli schemi più comuni già pronti e collaudati:

| Sincronizzatore | Schema | In una frase |
| --- | --- | --- |
| `Semaphore` | Permessi | “Al massimo N alla volta” |
| `CountDownLatch` | Cancello | “Aspetto che succedano N eventi” |
| `CyclicBarrier` | Punto di ritrovo | “Ci aspettiamo tutti qui, poi ripartiamo insieme” |
| `Phaser` | Barriera a fasi | “Come la barriera, ma il gruppo può cambiare” |
| `Exchanger` | Scambio | “Io ti do il mio, tu mi dai il tuo” |

## 4.2 `Semaphore`: un ripasso

Il semaforo è trattato in dettaglio nel [modulo 11, capitolo 4](../C.04-sincronizzazione_avanzata_in_java/04-semafori.md). Qui conviene ricordare il suo uso più frequente insieme agli executor: **limitare l’accesso a una risorsa** quando i compiti sono molti.

```java
Semaphore connessioni = new Semaphore(10);                // al massimo 10 query insieme

try (ExecutorService es = Executors.newVirtualThreadPerTaskExecutor()) {
    for (Richiesta r : richieste) {                       // anche 100.000 richieste...
        es.submit(() -> {
            connessioni.acquire();                        // ...ma solo 10 usano il database
            try {
                return eseguiQuery(r);
            } finally {
                connessioni.release();
            }
        });
    }
}
```

Con i virtual thread è lo strumento giusto: non si limita il numero di **thread** (che costano poco), ma il numero di accessi alla **risorsa** (che è limitata davvero).

## 4.3 `CountDownLatch`: aspettare N eventi

Un `CountDownLatch` è un **cancello** con un contatore che parte da N e si può solo **decrementare**:

| Metodo | Effetto |
| --- | --- |
| `new CountDownLatch(n)` | Cancello chiuso, contatore a `n` |
| `countDown()` | Decrementa il contatore; non aspetta mai |
| `await()` | Aspetta che il contatore arrivi a 0 |
| `await(t, unità)` | Aspetta al massimo `t`; restituisce `false` se il tempo scade |
| `getCount()` | Valore attuale del contatore |

Quando il contatore arriva a 0 il cancello si apre **per sempre**: tutti i thread in attesa ripartono, e i successivi `await()` passano subito. Non si può richiudere né riutilizzare.

Due usi tipici, spesso insieme:

- **segnale di partenza**, `CountDownLatch(1)`: N thread aspettano in `await()`, un thread fa `countDown()` e partono tutti nello stesso istante;
- **attesa di completamento**, `CountDownLatch(N)`: ognuno degli N lavoratori fa `countDown()` quando ha finito, un thread aspetta in `await()` che abbiano finito tutti.

```java
CountDownLatch via = new CountDownLatch(1);
CountDownLatch arrivo = new CountDownLatch(corridori.size());

for (String nome : corridori) {
    new Thread(() -> {
        try {
            via.await();                     // ai blocchi: aspetta lo sparo
            corri(nome);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        } finally {
            arrivo.countDown();              // nel finally: conta anche chi si ritira
        }
    }).start();
}
via.countDown();                             // VIA! partono tutti insieme
arrivo.await();                              // il giudice aspetta tutti gli arrivi
```

Il `countDown()` va nel `finally`: se un lavoratore fallisse prima di arrivarci, il contatore non raggiungerebbe mai 0 e chi aspetta resterebbe bloccato per sempre (oppure si usa `await` con un timeout).

Rispetto a `join()`, il latch non richiede di conoscere i thread (va bene anche con i compiti di un executor) e i lavoratori possono segnalare l’evento **prima** di terminare, per esempio “sono pronto” all’inizio del loro lavoro. È l’equivalente degli *event group* di FreeRTOS ([modulo A.06](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)).

> 💻 **Esempio 16** – [`16-count_down_latch.java`](esempi/16-count_down_latch.java): una gara di corsa con lo sparo di partenza (`CountDownLatch(1)`) e il giudice che aspetta tutti gli arrivi (`CountDownLatch(5)`).

## 4.4 `CyclicBarrier`: ritrovarsi a ogni passo

Una `CyclicBarrier` è un **punto di ritrovo** per un numero fisso di thread. Ogni thread che arriva chiama `await()` e aspetta; quando arriva l’**ultimo**, la barriera si apre e tutti ripartono insieme. A differenza del latch, la barriera è **ciclica**: dopo l’apertura si richiude da sola ed è pronta per il passo successivo.

```java
CyclicBarrier barriera = new CyclicBarrier(4, () -> {
    // azione di barriera: eseguita dall’ultimo thread arrivato, con gli altri fermi
    scambiaBuffer();
    passo++;
});

// ognuno dei 4 thread:
for (int p = 0; p < PASSI; p++) {
    calcolaLaMiaParte();
    barriera.await();                        // nessuno inizia il passo p+1 prima che tutti abbiano finito il passo p
}
```

È lo schema delle **simulazioni a passi** (fisica, gioco della vita, calcolo numerico): ogni thread calcola una parte della griglia, ma il passo successivo ha bisogno dei risultati dei vicini, quindi tutti devono aver finito il passo corrente. L’**azione di barriera** facoltativa viene eseguita una sola volta per passo, quando tutti sono fermi: è il posto giusto per scambiare i buffer o stampare lo stato.

Se un thread in attesa viene interrotto o va in timeout, la barriera si **rompe**: tutti gli altri thread in attesa ricevono una `BrokenBarrierException`, così nessuno resta bloccato ad aspettare un compagno che non arriverà. Una barriera rotta si ripristina con `reset()`.

> 💻 **Esempio 17** – [`17-cyclic_barrier.java`](esempi/17-cyclic_barrier.java): la diffusione del calore in una lastra divisa in 4 strisce, una per thread, con una barriera a ogni passo.

## 4.5 `Phaser`: fasi con partecipanti variabili

Il `Phaser` (Java 7) generalizza latch e barriera: è una barriera riutilizzabile divisa in **fasi** numerate, in cui il numero di partecipanti può **cambiare** durante l’esecuzione.

| Metodo | Effetto |
| --- | --- |
| `new Phaser(n)` | `n` partecipanti iniziali |
| `register()` | Aggiunge un partecipante |
| `arriveAndAwaitAdvance()` | Arriva alla fine della fase e aspetta gli altri (come `await()` della barriera) |
| `arrive()` | Arriva senza aspettare |
| `arriveAndDeregister()` | Arriva e lascia il gruppo |
| `getPhase()` | Numero della fase corrente |
| `onAdvance(fase, iscritti)` | Metodo da ridefinire: eseguito a ogni cambio di fase; se restituisce `true` il Phaser termina |

```java
Phaser gita = new Phaser(1) {                     // 1 = il professore
    protected boolean onAdvance(int fase, int iscritti) {
        System.out.println("tappa " + fase + " completata");
        return fase == ULTIMA_TAPPA;              // poi il Phaser termina
    }
};
gita.register();                                  // uno studente si unisce
// studente: visita la tappa, poi
gita.arriveAndAwaitAdvance();                     // aspetta il gruppo
// ...alla sua ultima tappa:
gita.arriveAndDeregister();                       // torna a casa
```

Si usa quando i partecipanti non sono noti in anticipo: compiti che ne generano altri, giocatori che entrano ed escono da una partita a turni, lavoratori aggiunti a metà di un calcolo. Se il gruppo è fisso, `CyclicBarrier` è più semplice.

> 💻 **Esempio 18** – [`18-phaser.java`](esempi/18-phaser.java): una gita in tre tappe; uno studente torna a casa dopo il pranzo e un’altra si unisce per il parco.

## 4.6 `Exchanger`: scambiarsi i dati

Un `Exchanger<V>` è un punto d’incontro per **due** thread: ognuno chiama `exchange(x)`, aspetta l’altro e riceve l’oggetto dell’altro. È il rendezvous del [modulo 11](../C.04-sincronizzazione_avanzata_in_java/04-semafori.md#45-segnalare-un-evento-e-imporre-un-ordine), con in più il passaggio di un dato.

L’uso classico è il **doppio buffer**: un thread riempie un buffer di misure mentre l’altro elabora il buffer precedente; quando entrambi hanno finito, se li scambiano. Nessuna copia e nessuna coda: due buffer che passano di mano in mano, e ognuno è usato da un solo thread alla volta.

```java
// thread di acquisizione                  // thread di elaborazione
riempi(buffer);                            buffer = scambio.exchange(buffer);   // riceve il pieno
buffer = scambio.exchange(buffer);         elabora(buffer);
buffer.clear();                            // ...e al prossimo giro restituisce quello elaborato
```

> 💻 **Esempio 19** – [`19-exchanger.java`](esempi/19-exchanger.java): acquisizione ed elaborazione di blocchi di misure con due buffer scambiati.

## 4.7 Quale strumento scegliere?

| Esigenza | Strumento |
| --- | --- |
| Al massimo N thread usano una risorsa | `Semaphore(N)` |
| Aspettare la fine di thread creati a mano | `join()` |
| Aspettare la fine di un gruppo di compiti di un executor | `invokeAll()` o i `Future`; con `CompletableFuture`, `allOf()` |
| Aspettare N eventi qualsiasi, anche non legati alla fine dei thread | `CountDownLatch(N)` |
| Far partire più thread nello stesso istante | `CountDownLatch(1)` |
| Far ritrovare un gruppo fisso di thread a ogni passo | `CyclicBarrier` |
| Come sopra, ma il gruppo cambia nel tempo | `Phaser` |
| Due thread che si scambiano dati | `Exchanger` |
| Passare dati da produttori a consumatori | `BlockingQueue` ([capitolo 3](03-collezioni_concorrenti.md#35-le-blockingqueue-e-il-produttore-consumatore)) |

Lo stesso schema di coordinamento compare a tutti i livelli del corso:

| Schema | FreeRTOS ([A.06](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)) | Java |
| --- | --- | --- |
| Limitare gli accessi | Semaforo contatore | `Semaphore` |
| Aspettare più eventi | Event group (`xEventGroupWaitBits`) | `CountDownLatch` |
| Punto di ritrovo di più task | Event group (`xEventGroupSync`) | `CyclicBarrier` |
| Passare dati tra task | Coda (`xQueueSend` / `xQueueReceive`) | `BlockingQueue` |

---

## Best practice

- Prima di costruire un meccanismo con `wait()`/`notifyAll()`, controlla se esiste già un sincronizzatore che lo fa.
- Metti `countDown()` nel `finally`, così il latch si apre anche se un lavoratore fallisce.
- Usa le versioni di `await()` con timeout quando un partecipante potrebbe non arrivare mai.
- Tieni breve l’azione di una `CyclicBarrier`: mentre viene eseguita, tutti gli altri thread sono fermi.
- Gestisci `BrokenBarrierException`: significa che un compagno è stato interrotto e il calcolo va fermato.
- Usa il sincronizzatore più semplice che risolve il problema: `CountDownLatch` o `CyclicBarrier` prima del `Phaser`.

## Errori frequenti

- Provare a riutilizzare un `CountDownLatch` già arrivato a 0: resta aperto per sempre.
- Dimenticare un `countDown()` (per un’eccezione o un `return` anticipato): chi aspetta resta bloccato.
- Creare una `CyclicBarrier(N)` e farla usare da un numero di thread diverso da N: con meno thread la barriera non si apre mai.
- Usare una `CyclicBarrier` con i compiti di un pool che ha **meno thread** dei partecipanti: i thread del pool aspettano tutti alla barriera e i compiti rimanenti restano in coda (deadlock).
- Dimenticare di chiamare `register()` prima di usare un `Phaser` da un nuovo thread, o di chiamare `arriveAndDeregister()` quando un partecipante esce.
- Usare un `Exchanger` con più di due thread: gli scambi avvengono a coppie, in modo imprevedibile.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 09 | [L’avvio dei servizi](esercizi/01-base.md#esercizio-09--lavvio-dei-servizi) | ★ base |
| 10 | [Il pool di connessioni](esercizi/02-intermedio.md#esercizio-10--il-pool-di-connessioni) | ★★ intermedio |
| 11 | [Il gioco della vita in parallelo](esercizi/03-avanzato.md#esercizio-11--il-gioco-della-vita-in-parallelo) | ★★★ avanzato |

Il [progetto di fine modulo](esercizi/03-avanzato.md#progetto-di-fine-modulo-il-motore-di-ricerca-della-biblioteca) mette insieme gli strumenti di tutti i capitoli.

---

## Domande di verifica

1. Che differenza c’è tra un `CountDownLatch` e una `CyclicBarrier`?
2. Come si fanno partire cinque thread nello stesso istante con un `CountDownLatch`?
3. Perché `countDown()` va messo in un blocco `finally`?
4. Che cos’è l’azione di una `CyclicBarrier`? Da quale thread viene eseguita?
5. Che cosa succede agli altri thread se uno di quelli in attesa a una `CyclicBarrier` viene interrotto?
6. In quali casi un `Phaser` è preferibile a una `CyclicBarrier`?
7. Che cos’è il doppio buffer e come si realizza con un `Exchanger`?
8. Con i virtual thread conviene limitare il numero di thread? Come si limita l’accesso a una risorsa?

<details>
<summary>Risposte</summary>

1. Il latch aspetta N eventi (`countDown()`) e, una volta aperto, resta aperto per sempre: non si riutilizza. La barriera aspetta che N thread arrivino allo stesso punto, poi si riapre ed è riutilizzabile per il passo successivo; ha anche un’azione facoltativa eseguita a ogni apertura.
2. Con un `CountDownLatch(1)`: i cinque thread chiamano `await()` e aspettano; un altro thread chiama `countDown()` una volta e il cancello si apre per tutti.
3. Perché se il lavoratore lanciasse un’eccezione o uscisse prima del `countDown()`, il contatore non arriverebbe mai a 0 e chi aspetta in `await()` resterebbe bloccato per sempre.
4. È un `Runnable` passato al costruttore, eseguito una volta a ogni apertura della barriera, mentre tutti gli altri thread sono fermi. Lo esegue l’ultimo thread arrivato alla barriera.
5. La barriera si rompe: tutti gli altri thread in attesa ricevono una `BrokenBarrierException`. Così nessuno aspetta per sempre un compagno che non arriverà.
6. Quando il numero di partecipanti cambia durante l’esecuzione (thread che si aggiungono con `register()` o se ne vanno con `arriveAndDeregister()`), oppure quando serve sapere il numero della fase o decidere quando terminare con `onAdvance`.
7. Due buffer: un thread riempie il primo mentre l’altro elabora il secondo; quando entrambi hanno finito si scambiano i buffer con `exchange()`. Ogni buffer è usato da un solo thread alla volta, quindi non servono copie né lock.
8. No: i virtual thread costano poco e se ne può creare uno per compito. Si limita invece l’accesso alla risorsa scarsa (database, servizio esterno) con un `Semaphore`.

</details>

---

## Conclusione del modulo

Con questo modulo si chiude lo studio dei thread in Java. Siamo partiti dai thread creati a mano e da `synchronized` (moduli [8](../C.01-java_thread/README.md), [9](../C.02-ciclo_di_vita_dei_thread/README.md) e [10](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md)), abbiamo visto che cosa succede davvero in memoria e quali errori minacciano i programmi concorrenti ([modulo 11](../C.04-sincronizzazione_avanzata_in_java/README.md)), e ora conosciamo gli strumenti con cui si scrivono i programmi reali: executor, `CompletableFuture`, Fork/Join, collezioni concorrenti e sincronizzatori.

La regola che tiene insieme tutto il percorso: **usa lo strumento di più alto livello che risolve il problema**. Una `BlockingQueue` è meglio di `wait()`/`notifyAll()`, un executor è meglio di `new Thread()`, una `ConcurrentHashMap` è meglio di una mappa con i lock. Gli strumenti di basso livello restano indispensabili per capire che cosa succede sotto, e per i rari casi in cui quelli pronti non bastano.

Prima di chiudere, prova il [progetto di fine modulo](esercizi/03-avanzato.md#progetto-di-fine-modulo-il-motore-di-ricerca-della-biblioteca).

---

[← Collezioni concorrenti](03-collezioni_concorrenti.md) · [Indice](README.md)
