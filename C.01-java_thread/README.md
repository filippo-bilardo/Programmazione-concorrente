# Modulo 8 – I thread in Java: le basi

*Guida al modulo: che cos’è un thread, in che cosa differisce da un processo, come si crea, si avvia, si attende e si interrompe in Java. Con esempi, best practice, esercizi e domande di verifica.*

Nei moduli precedenti abbiamo visto i **processi**: programmi in esecuzione, ciascuno con la propria memoria, che comunicano tramite il sistema operativo (segnali, pipe, IPC). Un **thread** è un flusso di esecuzione *dentro* un processo: più thread condividono la stessa memoria, quindi comunicano in modo semplice e veloce, ma devono **sincronizzarsi** per non corrompere i dati condivisi.

Java è il linguaggio ideale per studiare i thread: li supporta fin dalla prima versione, nasconde i dettagli del sistema operativo e offre una libreria standard che copre quasi ogni esigenza reale.

Lo studio dei thread Java è diviso in quattro moduli:

| Modulo | Contenuto |
| --- | --- |
| **8 – I thread in Java: le basi** (questo modulo) | Processi e thread, creazione e gestione dei thread, stati, interruzione, virtual thread |
| [9 – Comunicazione e sincronizzazione di base nei thread](../C.02-comunicazione_e_sincronizzazione_tra_thread/README.md) | Race condition, `synchronized`, classi thread-safe, `wait()`/`notify()`, produttore-consumatore |
| [10 – Sincronizzazione avanzata in Java](../C.03-sincronizzazione_avanzata_in_java/README.md) | Java Memory Model e `volatile`, problemi classici (deadlock, starvation…), lock espliciti, variabili atomiche e semafori |
| [11 – La libreria `java.util.concurrent`](../C.04-java_util_concurrent/README.md) | Thread pool ed Executor, `CompletableFuture` e Fork/Join, collezioni concorrenti, sincronizzatori |


---

## Obiettivi del modulo

Al termine del modulo saprai:

- spiegare la differenza tra processo e thread e quando conviene usare l’uno o l’altro;
- creare, avviare, attendere e interrompere thread in Java;
- descrivere gli stati di un thread e le transizioni tra di essi;
- usare thread daemon, nomi, priorità e gestori delle eccezioni;
- spiegare che cosa sono i virtual thread di Java 21 e quando convengono;
- riconoscere quali dati sono condivisi tra thread e quindi andranno protetti (modulo 9).

**Prerequisiti**: programmazione a oggetti in Java (classi, interfacce, eccezioni, lambda), i concetti di [concorrenza](../A.01-introduzione_alla_programmazione_concorrente/01-introduzione-alla-concorrenza.md) del modulo 1 e di [processo e thread](../B.01-dal_programma_al_processo/06-differenze_tra_processo_e_thread.md) del modulo 2.

---

## Struttura della cartella

```
C.01-java_thread/
├── README.md        ← sei qui: indice del modulo
├── 01-…md … 03-…md ← GUIDA in 3 capitoli
├── esempi/          ← 13 programmi Java commentati, numerati 01-…java … 13-…java
└── esercizi/        ← 16 esercizi in tre file (base, intermedio, avanzato)
    └── soluzioni/   ← soluzioni per il docente: escluse dal repository con .gitignore
```

---

## 📘 Guida

| # | Capitolo | Argomenti principali | Esempi | Esercizi |
| --- | --- | --- | --- | --- |
| 1 | [Dai processi ai thread](01-dai_processi_ai_thread.md) | Che cos’è un thread, memoria condivisa (heap) e privata (stack), thread vs processi, perché usare i thread e quanto costano, i thread della JVM | 01–03 | 01–06 |
| 2 | [Creare i thread](02-creare_i_thread.md) | `Thread`, `Runnable`, classe anonima, lambda e method reference: vantaggi e svantaggi; `start()` vs `run()` | 04–06 | 07–08 |
| 3 | [Il ciclo di vita di un thread](03-ciclo_di_vita_di_un_thread.md) | I sei stati e le transizioni: `NEW` e configurazione (nomi, priorità, daemon), `start()`, `sleep()`, `join()`, `BLOCKED`, `interrupt()`, `TERMINATED` ed eccezioni; virtual thread (Java 21) | 07–13 | 09–16 |

**Struttura di ogni capitolo**: obiettivi, teoria con esempi di codice commentati, best practice, errori frequenti, elenco degli esercizi del capitolo e domande di verifica con le risposte. Il testo completo degli esercizi è nella cartella `esercizi/`, diviso per livello (★ base, ★★ intermedio, ★★★ avanzato).

📂 **[Esempi](esempi/README.md)** · 🛠 **[Esercizi](esercizi/README.md)**: [★ base](esercizi/01-base.md) · [★★ intermedio](esercizi/02-intermedio.md) · [★★★ avanzato](esercizi/03-avanzato.md)

---

## Percorso consigliato

1. Studia il capitolo 1 ed esegui gli esempi 01–03.
2. Con il capitolo 2 prova gli esempi 04–06: esegui più volte lo stesso programma e osserva che l’ordine dell’output cambia. Poi risolvi gli esercizi 07 e 08.
3. Con il capitolo 3 esegui prima l’esempio 09, che mostra tutti gli stati del ciclo di vita; quindi prova l’esempio 07 (`join()`) e risolvi gli esercizi 09 e 11; infine, con l’esempio 08, studia l’interruzione e risolvi gli esercizi 10, 12 e 13.
4. Esegui l’esempio 12 per vedere i virtual thread all’opera e, se vuoi una sfida, risolvi gli esercizi 15 e 16.
5. Prosegui con il [modulo 9](../C.02-comunicazione_e_sincronizzazione_tra_thread/README.md), dove si impara a proteggere i dati condivisi.

---

## Dal modulo 1 ai thread Java

Molti concetti del modulo 1 (sistemi embedded con FreeRTOS) ritornano identici in Java, con un nome diverso:

| FreeRTOS (modulo 1) | Java | Dove si studia |
| --- | --- | --- |
| Task (`xTaskCreate`) | `Thread`, `Runnable` | Modulo 8 |
| `vTaskDelay()` | `Thread.sleep()` | Modulo 8 |
| Mutex (`xSemaphoreTake` / `xSemaphoreGive`) | `synchronized` | Modulo 9 |
| Notifica a un task | `wait()` / `notify()` | Modulo 9 |
| Mutex con timeout | `ReentrantLock.tryLock()` | Modulo 10 |
| Sezione critica, operazioni atomiche | `AtomicInteger` | Modulo 10 |
| Coda (`xQueueSend` / `xQueueReceive`) | `BlockingQueue` (`put` / `take`) | Modulo 11 |
| Semaforo contatore | `Semaphore` | Modulo 10 |
| Event group | `CountDownLatch`, `CyclicBarrier` | Modulo 11 |

I problemi sono gli stessi: race condition, deadlock, inversione di priorità e starvation. Cambiano gli strumenti per evitarli.

---

## Come compilare ed eseguire gli esempi

Serve un JDK recente: consigliato **JDK 21** o **JDK 25** (versioni LTS). Queste istruzioni valgono anche per i moduli 9, 10 e 11.

```bash
java -version                                # verifica l'installazione

cd esempi
java 05-implementare_runnable.java           # da Java 11 un singolo file si esegue direttamente
```

I file di esempi e soluzioni si chiamano `NN-descrizione_breve.java`. Un nome che inizia con un numero non è un nome di classe valido, quindi la classe al loro interno **non è `public`** e ha un nome descrittivo (per esempio `ImplementareRunnable`): Java permette di salvare una classe non pubblica in un file con un nome qualsiasi. Per compilare tutti i file di una cartella:

```bash
javac -d classi *.java
java -cp classi ImplementareRunnable
```

Per osservare i thread di un programma in esecuzione usa `jconsole` o VisualVM, oppure su Linux `ps -T -p <PID>`.

---

## Per approfondire

- [Java Concurrency Tutorial](https://docs.oracle.com/javase/tutorial/essential/concurrency/) (Oracle).
- Brian Goetz, *Java Concurrency in Practice*, capitolo 1.

---

[⬅ Modulo 7 – La comunicazione tra processi](../B.06-la_comunicazione_tra_processi/README.md) · [Indice del corso](../README.md) · [Modulo 9 – Comunicazione e sincronizzazione di base nei thread ➡](../C.02-comunicazione_e_sincronizzazione_tra_thread/README.md)
