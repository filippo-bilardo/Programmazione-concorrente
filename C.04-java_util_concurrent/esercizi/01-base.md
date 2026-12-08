# Modulo 11 – Esercizi di livello base ★

> [Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)

Esercizi per prendere confidenza con gli strumenti di `java.util.concurrent`: un pool di thread con i suoi `Future`, una `ConcurrentHashMap` aggiornata da più thread, un `CountDownLatch`. Ognuno richiede da 20 a 45 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 01 | [Download simulati](#esercizio-01--download-simulati) | 1 | Codice |
| 06 | [Conteggio delle parole](#esercizio-06--conteggio-delle-parole) | 3 | Codice |
| 09 | [L’avvio dei servizi](#esercizio-09--lavvio-dei-servizi) | 4 | Codice |

**Come consegnare**: per gli esercizi di codice un file `NN-nome_esercizio.java` che si esegue con `java NN-nome_esercizio.java` (vedi [come eseguire gli esempi](../../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi)); per quelli di teoria un breve testo con le risposte motivate.


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 01 – Download simulati

**Capitolo 1** · Codice · *Concetti: `ExecutorService`, `Callable`, `Future`, chiusura del pool*

Nel [modulo 8](../../C.01-java_thread/esercizi/01-base.md#esercizio-02--cinque-download) i download erano eseguiti da un thread ciascuno. Ora li affidiamo a un pool.

1. Scrivi un metodo `Callable<Integer> download(String file)` che simula lo scaricamento di un file: aspetta un tempo casuale tra 200 e 1000 ms, stampa `fine <file> (<ms> ms, <thread>)` e restituisce la dimensione del file in KB (un numero casuale tra 100 e 5000).
2. Nel `main` crea un pool fisso di **3 thread** e invia **10 download** con `submit()`, conservando i `Future` in una lista.
3. Solo **dopo** aver inviato tutti i download, raccogli i risultati con `get()` e stampa la dimensione totale e il tempo impiegato.
4. Chiudi il pool correttamente con `shutdown()` e `awaitTermination()`.
5. Ripeti la misura con un pool di 1 thread e con un pool di 10 thread, e annota i tempi.

```java
static Callable<Integer> download(String file) {
    return () -> {
        int ms = ThreadLocalRandom.current().nextInt(200, 1001);
        Thread.sleep(ms);
        // stampa e restituisci la dimensione
    };
}
```

Output possibile:

```
fine file-02.zip (231 ms, pool-1-thread-2)
fine file-01.zip (547 ms, pool-1-thread-1)
fine file-04.zip (312 ms, pool-1-thread-2)
...
Scaricati 10 file, 27416 KB in 2290 ms con 3 thread
```

**Domande**:

1. Quali nomi di thread compaiono nell’output? Perché solo quelli?
2. Che tempi hai misurato con 1, 3 e 10 thread? Spiega la differenza.
3. Che cosa succede se togli `shutdown()`?
4. Che cosa cambia se chiami `get()` subito dopo ogni `submit()`, dentro lo stesso ciclo? Prova e misura.

---

## Esercizio 06 – Conteggio delle parole

**Capitolo 3** · Codice · *Concetti: `ConcurrentHashMap`, `merge`, divisione del lavoro, executor*

Un programma deve contare quante volte compare ogni parola in un gruppo di testi, usando un thread del pool per ogni testo e **una sola mappa condivisa**.

1. Prepara almeno 4 testi (stringhe lunghe, oppure file letti con `Files.readString`). Per avere numeri interessanti puoi generarli ripetendo frasi.
2. Per ogni testo invia al pool un compito che divide il testo in parole (`testo.toLowerCase().split("\\W+")`) e aggiorna la mappa condivisa.
3. Scrivi **due** versioni del conteggio sulla stessa `ConcurrentHashMap<String, Integer>`:
   - **A**: con `get()` e `put()`;
   - **B**: con `merge(parola, 1, Integer::sum)`.
4. Per ciascuna versione stampa il numero totale di parole contate e confrontalo con quello vero (contato in sequenza).
5. Stampa le **10 parole più frequenti** in ordine decrescente.

```java
ConcurrentHashMap<String, Integer> conteggi = new ConcurrentHashMap<>();
ExecutorService pool = Executors.newFixedThreadPool(4);
for (String testo : testi) {
    pool.execute(() -> {
        for (String p : testo.toLowerCase().split("\\W+")) {
            // versione A oppure B
        }
    });
}
```

Output possibile:

```
Versione A (get + put):  412337 parole contate su 480000  ✘
Versione B (merge):      480000 parole contate su 480000  ✔
Le 10 parole più frequenti:
   1. il        48000
   2. thread    36000
   ...
```

**Domande**:

1. La mappa è una `ConcurrentHashMap`: perché la versione A perde comunque dei conteggi?
2. Che cosa fa esattamente `merge(parola, 1, Integer::sum)` quando la parola non c’è ancora? E quando c’è?
3. Con un solo thread nel pool la versione A darebbe il risultato giusto? Perché?
4. Come ordineresti le voci della mappa per valore decrescente con gli stream?

---

## Esercizio 09 – L’avvio dei servizi

**Capitolo 4** · Codice · *Concetti: `CountDownLatch`, `await` con timeout, `countDown()` nel `finally`*

Un’applicazione, all’avvio, inizializza tre servizi in parallelo: **database**, **cache** e **rete**. Il programma principale deve iniziare a rispondere agli utenti solo quando **tutti e tre** sono pronti, ma non vuole aspettare più di **2 secondi**.

1. Ogni servizio è un compito eseguito da un executor: impiega un tempo casuale tra 300 e 1500 ms a inizializzarsi, stampa `<servizio> pronto` e segnala la fine con `countDown()` su un `CountDownLatch(3)`.
2. Il `main` aspetta con `await(2, TimeUnit.SECONDS)`: se tutti i servizi sono pronti stampa `Applicazione avviata in <ms> ms`, altrimenti stampa `Avvio fallito: servizi non pronti` e il valore di `getCount()`.
3. Fai fallire a caso il servizio di rete (per esempio con probabilità 1/3 lancia una `RuntimeException`). Verifica che il `main` non resti bloccato: il `countDown()` deve essere in un `finally`, e un flag (`AtomicBoolean`) deve registrare l’errore.
4. Aggiungi un secondo latch, `CountDownLatch(1)`, che fa partire i tre servizi **nello stesso istante** dopo che il `main` ha stampato `Avvio dei servizi...`.

```java
CountDownLatch pronti = new CountDownLatch(3);
AtomicBoolean errore = new AtomicBoolean(false);

Runnable servizio(String nome) {
    return () -> {
        try {
            // inizializzazione simulata
            System.out.println(nome + " pronto");
        } catch (RuntimeException e) {
            errore.set(true);
        } finally {
            pronti.countDown();
        }
    };
}
```

Output possibile:

```
Avvio dei servizi...
cache pronto
database pronto
rete: ERRORE di inizializzazione
Avvio fallito: almeno un servizio ha dato errore
```

**Domande**:

1. Perché `countDown()` deve stare nel `finally`? Che cosa succede, senza `finally`, quando la rete fallisce?
2. Il latch può distinguere un servizio pronto da uno fallito? Come lo hai fatto tu?
3. Come risolveresti lo stesso problema con tre `Future` e `get()`? E con `CompletableFuture.allOf()`?

---

[Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)
