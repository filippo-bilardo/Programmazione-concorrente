# Modulo 11 – Esercizi di livello intermedio ★★

> [← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)

Esercizi in cui bisogna riconoscere errori sottili e scegliere lo strumento di sincronizzazione adatto. Ognuno richiede da 40 a 90 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 03 | [Configurazione ricaricabile](#esercizio-03--configurazione-ricaricabile) | 1 | Codice |
| 04 | [Trova l’errore: visibilità](#esercizio-04--trova-lerrore-visibilità) | 1 | Teoria |
| 08 | [Filosofi a cena: cameriere e tutte o nessuna](#esercizio-08--filosofi-a-cena-cameriere-e-tutte-o-nessuna) | 2 | Codice |
| 09 | [Lettori-scrittori: misurare la starvation](#esercizio-09--lettori-scrittori-misurare-la-starvation) | 2 | Codice e misure |
| 13 | [Trova l’errore: lock e variabili atomiche](#esercizio-13--trova-lerrore-lock-e-variabili-atomiche) | 3 | Teoria |
| 14 | [Una cache con `ReadWriteLock`](#esercizio-14--una-cache-con-readwritelock) | 3 | Codice |
| 15 | [Generatore di identificativi e statistiche](#esercizio-15--generatore-di-identificativi-e-statistiche) | 3 | Codice |
| 19 | [Trova l’errore: semafori](#esercizio-19--trova-lerrore-semafori) | 4 | Teoria |
| 20 | [Ping, pong e tre giocatori](#esercizio-20--ping-pong-e-tre-giocatori) | 4 | Codice |


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 03 – Configurazione ricaricabile

**Capitolo 1** · Codice · *Concetti: oggetti immutabili, pubblicazione con `volatile`, coerenza*

Un server legge la propria configurazione da un file e la **ricarica** quando il file cambia, senza fermarsi. La configurazione contiene due valori legati tra loro: una `soglia` e un’`unita` che deve sempre corrispondere alla stessa versione. Per semplicità vale `unita = "v" + soglia`.

**Parte 1 – la versione sbagliata.** Usa un oggetto modificabile:

```java
class ConfigMutabile {
    volatile int soglia = 0;
    volatile String unita = "v0";
}
// ricaricatore:   cfg.soglia = v;  cfg.unita = "v" + v;
// lettori:        int s = cfg.soglia;  String u = cfg.unita;  coerente se u.equals("v" + s)
```

- Un thread *ricaricatore* aggiorna la configurazione 50 volte, una ogni 10 ms (versioni da 1 a 50).
- Quattro thread *lettori* leggono la configurazione in continuazione finché il ricaricatore non ha finito e contano le letture **incoerenti**.

**Parte 2 – la versione corretta.** Rendi la configurazione **immutabile** e sostituiscila in blocco:

```java
record Config(int soglia, String unita) {
    boolean coerente() { return unita.equals("v" + soglia); }
}
static volatile Config attuale = new Config(0, "v0");

// ricaricatore:  attuale = new Config(v, "v" + v);
// lettori:       Config c = attuale;  ... c.coerente() ...
```

Output possibile:

```
Oggetto modificabile:   letture incoerenti = 833
Record + volatile:      letture incoerenti = 0
```

**Domande**:

1. Nella parte 1 entrambi i campi sono `volatile`. Perché i lettori vedono comunque dati incoerenti?
2. Nella parte 2, perché il lettore deve copiare `attuale` in una variabile locale prima di usarlo, invece di scrivere `attuale.soglia()` e poi `attuale.unita()`?
3. Se più thread potessero modificare la configurazione partendo da quella attuale (per esempio “aumenta la soglia di 1”), basterebbe ancora `volatile`? Che cosa useresti?

---

## Esercizio 04 – Trova l’errore: visibilità

**Capitolo 1** · Teoria · *Concetti: `volatile`, pubblicazione sicura, fuga di `this`, double-checked locking*

Ogni frammento ha un problema legato alla visibilità o alla pubblicazione. Per ciascuno:

1. descrivi **che cosa può succedere** quando viene eseguito da più thread;
2. spiega la **causa** usando le regole del Java Memory Model;
3. scrivi la **correzione**.

```java
// A – il thread di salvataggio deve fermarsi quando chiuso diventa true
static boolean chiuso = false;
static void salvataggio() {
    while (!chiuso) { salvaSeModificato(); }
}

// B – contatore di visite di un sito
static volatile int visite = 0;
static void nuovaVisita() { visite++; }

// C – singleton pigro
static Risorsa istanza;
static Risorsa get() {
    if (istanza == null) {
        synchronized (Risorsa.class) {
            if (istanza == null) istanza = new Risorsa();
        }
    }
    return istanza;
}

// D – un ascoltatore che si registra da solo
class Ascoltatore {
    static final List<Ascoltatore> tutti = Collections.synchronizedList(new ArrayList<>());
    private final String nome;
    Ascoltatore(String nome) {
        tutti.add(this);           // altri thread scorrono "tutti" e chiamano notifica()
        this.nome = nome;
    }
    void notifica(String evento) { System.out.println(nome.toUpperCase() + ": " + evento); }
}

// E – lista condivisa
static volatile List<String> messaggi = new ArrayList<>();
static void aggiungi(String m) { messaggi.add(m); }   // chiamato da più thread

// F – inizializzazione una sola volta
static volatile boolean inizializzato = false;
static void avvia() {
    if (!inizializzato) {
        caricaDriver();            // deve essere eseguito UNA sola volta
        inizializzato = true;
    }
}
```

<details>
<summary>Suggerimenti</summary>

- Per ogni frammento chiediti: *c’è una relazione happens-before tra chi scrive e chi legge?*
- `volatile` rende visibile il **riferimento**, non le modifiche all’oggetto a cui punta.
- Un controlla-poi-agisci resta sbagliato anche se la variabile è `volatile`.

</details>

---

## Esercizio 08 – Filosofi a cena: cameriere e tutte o nessuna

**Capitolo 2** · Codice · *Concetti: prevenzione del deadlock, semaforo, monitor*

L’esempio 11 risolve i filosofi a cena con l’ordine delle risorse. Realizza le altre due soluzioni classiche. In entrambe, ogni filosofo pensa (5 ms), mangia (5–10 ms) e ripete per **10** pasti.

**Soluzione A – il cameriere.** Un cameriere permette a **al massimo 4** filosofi su 5 di sedersi insieme. Chi è seduto prende la forchetta sinistra e poi la destra con `synchronized`, come nella versione ingenua.

```java
class Cameriere {                     // un semaforo contatore (modulo 10, esercizio 13)
    private int liberi;
    Cameriere(int posti) { liberi = posti; }
    synchronized void siediti() throws InterruptedException { /* aspetta un posto */ }
    synchronized void alzati() { /* libera il posto e notifica */ }
}
```

**Soluzione B – tutte o nessuna.** Un monitor `Tavolo` assegna a un filosofo le **due** forchette in un’unica operazione: se anche una sola è occupata, il filosofo aspetta senza prenderne nessuna.

```java
class Tavolo {
    private final boolean[] occupata;
    Tavolo(int n) { occupata = new boolean[n]; }

    synchronized void prendiForchette(int i) throws InterruptedException {
        // aspetta finché la forchetta i o la (i+1) % n è occupata, poi prendile entrambe
    }
    synchronized void posaForchette(int i) {
        // libera le due forchette e notifica
    }
}
```

Per ogni soluzione verifica e stampa:

- che tutti i filosofi abbiano mangiato 10 volte (nessun deadlock);
- per A: il massimo di filosofi seduti insieme (deve essere 4);
- per B: che due filosofi **vicini** non mangino mai contemporaneamente.

Output possibile:

```
Soluzione A (cameriere):        pasti 10 10 10 10 10, massimo seduti insieme 4
Soluzione B (tutte o nessuna):  pasti 10 10 10 10 10, vicini a tavola insieme: 0 volte
```

**Domande**:

1. Quale condizione di Coffman rompe ciascuna soluzione?
2. Perché con 4 filosofi seduti almeno uno trova sempre entrambe le forchette libere?
3. La soluzione B può causare starvation di un filosofo? Descrivi uno scenario.

---

## Esercizio 09 – Lettori-scrittori: misurare la starvation

**Capitolo 2** · Codice e misure · *Concetti: politiche di priorità, starvation*

Il monitor dell’esempio 14 dà priorità agli scrittori. Qui confronti le due politiche **misurando** quanto aspettano gli scrittori.

1. Scrivi un monitor `Archivio` con un parametro `prioritaScrittori`:

   ```java
   synchronized void inizioLettura() throws InterruptedException {
       while (scrittoreAttivo || (prioritaScrittori && scrittoriInAttesa > 0)) wait();
       lettoriAttivi++;
   }
   ```

   e i metodi `fineLettura()`, `inizioScrittura()` (che incrementa e poi decrementa `scrittoriInAttesa`) e `fineScrittura()`.

2. Simula per **2 secondi**:
   - **6 lettori** che leggono in continuazione (ogni lettura dura 10 ms, poi 0–2 ms di pausa): le letture si sovrappongono;
   - **2 scrittori** che, 3 volte ciascuno, aspettano 200 ms e poi scrivono (5 ms).
3. Per ogni scrittura misura il tempo tra la chiamata a `inizioScrittura()` e l’ingresso effettivo, e stampa il **massimo**. Dopo 2 secondi i lettori smettono di leggere.
4. Esegui con `prioritaScrittori = false` e con `true`.

Output possibile:

```
Priorità ai lettori    : attesa massima di uno scrittore = 1812 ms, letture = 1086
Priorità agli scrittori: attesa massima di uno scrittore =   11 ms, letture = 1060
```

**Domande**:

1. Perché con la priorità ai lettori lo scrittore aspetta quasi fino alla fine della simulazione?
2. Il numero totale di letture cambia molto tra le due politiche? Perché?
3. In quale situazione la priorità agli scrittori potrebbe causare la starvation dei **lettori**?

---

## Esercizio 13 – Trova l’errore: lock e variabili atomiche

**Capitolo 3** · Teoria · *Concetti: schema lock/unlock, `tryLock`, `Condition`, variabili atomiche*

Ogni frammento contiene un errore nell’uso di lock espliciti o variabili atomiche. Per ciascuno spiega che cosa succede e scrivi la versione corretta.

```java
// A
lock.lock();
saldo -= importo;
if (saldo < 0) throw new IllegalStateException("saldo negativo");
lock.unlock();

// B
try {
    lock.lock();
    aggiorna();
} finally {
    lock.unlock();
}

// C
lock.tryLock();
try {
    aggiorna();
} finally {
    lock.unlock();
}

// D
lock.lock();
try {
    if (coda.isEmpty()) nonVuota.await();
    return coda.remove();
} finally {
    lock.unlock();
}

// E
private final ReentrantLock lock = new ReentrantLock();
void incrementa() {
    synchronized (lock) { valore++; }
}

// F
private final AtomicInteger postiLiberi = new AtomicInteger(10);
boolean prenota() {
    if (postiLiberi.get() > 0) {
        postiLiberi.decrementAndGet();
        return true;
    }
    return false;
}

// G
rw.readLock().lock();
try {
    if (!cache.containsKey(k)) {
        rw.writeLock().lock();
        try { cache.put(k, carica(k)); } finally { rw.writeLock().unlock(); }
    }
    return cache.get(k);
} finally {
    rw.readLock().unlock();
}
```

---

## Esercizio 14 – Una cache con `ReadWriteLock`

**Capitolo 3** · Codice · *Concetti: `ReentrantReadWriteLock`, doppio controllo, upgrade impossibile*

Una **cache** conserva i risultati di operazioni lente (letture da disco, interrogazioni a un server) per non ripeterle. Viene letta moltissimo e scritta solo quando manca un valore: è il caso ideale per un `ReentrantReadWriteLock`.

1. Completa la classe generica:

   ```java
   class Cache<K, V> {
       private final Map<K, V> mappa = new HashMap<>();
       private final ReentrantReadWriteLock rw = new ReentrantReadWriteLock();
       private final Function<K, V> caricatore;          // l'operazione lenta

       Cache(Function<K, V> caricatore) { this.caricatore = caricatore; }

       V get(K chiave) {
           // 1) con il lock di LETTURA: se il valore c'è, restituiscilo
           // 2) altrimenti rilascia il lock di lettura e prendi quello di SCRITTURA
           // 3) RICONTROLLA: un altro thread potrebbe averlo caricato nel frattempo
           // 4) se manca ancora, caricalo e inseriscilo
       }
   }
   ```

2. Il caricatore impiega 50 ms e conta quante volte viene chiamato.
3. Otto thread chiedono 200 volte ciascuno una chiave casuale tra 0 e 19. Verifica che ogni chiave venga caricata **una sola volta** (20 caricamenti in tutto) e conta le richieste soddisfatte dalla cache.
4. Dimostra che l’*upgrade* non funziona: tenendo il lock di lettura, prova a prendere quello di scrittura con `tryLock(500, MILLISECONDS)` e stampa il risultato.

Output possibile:

```
1600 richieste in 1013 ms: 20 caricamenti (attesi 20), 1577 successi in cache
Upgrade da lettura a scrittura riuscito? false
```

**Domande**:

1. Che cosa succederebbe senza il secondo controllo del passo 3?
2. Perché il passo 4 usa `tryLock` con un timeout? Che cosa succederebbe con `lock()`?
3. Durante il caricamento (50 ms) i lettori di **altre** chiavi già presenti sono bloccati? È un problema? Come si potrebbe migliorare?

---

## Esercizio 15 – Generatore di identificativi e statistiche

**Capitolo 3** · Codice · *Concetti: `AtomicLong`, `compareAndSet`, `accumulateAndGet`, `LongAdder`*

**Parte 1 – identificativi unici.** Un server assegna a ogni richiesta un identificativo numerico progressivo. Quattro thread chiedono 250.000 identificativi ciascuno.

- Versione sbagliata: `long id = ultimo.get() + 1; ultimo.set(id);`
- Versione corretta: `long id = ultimo.incrementAndGet();`

Conta i **duplicati** in entrambe le versioni. Per non introdurre altra sincronizzazione, ogni thread salva i propri identificativi in un proprio array. Dopo `join()` il `main` li controlla tutti con un array di contatori:

```java
int[] visti = new int[TOTALE + 1];
int duplicati = 0;
for (long[] riga : presi) for (long v : riga) if (visti[(int) v]++ > 0) duplicati++;
```

**Parte 2 – statistiche dei tempi di risposta.** Quattro thread simulano 100.000 richieste ciascuno, con tempi di risposta casuali tra 5 e 500 ms. Raccogli senza alcun lock:

- numero di richieste e somma dei tempi con `LongAdder`;
- tempo minimo e massimo con `AtomicInteger.accumulateAndGet(tempo, Math::min)` e `Math::max`.

Stampa numero di richieste, tempo medio, minimo e massimo.

Output possibile:

```
get() + set():       duplicati = 163165
incrementAndGet():   duplicati = 0
Richieste 400000, tempo medio 252.0 ms, minimo 5 ms, massimo 499 ms
```

**Domande**:

1. Scrivi il metodo `long prossimoId()` usando **solo** `get()` e `compareAndSet()` (un ciclo CAS).
2. Perché per gli identificativi non si può usare `LongAdder`?
3. Il tempo medio è calcolato come `somma.sum() / richieste.sum()`. Se lo calcolassi **mentre** i thread lavorano, sarebbe esatto? Perché?

---

## Esercizio 19 – Trova l’errore: semafori

**Capitolo 4** · Teoria · *Concetti: schema acquire/release, permessi, ordine delle acquire, rientranza*

Ogni frammento contiene un errore nell’uso dei semafori. Per ciascuno spiega che cosa succede durante l’esecuzione e scrivi la versione corretta.

```java
// A – al massimo 5 download contemporanei
Semaphore download = new Semaphore(5);
void scarica(String url) throws Exception {
    download.acquire();
    salvaSuDisco(leggi(url));            // può lanciare IOException
    download.release();
}

// B – un thread aspetta che la configurazione sia caricata
Semaphore caricata = new Semaphore(1);
// thread di caricamento:   carica(); caricata.release();
// thread di lavoro:        caricata.acquire(); usaConfigurazione();

// C – mutua esclusione con un semaforo binario
Semaphore mutex = new Semaphore(1);
void aggiungi(Nodo n) throws InterruptedException {
    mutex.acquire();
    try {
        lista.add(n);
        if (n.haFigli()) for (Nodo f : n.figli()) aggiungi(f);
    } finally {
        mutex.release();
    }
}

// D – buffer limitato
void inserisci(int x) throws InterruptedException {
    mutex.acquire();
    postiLiberi.acquire();
    buffer.add(x);
    mutex.release();
    elementi.release();
}

// E – tentativo con timeout
if (!permessi.tryAcquire(1, TimeUnit.SECONDS)) {
    System.out.println("occupato");
}
try {
    usaLaRisorsa();
} finally {
    permessi.release();
}
```

<details>
<summary>Suggerimenti</summary>

- A: che cosa succede ai permessi dopo cinque eccezioni?
- B: il thread di lavoro aspetta davvero il caricamento?
- C: il semaforo sa chi lo ha preso?
- D: che cosa succede quando il buffer è pieno?
- E: quanti permessi ci sono dopo un tentativo fallito?

</details>

---

## Esercizio 20 – Ping, pong e tre giocatori

**Capitolo 4** · Codice · *Concetti: semafori di segnalazione, turni, ordine imposto*

Due thread devono stampare `ping` e `pong` **alternati**, 10 volte ciascuno, cominciando sempre da `ping`, qualunque sia l’ordine in cui vengono avviati.

1. Risolvi il problema con **due semafori**, `turnoPing` e `turnoPong`. Scegli con attenzione i valori iniziali.
2. Avvia i thread in ordine inverso (prima `pong`, poi `ping`) e aggiungi una pausa casuale di 0–50 ms prima di ogni stampa: l’output deve restare identico.
3. Estendi a **tre giocatori**, `ping`, `pong` e `pang`, sempre in quest’ordine.
4. Ora cambia regola: `ping` e `pong` possono essere stampati in qualunque ordine, ma **dopo ogni coppia** deve comparire `---`, stampato da un terzo thread arbitro. Usa i semafori per far aspettare all’arbitro **entrambi** i giocatori e ai giocatori l’arbitro.

```java
Semaphore turnoPing = new Semaphore(?);
Semaphore turnoPong = new Semaphore(?);

Thread ping = new Thread(() -> {
    for (int i = 0; i < 10; i++) {
        // aspetta il proprio turno, stampa, passa il turno
    }
});
```

Output atteso (punto 1):

```
ping
pong
ping
pong
...
```

Output possibile (punto 4):

```
pong
ping
---
ping
pong
---
...
```

**Domande**:

1. Quali valori iniziali hai dato ai semafori? Che cosa succede se li inizializzi entrambi a 1? E entrambi a 0?
2. Perché con un `ReentrantLock` non si potrebbe risolvere il punto 1 nello stesso modo?
3. Nel punto 4, come fa l’arbitro ad aspettare **due** segnali? Si potrebbe usare un solo semaforo con `acquire(2)`?

---

[← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)
