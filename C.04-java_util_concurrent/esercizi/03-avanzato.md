# Modulo 11 – Esercizi di livello avanzato ★★★

> [← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)

Esercizi che richiedono di progettare un programma parallelo, fare misure e interpretarle. Ognuno richiede da una a due ore; consegna anche una breve relazione con i risultati e le risposte alle domande. Il progetto finale è pensato per un lavoro di gruppo di più giorni.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 05 | [Merge sort con Fork/Join](#esercizio-05--merge-sort-con-forkjoin) | 2 | Codice e misure |
| 11 | [Il gioco della vita in parallelo](#esercizio-11--il-gioco-della-vita-in-parallelo) | 4 | Codice e misure |
| – | [Progetto di fine modulo: il motore di ricerca della biblioteca](#progetto-di-fine-modulo-il-motore-di-ricerca-della-biblioteca) | 1–4 | Progetto |


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 05 – Merge sort con Fork/Join

**Capitolo 2** · Codice e misure · *Concetti: `RecursiveAction`, `fork`/`compute`/`join`, soglia, speedup*

Il **merge sort** è il tipico algoritmo *divide et impera*: divide l’array in due metà, le ordina (ricorsivamente) e poi le **fonde**. Le due metà sono indipendenti, quindi si possono ordinare in parallelo.

1. Scrivi la versione sequenziale `mergeSort(int[] a, int[] tmp, int da, int a)` con il metodo `fondi(...)`.
2. Scrivi la versione parallela come `RecursiveAction`:
   - se il pezzo è più corto di una `SOGLIA`, ordinalo in sequenza (con il tuo merge sort o con `Arrays.sort`);
   - altrimenti crea due sotto-compiti per le due metà, eseguili con `invokeAll(sinistra, destra)` (oppure `fork` / `compute` / `join`) e poi fondi i risultati.
3. Ordina un array di **10 milioni** di interi casuali con:
   - il merge sort sequenziale;
   - il merge sort con Fork/Join;
   - `Arrays.sort` e `Arrays.parallelSort` (che usa proprio Fork/Join).
   Verifica che tutti i risultati siano ordinati e uguali.
4. Ripeti ogni misura almeno 5 volte e riporta la mediana in una tabella.
5. Prova soglie diverse (1.000, 10.000, 100.000, 1.000.000) e trova la migliore sul tuo computer.

```java
class OrdinaInParallelo extends RecursiveAction {
    static final int SOGLIA = 10_000;
    final int[] v, tmp;
    final int da, a;                     // intervallo [da, a)

    @Override
    protected void compute() {
        if (a - da <= SOGLIA) {
            Arrays.sort(v, da, a);
            return;
        }
        int meta = (da + a) >>> 1;
        invokeAll(new OrdinaInParallelo(v, tmp, da, meta),
                  new OrdinaInParallelo(v, tmp, meta, a));
        fondi(v, tmp, da, meta, a);
    }
}
```

Tabella da completare:

| Versione | Tempo (mediana di 5) | Speedup rispetto al sequenziale |
| --- | --- | --- |
| Merge sort sequenziale | | 1 |
| Merge sort Fork/Join (soglia migliore) | | |
| `Arrays.sort` | | |
| `Arrays.parallelSort` | | |

**Domande**:

1. Quanti core ha il tuo computer? Lo speedup misurato è vicino a quel numero? Perché no?
2. Che cosa succede con una soglia molto piccola? E con una soglia uguale alla lunghezza dell’array?
3. La fusione finale (`fondi` delle due metà più grandi) è sequenziale: quale parte del tempo totale rappresenta? Che cosa dice la legge di Amdahl?
4. Perché i due sotto-compiti possono usare lo stesso array `tmp` senza sincronizzazione?

---

## Esercizio 11 – Il gioco della vita in parallelo

**Capitolo 4** · Codice e misure · *Concetti: `CyclicBarrier`, azione di barriera, doppio buffer, speedup*

Il **gioco della vita** di Conway è un automa cellulare: una griglia di celle vive o morte che evolve a passi. A ogni passo ogni cella guarda le sue 8 vicine:

- una cella viva con 2 o 3 vicine vive resta viva, altrimenti muore;
- una cella morta con esattamente 3 vicine vive diventa viva.

Tutte le celle vanno aggiornate **insieme**: il nuovo stato si calcola solo dal vecchio. Per questo si usano due griglie (*doppio buffer*): si legge da `attuale`, si scrive in `prossima`, e alla fine del passo si scambiano.

1. Scrivi la versione sequenziale su una griglia toroidale (i bordi si toccano) di 1000 × 1000 celle, inizializzata a caso, per 200 passi.
2. Scrivi la versione parallela con **N thread**, ognuno responsabile di una striscia di righe, e una `CyclicBarrier(N, azione)`:
   - ogni thread calcola le righe della sua striscia leggendo da `attuale` e scrivendo in `prossima`;
   - poi chiama `barriera.await()`;
   - l’**azione di barriera** scambia `attuale` e `prossima` e incrementa il numero del passo.
3. Verifica che dopo 200 passi le due versioni producano la **stessa** griglia (per esempio confrontando il numero di celle vive a ogni passo).
4. Misura i tempi con 1, 2, 4 e 8 thread e calcola lo speedup.
5. Ogni 50 passi stampa il numero di celle vive (dall’azione di barriera).

```java
CyclicBarrier barriera = new CyclicBarrier(N, () -> {
    boolean[][] t = attuale; attuale = prossima; prossima = t;
    passo++;
    if (passo % 50 == 0) System.out.println("passo " + passo + ": " + contaVive() + " vive");
});
```

Output possibile:

```
Sequenziale: 200 passi in 4120 ms, vive alla fine: 30512
1 thread:  200 passi in 4185 ms, vive alla fine: 30512 ✔
2 thread:  200 passi in 2210 ms, vive alla fine: 30512 ✔  speedup 1.86
4 thread:  200 passi in 1190 ms, vive alla fine: 30512 ✔  speedup 3.46
8 thread:  200 passi in 1160 ms, vive alla fine: 30512 ✔  speedup 3.55
```

**Domande**:

1. Perché serve la barriera? Che cosa succederebbe se un thread iniziasse il passo successivo mentre un altro sta ancora calcolando quello corrente?
2. Perché lo scambio delle griglie va fatto nell’azione di barriera e non da ciascun thread?
3. I campi `attuale` e `prossima` sono letti da più thread: serve `volatile`? (Suggerimento: la `CyclicBarrier` garantisce una relazione *happens-before* tra ciò che avviene prima di `await()` e ciò che avviene dopo.)
4. Perché con 8 thread su un computer con 4 core lo speedup non aumenta?
5. Come cambierebbe il programma con un `Phaser` invece della `CyclicBarrier`?

---

## Progetto di fine modulo: il motore di ricerca della biblioteca

**Capitoli 1–4** · Progetto di gruppo · *Concetti: tutti gli strumenti del modulo*

La biblioteca della scuola vuole un piccolo motore di ricerca per il suo catalogo digitale. Il programma deve **indicizzare** in parallelo migliaia di documenti e poi rispondere alle **ricerche** degli utenti mentre l’indicizzazione è ancora in corso.

### Il problema

- I documenti sono **5.000 testi** generati dal programma stesso (titolo e qualche centinaio di parole prese a caso da un vocabolario), oppure file di testo veri in una cartella.
- La lettura di un documento dal “disco” è lenta: simulala con una pausa di 5–20 ms. Il disco sopporta al massimo **4 letture contemporanee**.
- L’**indice inverso** associa a ogni parola l’insieme dei documenti che la contengono.
- Le ricerche contengono una o più parole e restituiscono i documenti che le contengono **tutte**.

### Requisiti

1. **Lettura** (capitoli 1 e 4): un `ExecutorService` di virtual thread legge i documenti; un `Semaphore` da 4 permessi limita le letture contemporanee del disco.
2. **Coda dei documenti** (capitolo 3): i documenti letti passano attraverso una `BlockingQueue` limitata a un gruppo di **indicizzatori** (un pool fisso con tanti thread quanti core). Alla fine della lettura, una pillola avvelenata per ogni indicizzatore.
3. **Indice** (capitolo 3): una `ConcurrentHashMap<String, Set<Integer>>`, in cui gli insiemi sono creati con `computeIfAbsent(parola, k -> ConcurrentHashMap.newKeySet())`. Una seconda mappa conta le occorrenze di ogni parola con `merge`.
4. **Avanzamento** (capitolo 1): uno `ScheduledExecutorService` stampa ogni 500 ms quanti documenti sono stati letti e indicizzati.
5. **Fine dell’indicizzazione** (capitolo 4): un `CountDownLatch` permette al `main` di sapere quando tutti gli indicizzatori hanno finito; stampa il tempo totale e le 10 parole più frequenti.
6. **Ricerche** (capitolo 2): mentre l’indicizzazione è in corso, un thread “utente” esegue una ricerca ogni 300 ms. Ogni ricerca con più parole cerca le parole **in parallelo** con `CompletableFuture` e interseca gli insiemi con `thenCombine`; se impiega più di 100 ms, restituisce un risultato vuoto (`completeOnTimeout`).
7. **Misure**: confronta il tempo di indicizzazione con 1, 2 e 4 indicizzatori, e con 1, 4 e 8 permessi del semaforo. Qual è il collo di bottiglia?
8. **Arresto pulito**: al termine tutti gli executor vengono chiusi e il programma termina da solo.

### Organizzazione del lavoro di gruppo

| Ruolo | Parte |
| --- | --- |
| Studente 1 | Generazione dei documenti, lettura con executor e semaforo |
| Studente 2 | `BlockingQueue`, indicizzatori, pillola avvelenata, latch |
| Studente 3 | Indice inverso, conteggi, parole più frequenti |
| Studente 4 | Ricerche con `CompletableFuture`, avanzamento con lo scheduler, misure |

### Consegna

- Il codice, diviso in classi con responsabilità chiare (`Documento`, `Lettore`, `Indicizzatore`, `Indice`, `MotoreDiRicerca`, `Main`).
- Una relazione di 2–3 pagine con lo schema dei thread e delle code (un disegno come quelli dei capitoli), la tabella delle misure e le risposte alle domande.

**Domande**:

1. Disegna il percorso di un documento dal disco all’indice: quali thread lo toccano e attraverso quali strutture passa?
2. Quali dati sono condivisi tra i thread? Per ciascuno indica come è stato reso sicuro.
3. Una ricerca eseguita durante l’indicizzazione può dare risultati incompleti? Può dare risultati **sbagliati** (documenti che non contengono le parole)? Perché?
4. Dove avresti usato un lock o `synchronized` se non avessi avuto le classi di `java.util.concurrent`?

---

[← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)
