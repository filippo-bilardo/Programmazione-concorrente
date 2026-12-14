# Capitolo 1 – Thread pool ed Executor

*Creare un thread per ogni compito è semplice ma costoso, e non pone alcun limite al numero di thread. Il framework Executor separa il **compito** (che cosa fare) dalla sua **esecuzione** (quale thread lo esegue e quando): pochi thread riutilizzati eseguono molti compiti. Il capitolo presenta `ExecutorService`, i tipi di pool, la chiusura corretta di un executor, i compiti con risultato (`Callable` e `Future`), i compiti periodici e il funzionamento interno di un `ThreadPoolExecutor`.*

> [← Modulo 11 – Sincronizzazione avanzata](../C.04-sincronizzazione_avanzata_in_java/README.md) · [Indice](README.md) · [Programmazione asincrona e parallela →](02-completable_future_e_fork_join.md)

## Obiettivi

- Spiegare perché in un programma reale non si crea un thread per ogni compito.
- Usare un `ExecutorService` per eseguire compiti con `execute()` e `submit()`, e chiuderlo correttamente.
- Scegliere il tipo di pool adatto tra quelli offerti dalla classe `Executors`.
- Eseguire compiti con un risultato usando `Callable` e `Future`, con timeout e annullamento.
- Usare `invokeAll()`, `invokeAny()` e lo `ScheduledExecutorService`.
- Configurare un `ThreadPoolExecutor` e scegliere una politica di rifiuto.
- Usare un executor di virtual thread.

---

## 1.1 Il problema: un thread per ogni compito

Nel [modulo 8](../C.01-java_thread/README.md) ogni compito aveva il suo thread:

```java
for (Richiesta r : richieste) {
    new Thread(() -> gestisci(r)).start();      // un thread nuovo per ogni richiesta
}
```

Funziona per pochi compiti, ma in un programma reale (un server che riceve migliaia di richieste) ha tre difetti:

- **costo**: creare e distruggere un thread del sistema operativo richiede tempo e memoria (lo stack). Se il compito è breve, si spende più a creare il thread che a eseguirlo (lo hai misurato nell’[esercizio 06 del modulo 8](../C.01-java_thread/esercizi/03-avanzato.md#esercizio-06--quanto-costa-un-thread));
- **nessun limite**: con un picco di richieste si creano migliaia di thread, che si contendono CPU e memoria finché il programma rallenta o termina con `OutOfMemoryError`;
- **codice mescolato**: la logica del compito è legata al modo in cui viene eseguito; per cambiare strategia (un thread solo, un pool, i virtual thread) bisogna riscrivere il codice.

La soluzione è un **thread pool**: un gruppo di thread creati una volta sola, che prelevano i compiti da una **coda** e li eseguono uno dopo l’altro.

```
                    ┌──────────────── thread pool ───────────────┐
 submit(compito) ──>│ coda dei compiti  [c7][c6][c5][c4]  ──┬──> thread-1 (esegue c1)
 submit(compito) ──>│                                       ├──> thread-2 (esegue c2)
                    │                                       └──> thread-3 (esegue c3)
                    └────────────────────────────────────────────┘
```

È lo stesso schema del produttore-consumatore del [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/02-comunicazione_tra_thread.md#26-il-problema-produttore-consumatore): chi invia i compiti produce, i thread del pool consumano.

## 1.2 `ExecutorService` e i tipi di pool

L’interfaccia `Executor` ha un solo metodo, `execute(Runnable)`: “esegui questo compito, in qualche modo”. Il chiamante non sa (e non deve sapere) quale thread lo eseguirà. L’interfaccia `ExecutorService` la estende con i metodi per inviare compiti con risultato e per chiudere il servizio.

```java
ExecutorService pool = Executors.newFixedThreadPool(3);    // 3 thread riutilizzati

for (int i = 1; i <= 10; i++) {
    final int compito = i;
    pool.execute(() -> System.out.println("compito " + compito
            + " eseguito da " + Thread.currentThread().getName()));
}
pool.shutdown();                                           // vedi § 1.3
```

I compiti sono 10 ma i thread solo 3: nei nomi compaiono soltanto `pool-1-thread-1`, `-2` e `-3`.

La classe `Executors` offre i pool più comuni:

| Metodo | Che cosa crea | Quando usarlo |
| --- | --- | --- |
| `newFixedThreadPool(n)` | `n` thread fissi e una coda **illimitata** | Il caso più comune; per il calcolo `n` = numero di core |
| `newSingleThreadExecutor()` | Un solo thread: i compiti vengono eseguiti **uno alla volta, in ordine** | Accesso in sequenza a una risorsa (un file di log, una porta seriale) |
| `newCachedThreadPool()` | Crea thread quando servono e riusa quelli liberi; li chiude dopo 60 s di ozio | Molti compiti brevi; **attenzione**: nessun limite al numero di thread |
| `newScheduledThreadPool(n)` | Pool per compiti ritardati o periodici | § 1.6 |
| `newWorkStealingPool()` | Un `ForkJoinPool` con un thread per core | Compiti che generano altri compiti ([capitolo 2](02-completable_future_e_fork_join.md)) |
| `newVirtualThreadPerTaskExecutor()` | Un virtual thread nuovo per ogni compito (Java 21) | Moltissimi compiti che aspettano rete o disco (§ 1.8) |

`execute()` accetta un `Runnable` e non restituisce nulla; `submit()` accetta anche un `Callable` e restituisce un `Future` (§ 1.4).

> 💻 **Esempio 01** – [`01-executor_service.java`](esempi/01-executor_service.java): 10 compiti da 300 ms su un pool di 3 thread; il tempo totale è circa 4 × 300 ms.

## 1.3 Chiudere un executor

I thread di un pool **non** sono daemon: finché il pool è aperto, aspettano nuovi compiti e tengono in vita la JVM. Un programma che dimentica di chiudere il pool **non termina**.

| Metodo | Effetto |
| --- | --- |
| `shutdown()` | Non accetta nuovi compiti, ma esegue tutti quelli già inviati (anche quelli in coda) |
| `shutdownNow()` | Non accetta nuovi compiti, **scarta** quelli in coda (li restituisce in una lista) e **interrompe** quelli in corso con `interrupt()` |
| `awaitTermination(t, unità)` | Aspetta al massimo `t` che tutti i compiti siano finiti; restituisce `true` se ci sono riusciti |
| `isShutdown()`, `isTerminated()` | Il pool è stato chiuso? Tutti i compiti sono finiti? |
| `close()` (Java 19) | `shutdown()` più attesa della fine di tutti i compiti: si usa con il try-with-resources |

Lo schema consigliato chiude con calma e, se serve, con la forza:

```java
pool.shutdown();                                     // 1) niente compiti nuovi
try {
    if (!pool.awaitTermination(10, TimeUnit.SECONDS)) {   // 2) aspetta un tempo ragionevole
        pool.shutdownNow();                          // 3) poi interrompe i ritardatari
    }
} catch (InterruptedException e) {
    pool.shutdownNow();
    Thread.currentThread().interrupt();
}
```

Da Java 19 `ExecutorService` è `AutoCloseable`, e per i casi semplici basta il try-with-resources:

```java
try (ExecutorService pool = Executors.newFixedThreadPool(4)) {
    for (Compito c : compiti) pool.submit(c);
}                                                    // qui: shutdown() e attesa di tutti i compiti
```

`shutdownNow()` funziona solo con compiti che **rispondono all’interruzione** ([modulo 9, § 1.7](../C.02-ciclo_di_vita_dei_thread/01-ciclo_di_vita_di_un_thread.md#17-uscire-da-unattesa-e-fermarsi-interrupt)): un compito che non controlla mai il flag e non chiama metodi bloccanti continua fino alla fine.

## 1.4 Compiti con un risultato: `Callable` e `Future`

Un `Runnable` non restituisce nulla e non può lanciare eccezioni controllate. Per i compiti che producono un risultato c’è l’interfaccia `Callable<V>`:

```java
@FunctionalInterface
public interface Callable<V> {
    V call() throws Exception;
}
```

`submit(callable)` restituisce **subito** un `Future<V>`: una “ricevuta” con cui, più tardi, ritirare il risultato.

```java
ExecutorService pool = Executors.newFixedThreadPool(4);
List<Future<Long>> parziali = new ArrayList<>();
for (int k = 0; k < 4; k++) {
    final long da = k * fetta + 1, a = (k + 1) * fetta;
    parziali.add(pool.submit(() -> {                 // un Callable<Long>
        long s = 0;
        for (long i = da; i <= a; i++) s += i;
        return s;
    }));
}
long totale = 0;
for (Future<Long> f : parziali) totale += f.get();   // aspetta ogni risultato
```

È la soluzione pulita al problema dei risultati del [modulo 9](../C.02-ciclo_di_vita_dei_thread/01-ciclo_di_vita_di_un_thread.md#15-waiting-aspettare-un-altro-thread-con-join): niente array condivisi né `join()`, e `get()` garantisce anche la visibilità di tutto ciò che il compito ha scritto.

| Metodo di `Future<V>` | Effetto |
| --- | --- |
| `get()` | Aspetta la fine del compito e restituisce il risultato |
| `get(t, unità)` | Aspetta al massimo `t`; poi lancia `TimeoutException` |
| `isDone()` | Il compito è finito (normalmente, con un errore o annullato)? |
| `cancel(interrompi)` | Annulla il compito; con `true` interrompe il thread che lo sta eseguendo |
| `isCancelled()` | Il compito è stato annullato? |
| `state()`, `resultNow()` (Java 19) | Stato del compito; risultato senza attesa (solo se già finito) |

**Le eccezioni.** Se `call()` lancia un’eccezione, il compito termina e `get()` la rilancia **avvolta** in una `ExecutionException` (la causa originale si legge con `getCause()`). È un grande miglioramento rispetto ai thread “a mano”, dove l’eccezione si perdeva. Attenzione però: se nessuno chiama `get()`, l’errore resta chiuso nel `Future` e **nessuno lo vede**. Con `execute()`, invece, l’eccezione arriva al gestore delle eccezioni non catturate del thread e viene stampata.

> 💻 **Esempio 02** – [`02-callable_future.java`](esempi/02-callable_future.java): somma divisa in 4 `Callable`, un compito troppo lento annullato dopo un timeout, un compito che fallisce e la sua `ExecutionException`.

## 1.5 `invokeAll()` e `invokeAny()`

Per inviare un gruppo di compiti tutti insieme:

- `invokeAll(compiti)` li esegue tutti e restituisce la lista dei `Future` quando sono **tutti** finiti: i `get()` successivi non aspettano;
- `invokeAny(compiti)` restituisce il risultato del **primo** compito che termina con successo e annulla gli altri.

```java
List<Future<String>> prezzi = pool.invokeAll(List.of(negozio1, negozio2, negozio3));
String file = pool.invokeAny(List.of(mirrorIt, mirrorDe, mirrorFr));   // vince il più veloce
```

Entrambi hanno una versione con timeout. `invokeAny` è utile quando la stessa informazione si può ottenere da più fonti equivalenti (server replicati, algoritmi diversi per lo stesso problema).

> 💻 **Esempio 03** – [`03-invoke_all_any.java`](esempi/03-invoke_all_any.java): i prezzi di tre negozi con `invokeAll` e il download dal mirror più veloce con `invokeAny`.

## 1.6 Compiti periodici: `ScheduledExecutorService`

Per eseguire un compito dopo un ritardo o a intervalli regolari:

| Metodo | Esecuzione |
| --- | --- |
| `schedule(compito, ritardo, unità)` | Una volta, dopo il ritardo; restituisce uno `ScheduledFuture` |
| `scheduleAtFixedRate(compito, iniziale, periodo, unità)` | Ogni `periodo`, misurato dall’**inizio** di un’esecuzione all’inizio della successiva |
| `scheduleWithFixedDelay(compito, iniziale, pausa, unità)` | Con una `pausa` fissa tra la **fine** di un’esecuzione e l’inizio della successiva |

```java
ScheduledExecutorService sched = Executors.newScheduledThreadPool(2);
ScheduledFuture<?> sensore = sched.scheduleAtFixedRate(
        () -> leggiTemperatura(), 0, 500, TimeUnit.MILLISECONDS);   // ogni 500 ms
// ...
sensore.cancel(false);                    // ferma solo questo compito
sched.shutdown();
```

È lo stesso problema dei compiti periodici del super-loop con `millis()` ([modulo A.02](../A.02-polling_e_super_loop/01-polling-e-super-loop.md)) e di `vTaskDelayUntil()` di FreeRTOS: `scheduleAtFixedRate` corrisponde al periodo fisso, `scheduleWithFixedDelay` alla pausa fissa.

Due avvertenze:

- se un’esecuzione dura più del periodo, la successiva parte **in ritardo** (non si sovrappongono mai);
- se il compito lancia un’eccezione, tutte le esecuzioni successive vengono annullate **in silenzio**: un compito periodico deve catturare le proprie eccezioni.

> 💻 **Esempio 04** – [`04-scheduled_executor.java`](esempi/04-scheduled_executor.java): un sensore letto ogni 500 ms, un backup con pausa fissa e un promemoria dopo 2 s.

## 1.7 Dentro un pool: `ThreadPoolExecutor`

I metodi di `Executors` sono scorciatoie: quasi tutti costruiscono un `ThreadPoolExecutor` con parametri diversi. Configurarlo a mano permette di controllare **quanti** thread e **quanti** compiti in attesa sono ammessi.

```java
ThreadPoolExecutor pool = new ThreadPoolExecutor(
        2,                                   // corePoolSize: thread sempre attivi
        4,                                   // maximumPoolSize: thread al massimo
        10, TimeUnit.SECONDS,                // un thread extra inattivo per 10 s viene chiuso
        new ArrayBlockingQueue<>(100),       // coda dei compiti LIMITATA
        new ThreadPoolExecutor.CallerRunsPolicy());   // che cosa fare quando è tutto pieno
```

Quando arriva un compito, il pool decide in quest’ordine:

1. se ci sono meno di `corePoolSize` thread, ne crea uno nuovo;
2. altrimenti mette il compito in **coda**;
3. se la coda è piena e ci sono meno di `maximumPoolSize` thread, crea un thread extra;
4. se anche i thread sono al massimo, il compito è **rifiutato** e si applica la politica di rifiuto.

| Politica di rifiuto | Effetto |
| --- | --- |
| `AbortPolicy` (predefinita) | Lancia `RejectedExecutionException` |
| `CallerRunsPolicy` | Il compito viene eseguito dal thread che lo ha inviato: chi produce troppo rallenta (contropressione) |
| `DiscardPolicy` | Scarta il compito in silenzio |
| `DiscardOldestPolicy` | Scarta il compito più vecchio in coda e riprova |

Attenzione al punto 3: con una coda **illimitata** (quella di `newFixedThreadPool`) la coda non è mai piena, quindi i thread extra non vengono mai creati e i compiti si accumulano in memoria senza limite. In un server è meglio una coda limitata con una politica di rifiuto esplicita.

**Quanti thread?** Dipende da che cosa fanno i compiti:

- compiti di **calcolo** (CPU-bound): circa tanti thread quanti core (`Runtime.getRuntime().availableProcessors()`); di più non servono, perché i core sono già tutti occupati;
- compiti che **aspettano** (I/O-bound: rete, disco, database): molti di più, perché mentre aspettano non usano la CPU. Una stima classica è *core × (1 + tempo di attesa / tempo di calcolo)*. Per questi compiti oggi si preferiscono i virtual thread (§ 1.8).

> 💻 **Esempio 05** – [`05-thread_pool_executor.java`](esempi/05-thread_pool_executor.java): 9 compiti su un pool con 2 thread base, 4 al massimo e una coda di 2 posti, con `AbortPolicy` e con `CallerRunsPolicy`.

## 1.8 Executor e virtual thread

Un pool di platform thread serve soprattutto a **non creare troppi thread costosi**. I virtual thread di Java 21 ([modulo 9, § 1.9](../C.02-ciclo_di_vita_dei_thread/01-ciclo_di_vita_di_un_thread.md#19-i-virtual-thread-java-21)) costano pochissimo, quindi per i compiti che aspettano non serve più un pool: si crea un virtual thread per ogni compito.

```java
try (ExecutorService es = Executors.newVirtualThreadPerTaskExecutor()) {
    for (Richiesta r : richieste) {
        es.submit(() -> gestisci(r));        // un virtual thread nuovo per ogni richiesta
    }
}                                            // close(): aspetta che tutte siano gestite
```

Il codice resta identico: cambia solo l’executor. È proprio il vantaggio della separazione tra compito ed esecuzione.

| | Pool di platform thread | Virtual thread per compito |
| --- | --- | --- |
| Numero di thread | Limitato e scelto da noi | Uno per compito, anche milioni |
| Compiti di calcolo | ✔ (un thread per core) | Nessun vantaggio |
| Compiti che aspettano (rete, disco) | Servono molti thread | ✔ |
| Limitare l’accesso a una risorsa | Con la dimensione del pool | Con un `Semaphore` ([capitolo 4](04-sincronizzatori.md)) |

> 💻 **Esempio 06** – [`06-executor_virtual_thread.java`](esempi/06-executor_virtual_thread.java): 10.000 compiti che aspettano 1 s, con un pool di 1.000 platform thread (circa 10 s) e con un virtual thread per compito (circa 1 s).

---

## Best practice

- Non creare thread a mano per i compiti: usa un `ExecutorService`.
- Chiudi **sempre** l’executor: `shutdown()` e `awaitTermination()`, oppure il try-with-resources.
- Per il calcolo usa un pool con tanti thread quanti core; per i compiti che aspettano usa i virtual thread.
- In un server preferisci un `ThreadPoolExecutor` con coda limitata e una politica di rifiuto esplicita.
- Chiama `get()` su ogni `Future` di cui ti interessa il risultato o l’eventuale errore, e usa la versione con timeout quando un compito potrebbe non finire.
- Nei compiti periodici cattura tutte le eccezioni.
- Dai nomi significativi ai thread del pool (con una `ThreadFactory`) per leggere più facilmente log e *thread dump*.

## Errori frequenti

- Dimenticare `shutdown()`: il programma non termina.
- Chiamare `get()` subito dopo ogni `submit()`, nello stesso ciclo: i compiti vengono eseguiti uno alla volta, come senza pool.

  ```java
  for (Callable<Long> c : compiti) totale += pool.submit(c).get();   // SBAGLIATO: sequenziale
  ```
- Usare `submit()` e non chiamare mai `get()`: le eccezioni dei compiti spariscono.
- Usare `newCachedThreadPool()` con molti compiti lenti: crea migliaia di thread.
- Usare `newFixedThreadPool()` in un server senza pensare alla coda illimitata: in un picco di richieste i compiti si accumulano fino a esaurire la memoria.
- Aspettare dentro un compito il risultato di un altro compito dello **stesso** pool pieno: tutti i thread aspettano e nessuno esegue i compiti in coda (deadlock da pool esaurito).

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 01 | [Download simulati](esercizi/01-base.md#esercizio-01--download-simulati) | ★ base |
| 02 | [Trova l’errore: executor](esercizi/02-intermedio.md#esercizio-02--trova-lerrore-executor) | ★★ intermedio |
| 03 | [Il server di stampa](esercizi/02-intermedio.md#esercizio-03--il-server-di-stampa) | ★★ intermedio |

---

## Domande di verifica

1. Indica tre motivi per cui un server non dovrebbe creare un thread per ogni richiesta.
2. Che differenza c’è tra `shutdown()` e `shutdownNow()`? Che cosa succede se non si chiude un executor?
3. Che differenza c’è tra `Runnable` e `Callable`? E tra `execute()` e `submit()`?
4. Che cosa succede se il `call()` di un compito lancia un’eccezione? Come se ne accorge il programma?
5. Perché `for (...) totale += pool.submit(c).get();` non sfrutta il pool?
6. Che differenza c’è tra `scheduleAtFixedRate` e `scheduleWithFixedDelay`?
7. In un `ThreadPoolExecutor`, quando vengono creati i thread oltre il `corePoolSize`? Perché con una coda illimitata non vengono mai creati?
8. Quanti thread metteresti in un pool per compiti di calcolo? E per compiti che aspettano risposte dalla rete?

<details>
<summary>Risposte</summary>

1. Creare e distruggere thread costa tempo e memoria; senza limite, un picco di richieste crea migliaia di thread che esauriscono CPU e memoria; la logica del compito resta legata al modo di eseguirlo.
2. `shutdown()` rifiuta nuovi compiti ma completa quelli già inviati; `shutdownNow()` scarta quelli in coda e interrompe quelli in corso. Senza chiusura i thread del pool (non daemon) restano in attesa di compiti e il programma non termina.
3. `Runnable.run()` non restituisce nulla e non lancia eccezioni controllate; `Callable.call()` restituisce un valore e può lanciare eccezioni. `execute()` accetta solo `Runnable` e non restituisce nulla; `submit()` accetta entrambi e restituisce un `Future`.
4. Il compito termina e l’eccezione viene conservata nel `Future`: `get()` la rilancia avvolta in una `ExecutionException`. Se nessuno chiama `get()`, l’errore non viene notato.
5. Perché `get()` aspetta la fine del compito appena inviato prima di inviare il successivo: i compiti vengono eseguiti uno alla volta. Bisogna prima inviarli tutti e poi raccogliere i risultati.
6. `scheduleAtFixedRate` misura il periodo dall’inizio di un’esecuzione all’inizio della successiva (frequenza fissa); `scheduleWithFixedDelay` lascia una pausa fissa tra la fine di un’esecuzione e l’inizio della successiva.
7. Solo quando la coda è piena e i thread sono meno di `maximumPoolSize`. Una coda illimitata non è mai piena, quindi il pool resta a `corePoolSize` thread.
8. Per il calcolo circa tanti thread quanti core. Per i compiti che aspettano molti di più (stima: core × (1 + attesa/calcolo)), oppure un virtual thread per compito.

</details>

---

[← Modulo 11 – Sincronizzazione avanzata](../C.04-sincronizzazione_avanzata_in_java/README.md) · [Indice](README.md) · [Programmazione asincrona e parallela →](02-completable_future_e_fork_join.md)
