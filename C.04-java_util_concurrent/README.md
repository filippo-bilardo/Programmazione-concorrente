# Modulo 11 – La libreria `java.util.concurrent`

*Guida al modulo: gli strumenti ad alto livello che Java mette a disposizione per scrivere programmi concorrenti senza gestire a mano thread, lock e `wait()`/`notify()`. Con esempi, best practice, esercizi e domande di verifica.*

Nei moduli [8](../C.01-i_thread_java/README.md), [9](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md) e [10](../C.03-sincronizzazione_avanzata_in_java/README.md) abbiamo costruito tutto a mano: un thread per ogni compito, `synchronized` e `wait()`/`notify()` per coordinarli. Funziona, ma è facile sbagliare. Il package `java.util.concurrent` offre soluzioni già pronte e collaudate:

- i **thread pool** riutilizzano pochi thread per eseguire molti compiti;
- le **collezioni concorrenti** si possono usare da più thread senza sincronizzazione esterna;
- i **sincronizzatori** risolvono gli schemi di coordinamento più comuni (attendere che N compiti finiscano, limitare l’accesso a una risorsa, ritrovarsi a un punto comune).

Nei programmi reali si usano quasi sempre questi strumenti: i thread “a mano” restano utili per capire che cosa succede sotto.

> 🚧 **Modulo in preparazione.** I capitoli e i programmi di esempio elencati qui sotto verranno scritti in questa cartella.

---

## Obiettivi del modulo

Al termine del modulo saprai:

- usare un `ExecutorService` al posto della creazione manuale dei thread e chiuderlo correttamente;
- eseguire compiti che restituiscono un risultato con `Callable` e `Future`, e comporre operazioni asincrone con `CompletableFuture`;
- scegliere la collezione concorrente adatta (`ConcurrentHashMap`, `CopyOnWriteArrayList`, `BlockingQueue`);
- risolvere il produttore-consumatore con una `BlockingQueue`, senza `wait()`/`notify()`;
- coordinare più thread con `Semaphore`, `CountDownLatch`, `CyclicBarrier` e `Phaser`.

**Prerequisiti**: moduli [8](../C.01-i_thread_java/README.md), [9](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md) e [10](../C.03-sincronizzazione_avanzata_in_java/README.md).

---

## Struttura della cartella

```
C.04-java_util_concurrent/
├── README.md        ← sei qui: indice del modulo
├── 01-…md … 03-…md  ← GUIDA in 3 capitoli (in preparazione)
├── esempi/          ← programmi Java commentati, uno per concetto
└── esercizi/        ← esercitazioni di laboratorio con soluzioni
```

---

## 📘 Guida

| # | Capitolo (file previsto) | Argomenti principali | Esempi previsti (`esempi/`) |
| --- | --- | --- | --- |
| 1 | **Thread pool ed Executor**<br>`01-executor_framework.md` | Perché non creare un thread per ogni compito, `ExecutorService`, tipi di pool, `shutdown()` e `awaitTermination()`, `Callable` e `Future`, `invokeAll()` e `invokeAny()`, `ScheduledExecutorService`, `ThreadPoolExecutor`, `CompletableFuture`, cenni ai *virtual thread* | `ExecutorServiceDemo.java`, `CallableFutureDemo.java` |
| 2 | **Collezioni concorrenti**<br>`02-collezioni_concorrenti.md` | Perché `ArrayList` e `HashMap` non sono thread-safe, `Collections.synchronizedXxx`, `ConcurrentHashMap` e le sue operazioni atomiche, `CopyOnWriteArrayList`, le `BlockingQueue` e il produttore-consumatore, `ConcurrentSkipListMap` | `ConcurrentHashMapDemo.java`, `BlockingQueueDemo.java` |
| 3 | **Sincronizzatori**<br>`03-sincronizzatori.md` | `Semaphore` (limitare l’accesso a N risorse), `CountDownLatch` (attendere N eventi), `CyclicBarrier` (punto di ritrovo), `Phaser` (fasi successive), `Exchanger`: quando usare ciascuno | – |

**Struttura di ogni capitolo**: obiettivi, teoria con esempi di codice commentati, best practice, errori frequenti, esercizi a difficoltà crescente (★ base, ★★ intermedio, ★★★ avanzato) e domande di verifica.

---

## Percorso consigliato

1. Con il capitolo 1 riscrivi un programma del modulo 8 sostituendo i `new Thread(...)` con un `ExecutorService`; ricorda `shutdown()`, altrimenti il programma non termina.
2. Con il capitolo 2 riscrivi il produttore-consumatore del [modulo 9](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/02-comunicazione_tra_thread.md) con una `BlockingQueue`: confronta la lunghezza del codice.
3. Con il capitolo 3 usa un `CountDownLatch` per far partire insieme più thread e un `Semaphore` per limitare gli accessi a una risorsa.

Le istruzioni per compilare ed eseguire gli esempi sono nel [modulo 8](../C.01-i_thread_java/README.md#come-compilare-ed-eseguire-gli-esempi).

---

## Quale strumento scelgo?

| Esigenza | Strumento |
| --- | --- |
| Eseguire molti compiti indipendenti | `ExecutorService` (pool fisso o virtual thread) |
| Ottenere il risultato di un compito | `Callable` + `Future`, oppure `CompletableFuture` |
| Eseguire un compito periodicamente | `ScheduledExecutorService` |
| Passare dati da un thread all’altro | `BlockingQueue` |
| Mappa condivisa letta e scritta da molti thread | `ConcurrentHashMap` |
| Lista letta spesso e modificata di rado | `CopyOnWriteArrayList` |
| Limitare a N gli accessi contemporanei a una risorsa | `Semaphore` |
| Attendere che N compiti siano finiti | `CountDownLatch` (o `invokeAll()`) |
| Far ritrovare N thread a ogni passo di un calcolo | `CyclicBarrier` o `Phaser` |

---

## 🛠 Esercizi proposti

| Esercizio | Capitoli |
| --- | --- |
| **Download simulato**: N “download” di durata casuale eseguiti da un pool, con il totale calcolato dai `Future` | 1 |
| **Merge sort parallelo** con `ExecutorService` e confronto dei tempi con la versione sequenziale | 1 |
| **Conteggio parole** di più file in parallelo con `ConcurrentHashMap.merge()` | 1, 2 |
| **Produttore-consumatore** con `ArrayBlockingQueue` e “pillola avvelenata” per terminare i consumatori | 2 |
| **Pool di connessioni** limitato con `Semaphore` | 3 |
| **Gara di corsa**: i corridori partono insieme al via (`CountDownLatch`) e il giudice attende l’arrivo di tutti | 3 |

---

## Per approfondire

- Documentazione del package [`java.util.concurrent`](https://docs.oracle.com/en/java/javase/21/docs/api/java.base/java/util/concurrent/package-summary.html).
- [Java Concurrency Tutorial](https://docs.oracle.com/javase/tutorial/essential/concurrency/) (Oracle), sezioni *Executors* e *Concurrent Collections*.
- Brian Goetz, *Java Concurrency in Practice*, capitoli 5, 6 e 8.
- Joshua Bloch, *Effective Java*, capitolo “Concurrency”.

---

[⬅ Modulo 10 – Sincronizzazione avanzata in Java](../C.03-sincronizzazione_avanzata_in_java/README.md) · [Indice del corso](../README.md)
