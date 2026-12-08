# Modulo 10 – Esercizi di livello avanzato ★★★

> [← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)

Esercizi che richiedono di progettare la sincronizzazione, fare misure e interpretarle. Ognuno richiede da una a due ore; consegna anche una breve relazione con i risultati e le risposte alle domande. Il progetto finale è pensato per un lavoro di gruppo di più giorni.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 05 | [False sharing: misure](#esercizio-05--false-sharing-misure) | 1 | Codice e misure |
| 10 | [Un negozio con più barbieri](#esercizio-10--un-negozio-con-più-barbieri) | 2 | Codice |
| 11 | [L’incrocio a quattro quadranti](#esercizio-11--lincrocio-a-quattro-quadranti) | 2 | Codice |
| 16 | [Trasferimenti con `tryLock`](#esercizio-16--trasferimenti-con-trylock) | 3 | Codice e misure |
| 17 | [Uno stack lock-free](#esercizio-17--uno-stack-lock-free) | 3 | Codice |
| 21 | [Il barbiere addormentato con i semafori](#esercizio-21--il-barbiere-addormentato-con-i-semafori) | 4 | Codice |
| – | [Progetto di fine modulo: il magazzino automatizzato](#progetto-di-fine-modulo-il-magazzino-automatizzato) | 1–3 | Progetto |


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 05 – False sharing: misure

**Capitolo 1** · Codice e misure · *Concetti: linee di cache, padding, accumulo locale*

Due thread incrementano 50 milioni di volte ciascuno un **proprio** contatore: non c’è nessun dato condiviso. Misura quanto il programma rallenta se i due contatori stanno vicini in memoria.

**Parte 1 – distanza nell’array.** Usa un `AtomicLongArray` di 64 celle. Il primo thread incrementa la cella 0, il secondo la cella `d`, con `d` = 1, 2, 4, 8, 16:

```java
AtomicLongArray a = new AtomicLongArray(64);
// thread 1:
for (long i = 0; i < GIRI; i++) a.setOpaque(0, a.getPlain(0) + 1);
// thread 2:
for (long i = 0; i < GIRI; i++) a.setOpaque(d, a.getPlain(d) + 1);
```

`setOpaque` obbliga a scrivere ogni incremento in memoria, senza le barriere più costose di una scrittura `volatile`. Ogni cella è un `long` da 8 byte, quindi `d = 8` corrisponde a 64 byte, la dimensione tipica di una linea di cache.

**Parte 2 – oggetti con e senza padding.** Confronta due oggetti con un campo `volatile long valore`, creati uno dopo l’altro, senza e con 7 campi `long` di riempimento:

```java
static class Contatore { volatile long valore; }
static class ContatorePaddato extends Contatore { long p1, p2, p3, p4, p5, p6, p7; }
```

**Parte 3 – accumulo locale.** Ogni thread incrementa una variabile **locale** e scrive il risultato una sola volta alla fine.

Riporta i tempi in una tabella (esegui una misura di riscaldamento prima delle altre):

| Prova | Tempo (ms) |
| --- | --- |
| Distanza 1 (8 byte) | |
| Distanza 2, 4, 8, 16 | |
| Oggetti senza padding | |
| Oggetti con padding | |
| Accumulo locale | |

Output possibile (il risultato dipende molto dal processore):

```
Oggetti senza padding:  1403 ms
Oggetti con padding:     281 ms
Accumulo locale:          38 ms
```

**Domande**:

1. A partire da quale distanza il tempo smette di diminuire? Che cosa ti dice sulla dimensione della linea di cache del tuo processore?
2. Perché l’accumulo locale è di gran lunga il più veloce?
3. Il false sharing può far ottenere un risultato **sbagliato**? Perché?
4. La JVM può riordinare i campi di un oggetto. Perché questo rende il padding “a mano” poco affidabile? (Cerca l’annotazione `@Contended`.)

---

## Esercizio 10 – Un negozio con più barbieri

**Capitolo 2** · Codice · *Concetti: problema del barbiere addormentato, monitor, statistiche*

Generalizza l’esempio 15: il salone ha **3 barbieri**, **5 sedie** in sala d’attesa e arrivano **30 clienti** a 10–70 ms l’uno dall’altro.

Requisiti:

1. Un cliente che trova la sala piena se ne va; altrimenti si siede e aspetta, **senza consumare CPU**, finché il suo taglio non è **finito**.
2. Ogni barbiere prende il primo cliente in coda; se non ce ne sono, dorme.
3. Il taglio dura 100–200 ms e va eseguito **fuori** dal lock.
4. A fine giornata (tutti i clienti serviti o andati via) i barbieri vengono fermati con `interrupt()`.
5. Statistiche finali:
   - clienti serviti e andati via (la somma deve essere 30);
   - tagli fatti da ciascun barbiere;
   - massimo di tagli contemporanei (deve essere ≤ 3);
   - tempo medio di attesa dei clienti serviti.

Struttura suggerita:

```java
class Salone {
    private final int sedie;
    private final Queue<Integer> sala = new ArrayDeque<>();   // clienti in attesa
    private final Set<Integer> inServizio = new HashSet<>();  // clienti sulla poltrona

    void entra(int cliente)                                  { /* thread cliente */ }
    synchronized int prossimoCliente() throws InterruptedException { /* thread barbiere */ }
    synchronized void taglioFinito(int cliente)              { /* thread barbiere */ }
}
```

Output possibile:

```
Serviti: 27, andati via: 3 (totale 30)
Tagli per barbiere: [9, 9, 9]
Massimo di tagli contemporanei: 3 (≤ 3)
Attesa media dei clienti serviti: 297 ms
```

**Domande**:

1. Su quale condizione aspetta il cliente? Perché non basta aspettare di essere tolto dalla sala?
2. Perché qui serve `notifyAll()` e non `notify()`? Indica quali thread possono essere in attesa sullo stesso monitor.
3. Come cambiano serviti e attesa media con 2 o 5 barbieri? Prova e riporta i risultati.

---

## Esercizio 11 – L’incrocio a quattro quadranti

**Capitolo 2** · Codice · *Concetti: deadlock in un sistema reale, ordine globale delle risorse*

Un incrocio è diviso in quattro quadranti numerati da 0 a 3, ognuno protetto da un lock: un solo veicolo per quadrante. Un’auto che arriva dalla direzione `d` per andare dritta attraversa due quadranti: prima `d`, poi `(d + 1) % 4`.

```
          │ ↓ │
        ──┼───┼──
        → │ 0 │ 1 │
        ──┼───┼───┼──
          │ 3 │ 2 │ ←
        ──┼───┼───┼──
              │ ↑ │
```

1. Quattro thread, uno per direzione, fanno passare **20 auto** ciascuno. Ogni auto:

   ```java
   synchronized (quadrante[primo]) {
       pausa(10);                        // avanza nel primo quadrante
       synchronized (quadrante[secondo]) {
           pausa(5);                     // attraversa
           passate.incrementAndGet();
       }
   }
   ```

2. **Versione ingenua**: `primo = d`, `secondo = (d + 1) % 4`. Rendi i thread daemon, aspetta al massimo 5 secondi e stampa quante auto sono passate e quante direzioni sono rimaste bloccate.
3. **Versione corretta**: ogni auto prende prima il quadrante con il numero **minore**. Verifica che passino tutte le 80 auto.

Output atteso:

```
Versione ingenua:  auto passate 0 su 80 → DEADLOCK, 4 direzioni bloccate
Ordine globale:    auto passate 80 su 80 → nessun deadlock
```

**Domande**:

1. Disegna il grafo di attesa del deadlock della versione ingenua.
2. Nella versione corretta, quale direzione cambia l’ordine dei quadranti?
3. Nella realtà gli incroci evitano il problema in altri modi (semafori, precedenza a destra, rotatorie). A quale condizione di Coffman corrisponde ciascuno?
4. Estensione: aggiungi le svolte a sinistra, che attraversano **tre** quadranti. L’ordine globale funziona ancora?

---

## Esercizio 16 – Trasferimenti con `tryLock`

**Capitolo 3** · Codice e misure · *Concetti: `tryLock`, backoff casuale, confronto di strategie*

L’esempio 10 evita il deadlock nei trasferimenti bancari con un **ordine globale** dei lock. Qui usi una strategia diversa: **`tryLock`** con rinuncia e nuovo tentativo.

1. Ogni conto ha il proprio `ReentrantLock`:

   ```java
   static class Conto {
       final int numero;
       final ReentrantLock lock = new ReentrantLock();
       long saldo = 1000;             // protetto da lock
   }
   ```

2. Scrivi `conTryLock(da, a, importo)`. Prendi il lock di `da`, poi **prova** a prendere quello di `a` con `tryLock()`. Se non ci riesci, rilascia `da`, conta un tentativo fallito, aspetta un tempo **casuale** (per esempio 1–50 µs con `LockSupport.parkNanos`) e riprova.
3. Scrivi `conOrdine(da, a, importo)` con l’ordine globale, come nell’esempio 10, ma con i `ReentrantLock`.
4. Con 5 conti, 4 cassieri e 100.000 trasferimenti casuali per cassiere, confronta le due strategie: tempo, tentativi falliti e totale finale (deve restare 5.000).

Output possibile:

```
tryLock       :   52 ms, totale 5000 (atteso 5000), tentativi falliti 449
ordine globale:   46 ms, totale 5000 (atteso 5000), tentativi falliti 0
```

**Domande**:

1. Che cosa succede se togli l’attesa casuale, oppure la sostituisci con un’attesa fissa? Prova e descrivi.
2. In quali situazioni l’ordine globale **non** è applicabile e `tryLock` diventa necessario? (Pensa a un thread che non sa in anticipo quali lock gli serviranno.)
3. Ripeti la misura con 50 conti invece di 5. Come cambiano i tentativi falliti? Perché?

---

## Esercizio 17 – Uno stack lock-free

**Capitolo 3** · Codice · *Concetti: Compare-And-Swap, algoritmi lock-free, `AtomicReference`*

Lo **stack di Treiber** (1986) è una pila che più thread possono usare **senza lock**. È una lista collegata in cui la cima è un `AtomicReference`.

```
cima ──> [ 5 | ●─]──> [ 3 | ●─]──> [ 8 | null ]
```

1. Completa la classe:

   ```java
   class StackTreiber<T> {
       private static class Nodo<T> {
           final T valore;
           final Nodo<T> successivo;
           Nodo(T valore, Nodo<T> successivo) { this.valore = valore; this.successivo = successivo; }
       }

       private final AtomicReference<Nodo<T>> cima = new AtomicReference<>();

       void push(T valore) {
           // ciclo: leggi la cima, crea un nodo che punta alla cima,
           // prova a sostituire la cima con compareAndSet; se fallisce riprova
       }

       T pop() {
           // ciclo: leggi la cima; se è null restituisci null;
           // prova a sostituirla con cima.successivo; se riesci restituisci il valore
       }
   }
   ```

2. Aggiungi un contatore (atomico) dei CAS falliti.
3. Test:
   - quattro thread fanno `push` dei numeri da 1 a 100.000;
   - dopo `join()`, quattro thread fanno `pop` finché la pila non è vuota, contando gli elementi tolti e sommandoli;
   - verifica che siano stati tolti 400.000 elementi e che la somma sia 4 × 100.000 × 100.001 / 2.

Output possibile:

```
Elementi tolti: 400,000 (attesi 400,000)
Somma: 20,000,200,000 (attesa 20,000,200,000) → OK
CAS falliti e ripetuti: 109,196
```

**Domande**:

1. Perché il nodo ha campi `final`? Che cosa potrebbe succedere se `successivo` venisse modificato dopo la creazione?
2. Descrivi il **problema ABA** per questo stack. Perché in Java, grazie al garbage collector, non si presenta in questo programma, mentre in C sì?
3. Confronta i tempi con una pila protetta da `synchronized` (`ArrayDeque` + metodi `synchronized`). Quale è più veloce sulla tua macchina?

---

## Esercizio 21 – Il barbiere addormentato con i semafori

**Capitolo 4** · Codice · *Concetti: soluzione di Dijkstra con tre semafori, rinuncia, sezione critica breve*

Nel [capitolo 2](../02-problemi_classici.md#211-il-barbiere-addormentato) hai visto il problema del barbiere addormentato, e l’[esempio 15](../esempi/15-barbiere_addormentato.java) lo risolve con un monitor. La soluzione originale di Dijkstra usa invece **tre semafori** e un contatore:

| Nome | Tipo | Valore iniziale | Significato |
| --- | --- | --- | --- |
| `clienti` | `Semaphore` | 0 | Clienti in attesa: il barbiere dorme in `clienti.acquire()` |
| `barbiere` | `Semaphore` | 0 | Il barbiere è pronto: il cliente aspetta in `barbiere.acquire()` |
| `mutex` | `Semaphore` | 1 | Protegge il contatore `inAttesa` |
| `inAttesa` | `int` | 0 | Clienti seduti in sala d’attesa |

```
barbiere, all'infinito:               cliente:
  clienti.acquire()   // dorme          mutex.acquire()
  mutex.acquire()                       if (inAttesa < SEDIE) {
  inAttesa--                                inAttesa++
  barbiere.release()  // "tocca a te"       clienti.release()     // sveglia il barbiere
  mutex.release()                           mutex.release()
  taglia()                                  barbiere.acquire()    // aspetta il suo turno
                                            fattiTagliare()
                                        } else {
                                            mutex.release()
                                            vaiVia()
                                        }
```

1. Realizza la soluzione con **3 sedie** e **15 clienti** che arrivano a 50–150 ms l’uno dall’altro; un taglio dura 200–400 ms.
2. Conta (in modo thread-safe) i clienti serviti e quelli che sono andati via, e verifica che la somma sia 15.
3. Quando tutti i clienti sono stati gestiti, ferma il barbiere in modo pulito con `interrupt()`: il programma deve terminare.
4. Aggiungi **un secondo barbiere**: quali parti del codice devi cambiare?

Output possibile:

```
Cliente 1 si siede (in attesa: 1)
Barbiere: taglio il cliente 1
Cliente 2 si siede (in attesa: 1)
Cliente 3 si siede (in attesa: 2)
Cliente 4 si siede (in attesa: 3)
Cliente 5 trova la sala piena e se ne va
...
Serviti: 11, andati via: 4, totale: 15 ✔
```

**Domande**:

1. Perché nel cliente `mutex.release()` deve venire **prima** di `barbiere.acquire()`? Che cosa succederebbe invertendo le due righe?
2. Perché il barbiere fa `clienti.acquire()` **fuori** dal mutex?
3. Il valore del semaforo `clienti` è sempre uguale a `inAttesa`? Motiva la risposta.
4. Confronta questa soluzione con quella con il monitor dell’esempio 15: quale trovi più leggibile? Quale è più facile da sbagliare?

---

## Progetto di fine modulo: il magazzino automatizzato

Il progetto mette insieme gli argomenti del modulo. È pensato per essere svolto in gruppo e valutato.

### Specifica

Un magazzino automatizzato ha **10 scaffali**, ognuno con una quantità di pezzi (all’inizio 100 per scaffale, 1.000 in tutto).

1. **Robot spostatori** (4 thread): ripetutamente scelgono due scaffali a caso e spostano un numero casuale di pezzi (1–10) dall’uno all’altro, se disponibili. Ogni scaffale ha il **proprio lock**. Gli spostamenti non devono mai causare deadlock.
2. **Robot di consegna** (2 thread): prelevano ordini da una coda di ordini (buffer limitato con `ReentrantLock` e due `Condition`). Ogni ordine chiede *k* pezzi da **tre scaffali diversi**; il robot deve prenderli tutti insieme (tutte o nessuna) entro 200 ms, altrimenti rimette l’ordine in coda.
3. **Generatore di ordini** (1 thread): crea 200 ordini e li inserisce nella coda.
4. **Inventario** (1 thread): ogni 100 ms legge la quantità di tutti gli scaffali e verifica che il totale sia uguale a `1000 − pezzi consegnati`. Non deve mai vedere un totale sbagliato.
5. **Pannello di controllo**: la configurazione (velocità dei robot, pausa tra gli spostamenti) è un oggetto immutabile pubblicato con un riferimento `volatile` e può essere cambiata a metà simulazione.
6. **Statistiche** senza lock (variabili atomiche, `LongAdder`): spostamenti, consegne, ordini rimessi in coda, tentativi `tryLock` falliti.
7. **Arresto ordinato**: un flag `volatile` e `interrupt()` fermano tutti i robot; alla fine si stampano statistiche e totale.

### Strumenti da usare

| Parte | Strumento |
| --- | --- |
| Spostamenti tra scaffali | `ReentrantLock` per scaffale e **ordine globale** dei lock |
| Consegne su tre scaffali | `tryLock(timeout)` con rinuncia e backoff casuale |
| Coda degli ordini | `ReentrantLock` + `Condition` `nonPiena` / `nonVuota` |
| Inventario coerente | Tutti i lock degli scaffali in ordine, oppure un `ReentrantReadWriteLock` globale |
| Configurazione | `record` immutabile + campo `volatile` |
| Statistiche | `AtomicLong`, `LongAdder` |
| Diagnosi | Thread con nome; controllo periodico con `ThreadMXBean.findDeadlockedThreads()` |

### Fasi consigliate

1. Disegna i thread, le risorse e, per ogni dato condiviso, lo strumento che lo protegge.
2. Realizza scaffali e robot spostatori; verifica con l’inventario che il totale resti 1.000.
3. Aggiungi la coda degli ordini e il generatore.
4. Aggiungi i robot di consegna con `tryLock`; verifica che non ci siano deadlock né livelock.
5. Aggiungi pannello di controllo, statistiche e arresto ordinato.
6. Esegui almeno 20 volte e prova a provocare apposta un deadlock (togliendo l’ordine dei lock) per verificare che il controllo con `ThreadMXBean` lo trovi.

### Estensioni

- Una **politica di priorità**: gli ordini urgenti vanno prima degli altri.
- Confronto delle prestazioni tra inventario con tutti i lock e con `ReentrantReadWriteLock` globale.
- Scaffali con capacità massima (uno spostamento verso uno scaffale pieno deve aspettare o rinunciare).

### Criteri di valutazione

| Criterio | Peso |
| --- | --- |
| Correttezza: totale sempre coerente, nessun deadlock o livelock, il programma termina | 35% |
| Uso corretto di `ReentrantLock`, `Condition`, `tryLock`, `volatile` e variabili atomiche | 25% |
| Progettazione: ogni dato condiviso ha una politica di sincronizzazione documentata | 20% |
| Leggibilità, nomi dei thread, log | 10% |
| Relazione con diagramma, misure e analisi | 10% |

---

[← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)
