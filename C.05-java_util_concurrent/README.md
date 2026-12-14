# Modulo 12 – La libreria `java.util.concurrent`

*Guida al modulo: gli strumenti ad alto livello che Java mette a disposizione per scrivere programmi concorrenti senza gestire a mano thread, lock e `wait()`/`notify()`. Con esempi, best practice, esercizi, domande di verifica e un progetto finale.*

Nei moduli [8](../C.01-java_thread/README.md), [9](../C.02-ciclo_di_vita_dei_thread/README.md), [10](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md) e [11](../C.04-sincronizzazione_avanzata_in_java/README.md) abbiamo costruito tutto a mano: un thread per ogni compito, `synchronized` e `wait()`/`notify()` per coordinarli, lock e semafori per i casi più difficili. Funziona, ma è facile sbagliare. Il package `java.util.concurrent` offre soluzioni già pronte e collaudate:

- gli **executor** e i **thread pool** eseguono molti compiti riutilizzando pochi thread, oppure un virtual thread per compito;
- `CompletableFuture`, **Fork/Join** e gli **stream paralleli** permettono di comporre calcoli asincroni e di dividere un calcolo tra tutti i core;
- le **collezioni concorrenti** si possono usare da più thread senza sincronizzazione esterna;
- i **sincronizzatori** risolvono gli schemi di coordinamento più comuni (aspettare N eventi, ritrovarsi a ogni passo, limitare l’accesso a una risorsa).

Nei programmi reali si usano quasi sempre questi strumenti: i thread “a mano” restano utili per capire che cosa succede sotto.

Lo studio dei thread Java è diviso in cinque moduli:

| Modulo | Contenuto |
| --- | --- |
| [8 – I thread in Java: le basi](../C.01-java_thread/README.md) | Processi e thread, memoria condivisa, creazione dei thread (`Thread`, `Runnable`, classi anonime, lambda), `start()` e `run()` |
| [9 – Il ciclo di vita dei thread](../C.02-ciclo_di_vita_dei_thread/README.md) | Gli stati di un thread e le transizioni: `sleep()`, `join()`, `interrupt()`, daemon, nomi e priorità, eccezioni, virtual thread |
| [10 – Comunicazione e sincronizzazione di base nei thread](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md) | Race condition, `synchronized`, classi thread-safe, `wait()`/`notify()`, produttore-consumatore |
| [11 – Sincronizzazione avanzata in Java](../C.04-sincronizzazione_avanzata_in_java/README.md) | Java Memory Model e `volatile`, problemi classici (deadlock, starvation…), lock espliciti, variabili atomiche e semafori |
| **12 – La libreria `java.util.concurrent`** (questo modulo) | Thread pool ed Executor, `CompletableFuture` e Fork/Join, collezioni concorrenti, sincronizzatori |

---

## Obiettivi del modulo

Al termine del modulo saprai:

- usare un `ExecutorService` al posto della creazione manuale dei thread, configurarlo e chiuderlo correttamente;
- eseguire compiti che restituiscono un risultato con `Callable` e `Future`, e compiti periodici con `ScheduledExecutorService`;
- comporre operazioni asincrone con `CompletableFuture`, gestendo errori e timeout;
- dividere un calcolo tra i core con il framework Fork/Join e con gli stream paralleli;
- scegliere la collezione concorrente adatta (`ConcurrentHashMap`, `CopyOnWriteArrayList`, `BlockingQueue`…) e risolvere il produttore-consumatore senza `wait()`/`notify()`;
- coordinare più thread con `CountDownLatch`, `CyclicBarrier`, `Phaser`, `Exchanger` e `Semaphore`.

**Prerequisiti**: moduli [8](../C.01-java_thread/README.md), [9](../C.02-ciclo_di_vita_dei_thread/README.md), [10](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md) e [11](../C.04-sincronizzazione_avanzata_in_java/README.md). Serve un JDK 21 o successivo.

---

## Struttura della cartella

```
C.05-java_util_concurrent/
├── README.md        ← sei qui: indice del modulo
├── 01-…md … 04-…md  ← GUIDA in 4 capitoli
├── esempi/          ← 19 programmi Java commentati, numerati 01-…java … 19-…java
└── esercizi/        ← 11 esercizi in tre file (base, intermedio, avanzato) e progetto di fine modulo
    └── soluzioni/   ← soluzioni per il docente: escluse dal repository con .gitignore
```

---

## 📘 Guida

| # | Capitolo | Argomenti principali | Esempi | Esercizi |
| --- | --- | --- | --- | --- |
| 1 | [Thread pool ed Executor](01-executor_framework.md) | Perché non creare un thread per ogni compito; `ExecutorService` e tipi di pool; `shutdown()` e `awaitTermination()`; `Callable` e `Future`; `invokeAll()` e `invokeAny()`; `ScheduledExecutorService`; `ThreadPoolExecutor`, code e politiche di rifiuto; executor di virtual thread | 01–06 | 01–03 |
| 2 | [Programmazione asincrona e parallela](02-completable_future_e_fork_join.md) | Limiti di `Future`; `CompletableFuture`: `supplyAsync`, `thenApply`, `thenAccept`, `thenCombine`, `thenCompose`, `allOf`, `anyOf`; errori e timeout; framework Fork/Join, `RecursiveTask` e *work stealing*; stream paralleli e loro trappole; concorrenza o parallelismo | 07–10 | 04–05 |
| 3 | [Collezioni concorrenti](03-collezioni_concorrenti.md) | Perché `ArrayList` e `HashMap` non sono thread-safe; `Collections.synchronizedXxx`; `ConcurrentHashMap` e le sue operazioni atomiche; `CopyOnWriteArrayList`; `BlockingQueue`, produttore-consumatore e pillola avvelenata; `PriorityBlockingQueue`, `ConcurrentSkipListMap`, `ConcurrentLinkedQueue` | 11–15 | 06–08 |
| 4 | [Sincronizzatori](04-sincronizzatori.md) | `Semaphore` (ripreso dal [modulo 11](../C.04-sincronizzazione_avanzata_in_java/04-semafori.md)); `CountDownLatch`; `CyclicBarrier` e azione di barriera; `Phaser`; `Exchanger` e doppio buffer; quale strumento scegliere | 16–19 | 09–11 |

**Struttura di ogni capitolo**: obiettivi, teoria con esempi di codice commentati, best practice, errori frequenti, elenco degli esercizi del capitolo e domande di verifica con le risposte. Il testo completo degli esercizi è nella cartella `esercizi/`, diviso per livello (★ base, ★★ intermedio, ★★★ avanzato).

📂 **[Esempi](esempi/README.md)** · 🛠 **[Esercizi](esercizi/README.md)**: [★ base](esercizi/01-base.md) · [★★ intermedio](esercizi/02-intermedio.md) · [★★★ avanzato](esercizi/03-avanzato.md) · 📚 **[Progetto di fine modulo: il motore di ricerca della biblioteca](esercizi/03-avanzato.md#progetto-di-fine-modulo-il-motore-di-ricerca-della-biblioteca)**

---

## Percorso consigliato

1. Con il capitolo 1 esegui l’esempio 01 e prova a togliere `shutdown()`: il programma non termina più. Studia `Callable` e `Future` con gli esempi 02 e 03 e risolvi l’esercizio 01.
2. Configura un `ThreadPoolExecutor` con l’esempio 05 e confronta virtual thread e pool con l’esempio 06. Risolvi gli esercizi 02 e 03.
3. Con il capitolo 2 segui le catene di `CompletableFuture` degli esempi 07 e 08 e risolvi l’esercizio 04. Poi misura Fork/Join e stream paralleli con gli esempi 09 e 10 (esercizio 05).
4. Con il capitolo 3 osserva gli errori delle collezioni normali (esempio 11), poi `ConcurrentHashMap` (esempio 12 ed esercizio 06). Riscrivi il produttore-consumatore del [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/02-comunicazione_tra_thread.md) con una `BlockingQueue` (esempio 14 ed esercizio 07) e confronta la lunghezza del codice. Risolvi l’esercizio 08.
5. Con il capitolo 4 esegui la gara dell’esempio 16 e risolvi l’esercizio 09; usa un `Semaphore` con i virtual thread nell’esercizio 10 e una `CyclicBarrier` nel gioco della vita (esercizio 11).
6. Concludi con il progetto del motore di ricerca, che usa gli strumenti di tutti i capitoli.

Le istruzioni per compilare ed eseguire gli esempi sono nel [modulo 8](../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi).

---

## Quale strumento scelgo?

| Esigenza | Strumento | Capitolo |
| --- | --- | --- |
| Eseguire molti compiti indipendenti | `ExecutorService` (pool fisso o virtual thread) | 1 |
| Ottenere il risultato di un compito | `Callable` + `Future` | 1 |
| Eseguire un compito periodicamente | `ScheduledExecutorService` | 1 |
| Comporre passi asincroni senza bloccarsi | `CompletableFuture` | 2 |
| Accelerare un calcolo divisibile ricorsivamente | Fork/Join (`RecursiveTask`) | 2 |
| Elaborare in parallelo una grande collezione | Stream paralleli | 2 |
| Mappa condivisa letta e scritta da molti thread | `ConcurrentHashMap` | 3 |
| Lista letta spesso e modificata di rado | `CopyOnWriteArrayList` | 3 |
| Passare dati da un thread all’altro | `BlockingQueue` | 3 |
| Limitare a N gli accessi contemporanei a una risorsa | `Semaphore` | 4 |
| Aspettare N eventi, far partire più thread insieme | `CountDownLatch` | 4 |
| Far ritrovare N thread a ogni passo di un calcolo | `CyclicBarrier`, o `Phaser` se il gruppo cambia | 4 |
| Due thread che si scambiano dati | `Exchanger` | 4 |

---

## Dal modulo 1 ai thread Java

| FreeRTOS e sistemi embedded (modulo 1) | Java (questo modulo) |
| --- | --- |
| Task creati all’avvio e mai distrutti, che aspettano lavoro | Thread di un pool (capitolo 1) |
| Task periodico con `vTaskDelayUntil` | `scheduleAtFixedRate` (capitolo 1) |
| Coda (`xQueueSend` / `xQueueReceive`) | `BlockingQueue` (capitolo 3) |
| Semaforo contatore | `Semaphore` (capitolo 4) |
| Event group: aspettare più bit (`xEventGroupWaitBits`) | `CountDownLatch` (capitolo 4) |
| Event group: sincronizzare più task (`xEventGroupSync`) | `CyclicBarrier` (capitolo 4) |

---

## Per approfondire

- Documentazione del package [`java.util.concurrent`](https://docs.oracle.com/en/java/javase/21/docs/api/java.base/java/util/concurrent/package-summary.html).
- [Java Concurrency Tutorial](https://docs.oracle.com/javase/tutorial/essential/concurrency/) (Oracle), sezioni *Executors*, *Fork/Join* e *Concurrent Collections*.
- Brian Goetz, *Java Concurrency in Practice*, capitoli 5, 6 e 8.
- Joshua Bloch, *Effective Java*, capitolo “Concurrency”.

---

[⬅ Modulo 11 – Sincronizzazione avanzata in Java](../C.04-sincronizzazione_avanzata_in_java/README.md) · [Indice del corso](../README.md)
