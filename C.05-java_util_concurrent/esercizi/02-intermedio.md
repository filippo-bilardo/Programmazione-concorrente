# Modulo 12 – Esercizi di livello intermedio ★★

> [← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)

Esercizi in cui bisogna scegliere e configurare lo strumento adatto, riconoscere gli errori tipici e confrontare soluzioni diverse. Ognuno richiede da 40 a 90 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 02 | [Trova l’errore: executor](#esercizio-02--trova-lerrore-executor) | 1 | Teoria |
| 03 | [Il server di stampa](#esercizio-03--il-server-di-stampa) | 1 | Codice |
| 04 | [Il viaggio prenotato in parallelo](#esercizio-04--il-viaggio-prenotato-in-parallelo) | 2 | Codice |
| 07 | [La pizzeria con la `BlockingQueue`](#esercizio-07--la-pizzeria-con-la-blockingqueue) | 3 | Codice |
| 08 | [Trova l’errore: collezioni concorrenti](#esercizio-08--trova-lerrore-collezioni-concorrenti) | 3 | Teoria |
| 10 | [Il pool di connessioni](#esercizio-10--il-pool-di-connessioni) | 4 | Codice |


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 02 – Trova l’errore: executor

**Capitolo 1** · Teoria · *Concetti: chiusura del pool, `submit` e `get`, eccezioni nei compiti, tipi di pool*

Ogni frammento contiene un errore nell’uso degli executor. Per ciascuno spiega che cosa succede durante l’esecuzione e scrivi la versione corretta.

```java
// A – il programma stampa "fatto" ma non termina mai
public static void main(String[] args) {
    ExecutorService pool = Executors.newFixedThreadPool(4);
    pool.submit(() -> System.out.println("fatto"));
}

// B – 8 compiti da 1 s su 4 thread: ci si aspettano 2 s, ne servono 8
long totale = 0;
for (Callable<Long> c : compiti) {
    totale += pool.submit(c).get();
}

// C – l'errore non viene mai stampato
pool.submit(() -> {
    int[] v = new int[3];
    v[5] = 1;                                     // ArrayIndexOutOfBoundsException
});

// D – un server che riceve 50.000 richieste lente in un minuto
ExecutorService pool = Executors.newCachedThreadPool();
for (Richiesta r : richieste) pool.execute(() -> gestisci(r));

// E – un compito periodico che dopo un po' smette di essere eseguito
sched.scheduleAtFixedRate(() -> {
    double t = leggiSensore();                    // ogni tanto lancia IOException avvolta in RuntimeException
    salva(t);
}, 0, 1, TimeUnit.SECONDS);

// F – un pool di 2 thread: il programma si blocca
ExecutorService pool = Executors.newFixedThreadPool(2);
Future<Integer> esterno = pool.submit(() -> {
    Future<Integer> a = pool.submit(() -> calcola(1));
    Future<Integer> b = pool.submit(() -> calcola(2));
    return a.get() + b.get();
});
Future<Integer> altro = pool.submit(() -> { /* come sopra */ return 0; });
```

<details>
<summary>Suggerimenti</summary>

- A: i thread del pool sono daemon?
- B: quando viene inviato il secondo compito?
- C: dove finisce l’eccezione di un compito inviato con `submit()`?
- D: quanti thread crea un pool “cached” se tutti i compiti sono lenti?
- E: che cosa fa lo scheduler quando un’esecuzione lancia un’eccezione?
- F: quanti thread restano per eseguire `calcola(1)` e `calcola(2)`?

</details>

---

## Esercizio 03 – Il server di stampa

**Capitolo 1** · Codice · *Concetti: `ThreadPoolExecutor`, coda limitata, politiche di rifiuto, `ThreadFactory`*

Un server di stampa ha **2 stampanti** sempre accese e una **terza** che viene accesa solo nei momenti di picco. Le stampe in attesa possono essere al massimo **5**.

1. Modella il server con un `ThreadPoolExecutor` con `corePoolSize = 2`, `maximumPoolSize = 3`, una `ArrayBlockingQueue` di 5 posti e un tempo di inattività di 2 secondi per la stampante extra.
2. Usa una `ThreadFactory` che dia ai thread i nomi `stampante-1`, `stampante-2`, `stampante-3`.
3. Simula **20 lavori di stampa** che arrivano ogni 50 ms; ogni stampa dura tra 200 e 500 ms.
4. Prova le politiche `AbortPolicy`, `CallerRunsPolicy` e `DiscardOldestPolicy`. Per ciascuna conta quante stampe sono state eseguite, rifiutate o scartate, e quante eseguite dal thread che le ha inviate.
5. Ogni secondo, con uno `ScheduledExecutorService`, stampa lo stato del server: thread attivi (`getActiveCount()`), lavori in coda, lavori completati.

```java
ThreadFactory nomi = new ThreadFactory() {
    private final AtomicInteger n = new AtomicInteger();
    public Thread newThread(Runnable r) {
        return new Thread(r, "stampante-" + n.incrementAndGet());
    }
};
ThreadPoolExecutor server = new ThreadPoolExecutor(2, 3, 2, TimeUnit.SECONDS,
        new ArrayBlockingQueue<>(5), nomi, new ThreadPoolExecutor.AbortPolicy());
```

Output possibile (con `AbortPolicy`):

```
[stato] attive: 2, in coda: 3, completate: 0
lavoro 11 RIFIUTATO
lavoro 12 RIFIUTATO
[stato] attive: 3, in coda: 5, completate: 4
...
AbortPolicy: eseguiti 14, rifiutati 6
```

**Domande**:

1. In quale momento viene accesa la terza stampante? Perché non prima?
2. Quale politica preferiresti per un server di stampa reale? E per un sistema che riceve misure da un sensore, dove conta solo il dato più recente?
3. Che cosa succederebbe con una coda illimitata (`LinkedBlockingQueue` senza capacità)?
4. Perché è utile dare un nome ai thread del pool?

---

## Esercizio 04 – Il viaggio prenotato in parallelo

**Capitolo 2** · Codice · *Concetti: `CompletableFuture`, `thenCombine`, `thenCompose`, `exceptionally`, timeout*

Un sito di viaggi prenota un pacchetto interrogando tre servizi esterni, **indipendenti tra loro**: voli, hotel e noleggio auto. Ogni servizio risponde in un tempo casuale tra 300 e 1200 ms con un prezzo.

1. Scrivi tre metodi `CompletableFuture<Double> prezzoVolo()`, `prezzoHotel()` e `prezzoAuto()` che simulano i servizi con `supplyAsync` su un executor di virtual thread.
2. Combina i tre prezzi con `thenCombine` e stampa il totale. Misura il tempo: deve essere circa quello del servizio **più lento**, non la somma.
3. Il servizio auto a volte non risponde: se non risponde entro **800 ms**, il pacchetto viene venduto **senza auto** (`completeOnTimeout(0.0, ...)`).
4. Il servizio hotel a volte fallisce (lancia un’eccezione con probabilità 1/4): in quel caso stampa `hotel non disponibile` e annulla la prenotazione con `exceptionally` (o `handle`).
5. Prima di tutto il resto c’è un passo che dipende da un altro: `cercaCliente(email)` restituisce un `CompletableFuture<String>` con il codice cliente, e solo dopo si può chiamare `scontoCliente(codice)`, che restituisce anch’esso un `CompletableFuture<Integer>`. Usa `thenCompose` e applica lo sconto al totale.

```java
static final ExecutorService ES = Executors.newVirtualThreadPerTaskExecutor();

static CompletableFuture<Double> prezzoVolo() {
    return CompletableFuture.supplyAsync(() -> {
        attendi(300, 1200);
        return 180.0;
    }, ES);
}
```

Output possibile:

```
volo: 180.00 euro (612 ms)
hotel: 240.00 euro (1033 ms)
auto: nessuna risposta entro 800 ms, pacchetto senza auto
cliente C-042, sconto 10%
Totale pacchetto: 378.00 euro in 1041 ms
```

**Domande**:

1. Quanto dura la prenotazione se i servizi rispondono in 400, 900 e 700 ms? Perché?
2. Perché per `scontoCliente` serve `thenCompose` e non `thenApply`? Che tipo avresti ottenuto con `thenApply`?
3. Che differenza c’è tra `orTimeout` e `completeOnTimeout`? Quale hai usato e perché?
4. Perché è meglio usare un executor di virtual thread invece del pool comune per questi servizi?

---

## Esercizio 07 – La pizzeria con la `BlockingQueue`

**Capitolo 3** · Codice · *Concetti: `ArrayBlockingQueue`, `PriorityBlockingQueue`, pillola avvelenata, executor*

Nel [progetto del modulo 10](../../C.03-comunicazione_e_sincronizzazione_tra_thread/esercizi/03-avanzato.md#progetto-di-fine-modulo-la-pizzeria) la pizzeria era costruita con monitor, `wait()` e `notifyAll()`. Ora la riscriviamo con gli strumenti di `java.util.concurrent`.

1. **3 camerieri** (produttori) prendono ciascuno 8 ordinazioni, una ogni 100–300 ms, e le mettono in una `ArrayBlockingQueue<Ordine>` da **5 posti**.
2. **2 pizzaioli** (consumatori) prendono gli ordini dalla coda e preparano le pizze (300–600 ms ciascuna).
3. Camerieri e pizzaioli sono compiti di **due executor** distinti. Quando i camerieri hanno finito, il `main` mette in coda **una pillola avvelenata per ogni pizzaiolo**.
4. Stampa quante volte un cameriere ha dovuto **aspettare** perché la coda era piena (usa `offer(ordine, 0, ...)` per accorgertene prima di chiamare `put`) e il tempo medio di attesa di un ordine (dall’inserimento all’inizio della preparazione).
5. **Variante**: gli ordini da asporto sono urgenti. Sostituisci la coda con una `PriorityBlockingQueue` che estrae prima gli ordini urgenti. Che cosa perdi rispetto all’`ArrayBlockingQueue`?

```java
record Ordine(int numero, String pizza, boolean urgente, long inserito) {}
static final Ordine PILLOLA = new Ordine(-1, "FINE", false, 0);
```

Output possibile:

```
cameriere-1 ordina #1 margherita
pizzaiolo-1 prepara #1 margherita (atteso 2 ms)
...
cameriere-3: coda piena, aspetto
...
Pizze preparate: 24, attese dei camerieri: 7, attesa media di un ordine: 812 ms
```

**Domande**:

1. Confronta il tuo codice con la versione del modulo 10: quali parti sono sparite?
2. Perché serve una pillola per **ogni** pizzaiolo? Che cosa succede se ne metti una sola?
3. Perché la pillola si confronta con `==` e non con `equals`?
4. La `PriorityBlockingQueue` è illimitata: che cosa succede se i camerieri sono molto più veloci dei pizzaioli?

---

## Esercizio 08 – Trova l’errore: collezioni concorrenti

**Capitolo 3** · Teoria · *Concetti: operazioni composte, iterazione, `BlockingQueue`, `CopyOnWriteArrayList`*

Ogni frammento contiene un errore nell’uso delle collezioni concorrenti. Per ciascuno spiega che cosa succede e scrivi la versione corretta.

```java
// A – registrazione di un nuovo utente, chiamata da più thread
ConcurrentHashMap<String, Utente> utenti = new ConcurrentHashMap<>();
if (!utenti.containsKey(nome)) {
    utenti.put(nome, new Utente(nome));
}

// B – contatore degli accessi per pagina
ConcurrentHashMap<String, Integer> accessi = new ConcurrentHashMap<>();
accessi.put(pagina, accessi.getOrDefault(pagina, 0) + 1);

// C – somma degli elementi di una lista condivisa
List<Integer> lista = Collections.synchronizedList(new ArrayList<>());
int somma = 0;
for (int x : lista) somma += x;                   // intanto altri thread aggiungono

// D – il consumatore
while (!coda.isEmpty()) {
    elabora(coda.take());
}

// E – il produttore, con una ArrayBlockingQueue piena
coda.add(misura);

// F – un registro di eventi che riceve migliaia di eventi al secondo
List<String> eventi = new CopyOnWriteArrayList<>();
eventi.add(evento);

// G – una cache: il valore costoso deve essere calcolato una sola volta
ConcurrentHashMap<String, Risultato> cache = new ConcurrentHashMap<>();
Risultato r = cache.get(chiave);
if (r == null) {
    r = calcolaCostoso(chiave);
    cache.put(chiave, r);
}
```

<details>
<summary>Suggerimenti</summary>

- A, B, G: quante operazioni sulla mappa ci sono? Che cosa può succedere tra l’una e l’altra?
- C: il wrapper sincronizza ogni metodo: anche l’intero ciclo?
- D: che cosa succede se un altro consumatore estrae l’ultimo elemento tra `isEmpty()` e `take()`? E quando i produttori smettono di produrre?
- E: che cosa fa `add()` se la coda è piena?
- F: quanto costa ogni `add()` di una `CopyOnWriteArrayList`?

</details>

---

## Esercizio 10 – Il pool di connessioni

**Capitolo 4** · Codice · *Concetti: `Semaphore`, `BlockingQueue`, virtual thread, `tryAcquire` con timeout*

Un database accetta al massimo **5 connessioni** contemporanee, ma il programma deve eseguire **50 query**, ognuna in un virtual thread.

1. Scrivi la classe `PoolConnessioni` con:
   - un `Semaphore` da 5 permessi;
   - una coda (`ConcurrentLinkedQueue` o `ArrayBlockingQueue`) con 5 oggetti `Connessione` creati all’inizio;
   - `Connessione prendi()`, che acquisisce un permesso e poi estrae una connessione libera;
   - `void restituisci(Connessione c)`, che rimette la connessione in coda e rilascia il permesso.
2. Esegui le 50 query con `Executors.newVirtualThreadPerTaskExecutor()`. Ogni query prende una connessione, la usa per 100–300 ms e la restituisce in un `finally`.
3. Tieni con un `AtomicInteger` il numero di connessioni in uso e il **massimo** raggiunto: non deve mai superare 5.
4. Aggiungi `Connessione prendi(long ms)` che usa `tryAcquire` e restituisce `null` se non ottiene una connessione entro il tempo indicato. Rendi impaziente una query su tre (attesa massima 150 ms) e conta le rinunce.
5. Verifica che ogni connessione venga usata da **una sola query alla volta** (per esempio con un campo `AtomicBoolean inUso` nella connessione).

```java
class PoolConnessioni {
    private final Semaphore permessi = new Semaphore(5);
    private final Queue<Connessione> libere = new ConcurrentLinkedQueue<>();

    Connessione prendi() throws InterruptedException {
        permessi.acquire();
        return libere.poll();             // c'è sicuramente: abbiamo un permesso
    }
    void restituisci(Connessione c) {
        libere.offer(c);
        permessi.release();
    }
}
```

Output possibile:

```
query 3 usa conn-2 (in uso: 1)
query 1 usa conn-4 (in uso: 2)
...
query 27 rinuncia dopo 150 ms
...
Query eseguite: 44, rinunce: 6, massimo connessioni in uso: 5 ✔
```

**Domande**:

1. Perché in `prendi()` si chiama `poll()` **dopo** `acquire()` ed è sicuro che restituisca una connessione?
2. In `restituisci()` l’ordine `offer` e poi `release` è importante? Che cosa succederebbe invertendolo?
3. I thread sono 50 ma le connessioni 5: perché con i virtual thread questo non è un problema?
4. Come si potrebbe realizzare lo stesso pool usando **solo** una `ArrayBlockingQueue` (senza semaforo)?

---

[← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)
