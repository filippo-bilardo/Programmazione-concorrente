# Capitolo 2 – Programmazione asincrona e parallela

*Un `Future` dice soltanto “il risultato arriverà”: per usarlo bisogna fermarsi ad aspettarlo. Con `CompletableFuture` si descrive invece che cosa fare **quando** il risultato arriva, concatenando e combinando passi asincroni senza bloccare nessun thread. Il capitolo presenta poi gli strumenti per il **parallelismo** vero, cioè per dividere un calcolo tra tutti i core: il framework Fork/Join e gli stream paralleli.*

> [← Thread pool ed Executor](01-executor_framework.md) · [Indice](README.md) · [Collezioni concorrenti →](03-collezioni_concorrenti.md)

## Obiettivi

- Spiegare i limiti di `Future` e che cosa aggiunge `CompletableFuture`.
- Creare calcoli asincroni con `supplyAsync()` e concatenarli con `thenApply()`, `thenAccept()` e `thenCompose()`.
- Combinare più calcoli con `thenCombine()`, `allOf()` e `anyOf()`.
- Gestire errori e tempi massimi con `exceptionally()`, `handle()`, `orTimeout()` e `completeOnTimeout()`.
- Dividere un calcolo con il framework Fork/Join (`RecursiveTask`, `fork()`, `join()`) e spiegare il *work stealing*.
- Usare gli stream paralleli ed evitarne le trappole.

---

## 2.1 Dal `Future` al `CompletableFuture`

Il `Future` del [capitolo 1](01-executor_framework.md#14-compiti-con-un-risultato-callable-e-future) ha due limiti:

- per avere il risultato bisogna chiamare `get()`, che **blocca** il thread chiamante;
- non si possono **concatenare** né **combinare** i compiti: “quando arriva il prezzo, applica lo sconto”, “quando arrivano entrambi i dati, calcola il totale” vanno scritti a mano, con altri `get()`.

`CompletableFuture<T>` (Java 8) implementa `Future<T>` e aggiunge un’idea diversa: invece di aspettare il risultato, si **registra** che cosa fare quando sarà disponibile. Ogni metodo restituisce un nuovo `CompletableFuture`, così i passi si scrivono in catena, come una pipeline.

```
supplyAsync(leggiPrezzo) ──thenCombine──> calcola totale ──thenApply──> + spedizione ──thenAccept──> stampa
supplyAsync(leggiSconto) ──┘
```

È lo stesso stile della programmazione **a eventi** che si usa nelle interfacce grafiche e in JavaScript (le *Promise*): il programma non aspetta, reagisce.

## 2.2 Creare e concatenare passi asincroni

| Metodo | Che cosa fa | Analogo |
| --- | --- | --- |
| `supplyAsync(fornitore)` | Avvia un calcolo asincrono che **produce** un valore | `submit(callable)` |
| `runAsync(compito)` | Avvia un compito asincrono **senza** risultato | `execute(runnable)` |
| `thenApply(f)` | Quando il risultato arriva, lo **trasforma** con `f` | `map` degli stream |
| `thenAccept(c)` | Quando il risultato arriva, lo **usa** (non produce nulla) | `forEach` |
| `thenRun(r)` | Quando il passo precedente finisce, esegue `r` (ignora il risultato) | |
| `join()` | Aspetta la fine e restituisce il risultato | `get()`, ma senza eccezioni controllate |

```java
CompletableFuture
        .supplyAsync(() -> leggiPrezzo("libro"))        // in un altro thread
        .thenApply(prezzo -> prezzo * 0.85)             // sconto del 15%
        .thenApply(prezzo -> prezzo + 5.0)              // spese di spedizione
        .thenAccept(totale -> System.out.println("Totale: " + totale));
System.out.println("main: intanto faccio altro");       // stampato subito
```

**Su quale thread?** Senza indicazioni, `supplyAsync` usa il `ForkJoinPool.commonPool()`, un pool condiviso da tutto il programma con tanti thread quanti core meno uno. Ogni metodo ha una variante che accetta un executor, da usare per i compiti che aspettano rete o disco, per non occupare i thread del pool comune:

```java
ExecutorService es = Executors.newVirtualThreadPerTaskExecutor();
CompletableFuture.supplyAsync(() -> scaricaPagina(url), es);
```

Le versioni con il suffisso `Async` (`thenApplyAsync`, …) eseguono il passo come nuovo compito sull’executor; quelle senza suffisso lo eseguono nel thread che ha completato il passo precedente.

> 💻 **Esempio 07** – [`07-completable_future.java`](esempi/07-completable_future.java): un ordine online con prezzo e sconto letti in parallelo, e un servizio che fallisce gestito con `exceptionally`.

## 2.3 Combinare più calcoli

| Metodo | Quando è completato |
| --- | --- |
| `a.thenCombine(b, f)` | Quando sono completati **sia** `a` **sia** `b`: il risultato è `f(ra, rb)` |
| `a.thenCompose(f)` | Il passo successivo è **a sua volta asincrono**: `f` restituisce un `CompletableFuture` |
| `CompletableFuture.allOf(cf...)` | Quando sono completati **tutti** (risultato `Void`: i valori si leggono con `join()` su ciascuno) |
| `CompletableFuture.anyOf(cf...)` | Quando è completato il **primo** (risultato `Object`) |

`thenCompose` serve quando un passo dipende dal risultato del precedente e restituisce già un `CompletableFuture`. Con `thenApply` si otterrebbe un `CompletableFuture<CompletableFuture<T>>`; `thenCompose` lo “appiattisce” (è il `flatMap` dei `CompletableFuture`):

```java
CompletableFuture<List<Ordine>> ordini =
        cercaUtente(email)                       // CompletableFuture<Utente>
        .thenCompose(utente -> ordiniDi(utente)); // ordiniDi restituisce CompletableFuture<List<Ordine>>
```

Con `allOf` si aspettano più servizi indipendenti; il tempo totale è quello del **più lento**, non la somma:

```java
CompletableFuture<String> a = meteo("A"), b = meteo("B"), c = meteo("C");
CompletableFuture.allOf(a, b, c).join();
System.out.println(a.join() + " " + b.join() + " " + c.join());   // già pronti
```

> 💻 **Esempio 08** – [`08-completable_future_composizione.java`](esempi/08-completable_future_composizione.java): `thenCompose`, tre servizi meteo con `allOf`, il più veloce con `anyOf` e due modi di gestire un servizio troppo lento.

## 2.4 Errori e tempi massimi

Se un passo lancia un’eccezione, i passi successivi della catena vengono **saltati** e l’errore si propaga fino al primo passo che lo gestisce:

| Metodo | Effetto |
| --- | --- |
| `exceptionally(f)` | Se c’è stato un errore, `f(eccezione)` fornisce un valore di ripiego |
| `handle(f)` | Sempre: `f(risultato, eccezione)`, uno dei due è `null` |
| `whenComplete(c)` | Sempre: osserva risultato o errore senza cambiarli (per esempio per un log) |
| `orTimeout(t, unità)` (Java 9) | Se non completato entro `t`, fallisce con `TimeoutException` |
| `completeOnTimeout(v, t, unità)` (Java 9) | Se non completato entro `t`, usa il valore `v` |

```java
String meteo = chiediMeteo()
        .completeOnTimeout("dato in cache", 500, TimeUnit.MILLISECONDS)
        .exceptionally(e -> "previsioni non disponibili")
        .join();
```

`join()` rilancia un eventuale errore avvolto in una `CompletionException` (non controllata), `get()` in una `ExecutionException` (controllata). In entrambi i casi la causa vera si legge con `getCause()`.

## 2.5 Dividi e conquista: il framework Fork/Join

`CompletableFuture` serve soprattutto a **non aspettare** (concorrenza). Per far **calcolare più in fretta** un unico grosso problema usando tutti i core (parallelismo) Java offre il framework **Fork/Join** (Java 7), pensato per gli algoritmi *divide et impera*: si divide il problema in due metà, si risolvono in parallelo e si combinano i risultati.

```java
class SommaQuadrati extends RecursiveTask<Long> {
    static final int SOGLIA = 100_000;
    final int[] dati; final int da, a;

    protected Long compute() {
        if (a - da <= SOGLIA) {                         // pezzo piccolo: calcolo diretto
            long s = 0;
            for (int i = da; i < a; i++) s += (long) dati[i] * dati[i];
            return s;
        }
        int meta = (da + a) / 2;
        SommaQuadrati sinistra = new SommaQuadrati(dati, da, meta);
        SommaQuadrati destra = new SommaQuadrati(dati, meta, a);
        sinistra.fork();                                // in parallelo, su un altro thread
        long d = destra.compute();                      // questa metà la calcolo io
        return sinistra.join() + d;                     // aspetto l’altra e combino
    }
}

long totale = ForkJoinPool.commonPool().invoke(new SommaQuadrati(dati, 0, dati.length));
```

- `RecursiveTask<V>` restituisce un valore, `RecursiveAction` no.
- `fork()` mette il sotto-compito in coda, `join()` ne aspetta il risultato, `compute()` lo esegue nel thread corrente.
- La **soglia** decide quando smettere di dividere: troppo piccola e si spreca tempo a creare compiti, troppo grande e i core restano inattivi. Di solito si mira a qualche migliaio di operazioni per pezzo.

Il `ForkJoinPool` usa il **work stealing**: ogni thread ha la propria coda di compiti, e un thread che resta senza lavoro **ruba** compiti dalla coda di un altro. Così tutti i core restano occupati anche se i pezzi hanno durate diverse.

Lo speedup dipende dal numero di core e dal lavoro per elemento: con un calcolo molto semplice (come la somma) il collo di bottiglia diventa la memoria, e il guadagno è piccolo. Misura sempre, e ripeti la misura più volte (la prima esecuzione è più lenta perché la JVM non ha ancora compilato il codice).

> 💻 **Esempio 09** – [`09-fork_join.java`](esempi/09-fork_join.java): somma dei quadrati di 50 milioni di numeri, in sequenza e con Fork/Join.

## 2.6 Gli stream paralleli

Gli stream di Java 8 hanno un modo ancora più semplice per usare il Fork/Join: basta `.parallel()` (o `parallelStream()` su una collezione), e lo stream viene diviso tra i thread del pool comune.

```java
long primi = IntStream.range(0, 5_000_000)
        .parallel()                                     // diviso tra i core
        .filter(n -> primo(n))
        .count();
```

Conviene quando i dati sono **molti**, il lavoro per elemento è **costoso** e le funzioni passate allo stream **non hanno effetti collaterali**. Le trappole:

- **stato condiviso**: una lambda che modifica una variabile o una collezione esterna crea una race condition;

  ```java
  List<Integer> l = new ArrayList<>();
  IntStream.range(0, 100_000).parallel().forEach(l::add);            // SBAGLIATO: elementi persi
  List<Integer> l = IntStream.range(0, 100_000).parallel().boxed().toList();   // GIUSTO
  ```
- **ordine**: `forEach` su uno stream parallelo non rispetta l’ordine degli elementi (se serve, `forEachOrdered`, perdendo parte del vantaggio);
- **pool condiviso**: tutti gli stream paralleli e i `CompletableFuture` senza executor usano lo stesso `commonPool()`; un compito lento o bloccante dentro uno stream parallelo rallenta tutti gli altri;
- **pochi dati**: per uno stream di poche centinaia di elementi dividere il lavoro costa più che farlo.

> 💻 **Esempio 10** – [`10-stream_paralleli.java`](esempi/10-stream_paralleli.java): i numeri primi sotto 5 milioni in sequenza e in parallelo, e la trappola del `forEach` su un `ArrayList` condiviso.

## 2.7 Concorrenza o parallelismo?

| Obiettivo | Strumento |
| --- | --- |
| Non bloccare il programma mentre si aspetta un risultato | `CompletableFuture` |
| Chiamare più servizi lenti insieme e combinarne le risposte | `CompletableFuture` con `thenCombine` / `allOf`, su virtual thread |
| Eseguire molti compiti indipendenti | `ExecutorService` ([capitolo 1](01-executor_framework.md)) |
| Accelerare un calcolo divisibile ricorsivamente | Fork/Join (`RecursiveTask`) |
| Elaborare in parallelo una grande collezione | Stream paralleli |

Ricorda la distinzione del [modulo A.01](../A.01-introduzione_alla_programmazione_concorrente/01-introduzione-alla-concorrenza.md): la **concorrenza** riguarda la struttura del programma (più attività in corso insieme, anche su un solo core), il **parallelismo** l’esecuzione simultanea su più core per finire prima.

---

## Best practice

- Scrivi i passi di un `CompletableFuture` come una catena di funzioni senza effetti collaterali.
- Per i compiti che aspettano rete o disco passa un executor (meglio di virtual thread) a `supplyAsync`, invece di usare il pool comune.
- Termina ogni catena con una gestione degli errori (`exceptionally` o `handle`) e, se il servizio può non rispondere, con un timeout.
- Chiama `join()` o `get()` solo alla fine, quando il risultato serve davvero.
- Con Fork/Join scegli la soglia con delle misure e usa lo schema `fork()` / `compute()` / `join()`.
- Usa gli stream paralleli solo dopo aver misurato un vantaggio reale, e mai con lambda che modificano stato condiviso.

## Errori frequenti

- Chiamare `join()` subito dopo ogni `supplyAsync`: il codice diventa sequenziale.
- Usare `thenApply` con una funzione che restituisce un `CompletableFuture` (serve `thenCompose`).
- Dimenticare la gestione degli errori: l’eccezione resta chiusa nel `CompletableFuture` e nessuno la vede.
- Eseguire operazioni bloccanti (sleep, rete, disco) nel `commonPool()`: si bloccano anche gli stream paralleli del resto del programma.
- In Fork/Join chiamare `fork()` su entrambe le metà e poi `join()` su entrambe, oppure `join()` prima di `compute()`: si perde il parallelismo.
- Usare `forEach` di uno stream parallelo per riempire una collezione normale.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 04 | [Il viaggio prenotato in parallelo](esercizi/02-intermedio.md#esercizio-04--il-viaggio-prenotato-in-parallelo) | ★★ intermedio |
| 05 | [Merge sort con Fork/Join](esercizi/03-avanzato.md#esercizio-05--merge-sort-con-forkjoin) | ★★★ avanzato |

---

## Domande di verifica

1. Quali limiti di `Future` supera `CompletableFuture`?
2. Che differenza c’è tra `thenApply`, `thenAccept` e `thenCompose`?
3. Tre servizi rispondono in 200, 400 e 700 ms. Quanto dura `allOf(a, b, c).join()`? E `anyOf`?
4. Che cosa succede ai passi successivi di una catena se uno dei passi lancia un’eccezione? Come si fornisce un valore di ripiego?
5. Su quale thread viene eseguito `supplyAsync(f)` senza executor? Perché non conviene usarlo per compiti che aspettano la rete?
6. Descrivi lo schema di `compute()` in un `RecursiveTask`. A che cosa serve la soglia?
7. Che cos’è il *work stealing*?
8. Perché `stream.parallel().forEach(lista::add)` con un `ArrayList` è sbagliato? Come si corregge?

<details>
<summary>Risposte</summary>

1. Con `Future` il risultato si ottiene solo bloccandosi con `get()`, e non si possono concatenare né combinare i compiti. `CompletableFuture` permette di registrare i passi successivi (`thenApply`, `thenAccept`…), di combinare più calcoli (`thenCombine`, `allOf`, `anyOf`) e di gestire errori e timeout, senza bloccare.
2. `thenApply` trasforma il risultato in un altro valore; `thenAccept` lo usa senza produrre un valore; `thenCompose` si usa quando il passo successivo restituisce a sua volta un `CompletableFuture`, e lo “appiattisce”.
3. `allOf` circa 700 ms (il più lento), `anyOf` circa 200 ms (il più veloce).
4. I passi successivi vengono saltati e l’errore si propaga lungo la catena. Un valore di ripiego si fornisce con `exceptionally(e -> valore)` (oppure con `handle`).
5. Sul `ForkJoinPool.commonPool()`, condiviso da tutto il programma e con pochi thread (core − 1). Un compito che aspetta occupa uno di quei thread senza usare la CPU, e rallenta tutti gli altri utenti del pool comune, compresi gli stream paralleli.
6. Se il pezzo è più piccolo della soglia lo si calcola direttamente; altrimenti lo si divide in due, si chiama `fork()` su una metà, `compute()` sull’altra e infine `join()` sulla prima per combinare i risultati. La soglia evita di creare troppi compiti piccoli, il cui costo supererebbe il lavoro utile.
7. Ogni thread del `ForkJoinPool` ha una propria coda di compiti; quando la sua coda è vuota, ruba compiti dalla coda di un altro thread. Così il lavoro si bilancia da solo tra i core.
8. Più thread chiamano `add()` sullo stesso `ArrayList`, che non è thread-safe: elementi persi o eccezioni. Si corregge raccogliendo il risultato con `collect(...)` o `toList()`, che uniscono in modo sicuro i risultati parziali.

</details>

---

[← Thread pool ed Executor](01-executor_framework.md) · [Indice](README.md) · [Collezioni concorrenti →](03-collezioni_concorrenti.md)
