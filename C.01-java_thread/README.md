# Modulo 8 – I thread in Java: le basi

*Guida al modulo: che cos’è un thread, in che cosa differisce da un processo, come si crea e si avvia in Java e perché l’ordine in cui lavorano più thread non è prevedibile. Con esempi, best practice, esercizi, domande di verifica e un quiz finale.*

Nei moduli precedenti abbiamo visto i **processi**: programmi in esecuzione, ciascuno con la propria memoria, che comunicano tramite il sistema operativo (segnali, pipe, IPC). Un **thread** è un flusso di esecuzione *dentro* un processo: più thread condividono la stessa memoria, quindi comunicano in modo semplice e veloce, ma devono **sincronizzarsi** per non corrompere i dati condivisi.

Java è il linguaggio ideale per studiare i thread: li supporta fin dalla prima versione, nasconde i dettagli del sistema operativo e offre una libreria standard che copre quasi ogni esigenza reale.

Lo studio dei thread Java è diviso in cinque moduli:

| Modulo | Contenuto |
| --- | --- |
| **8 – I thread in Java: le basi** (questo modulo) | Processi e thread, memoria condivisa, creazione dei thread (`Thread`, `Runnable`, classi anonime, lambda), `start()` e `run()` |
| [9 – Il ciclo di vita dei thread](../C.02-ciclo_di_vita_dei_thread/README.md) | Gli stati di un thread e le transizioni: `sleep()`, `join()`, `interrupt()`, daemon, nomi e priorità, eccezioni, virtual thread |
| [10 – Comunicazione e sincronizzazione di base nei thread](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md) | Race condition, `synchronized`, classi thread-safe, `wait()`/`notify()`, produttore-consumatore |
| [11 – Sincronizzazione avanzata in Java](../C.04-sincronizzazione_avanzata_in_java/README.md) | Java Memory Model e `volatile`, problemi classici (deadlock, starvation…), lock espliciti, variabili atomiche e semafori |
| [12 – La libreria `java.util.concurrent`](../C.05-java_util_concurrent/README.md) | Thread pool ed Executor, `CompletableFuture` e Fork/Join, collezioni concorrenti, sincronizzatori |


---

## Obiettivi del modulo

Al termine del modulo saprai:

- spiegare la differenza tra processo e thread e quando conviene usare l’uno o l’altro;
- riconoscere quali dati sono condivisi tra thread e quali sono privati di ciascuno, e quindi quali andranno protetti (modulo 10);
- creare e avviare thread in Java in quattro modi (`Thread`, `Runnable`, classe anonima, lambda) e scegliere quello adatto;
- spiegare perché l’ordine in cui lavorano più thread cambia da un’esecuzione all’altra;
- spiegare la differenza tra `start()` e `run()`.

Il ciclo di vita di un thread (stati, `sleep()`, `join()`, `interrupt()`, daemon, virtual thread) è l’argomento del [modulo 9](../C.02-ciclo_di_vita_dei_thread/README.md).

**Prerequisiti**: programmazione a oggetti in Java (classi, interfacce, eccezioni, lambda), i concetti di [concorrenza](../A.01-introduzione_alla_programmazione_concorrente/01-introduzione-alla-concorrenza.md) del modulo 1 e di [processo e thread](../B.01-dal_programma_al_processo/06-differenze_tra_processo_e_thread.md) del modulo 2.

---

## Struttura della cartella

```
C.01-java_thread/
├── README.md        ← sei qui: indice del modulo
├── 01-…md, 02-…md  ← GUIDA in 2 capitoli
├── 03-quiz.md       ← 30 domande a scelta multipla con le soluzioni
├── esempi/          ← 8 programmi Java commentati, numerati 01-…java … 08-…java
└── esercizi/        ← 8 esercizi in tre file (base, intermedio, avanzato)
    └── soluzioni/   ← soluzioni per il docente: escluse dal repository con .gitignore
```

---

## 📘 Guida

| # | Capitolo | Argomenti principali | Esempi | Esercizi |
| --- | --- | --- | --- | --- |
| 1 | [Dai processi ai thread](01-dai_processi_ai_thread.md) | Che cos’è un thread, memoria condivisa (heap) e privata (stack), thread vs processi, perché usare i thread e quanto costano, i thread della JVM | 01–03 | 01–06 |
| 2 | [Creare i thread](02-creare_i_thread.md) | `Thread`, `Runnable`, classe anonima, lambda e method reference: vantaggi e svantaggi; output a blocchi o alternato; `start()` vs `run()` | 04–08 | 07–08 |

**Struttura di ogni capitolo**: obiettivi, teoria con esempi di codice commentati, best practice, errori frequenti, elenco degli esercizi del capitolo e domande di verifica con le risposte. Il testo completo degli esercizi è nella cartella `esercizi/`, diviso per livello (★ base, ★★ intermedio, ★★★ avanzato).

📂 **[Esempi](esempi/README.md)** · 🛠 **[Esercizi](esercizi/README.md)**: [★ base](esercizi/01-base.md) · [★★ intermedio](esercizi/02-intermedio.md) · [★★★ avanzato](esercizi/03-avanzato.md) · ❓ **[Quiz](03-quiz.md)**: 30 domande a scelta multipla (1–15 sul capitolo 1, 16–30 sul capitolo 2)

---

## Percorso consigliato

1. Studia il capitolo 1 ed esegui gli esempi 01–03.
2. Con il capitolo 2 esegui gli esempi 04 e 05, più volte ciascuno: lo stesso codice produce un output a blocchi o alternato a seconda di quanto dura il lavoro dei thread. Poi prova gli esempi 06–08 e risolvi gli esercizi 07 e 08.
3. Verifica la preparazione con il [quiz](03-quiz.md): rispondi senza guardare il testo, poi controlla le soluzioni e ripassa i paragrafi indicati per le risposte sbagliate.
4. Prosegui con il [modulo 9](../C.02-ciclo_di_vita_dei_thread/README.md), dove si segue un thread lungo tutto il suo ciclo di vita.

---

## Dal modulo 1 ai thread Java

Molti concetti del modulo 1 (sistemi embedded con FreeRTOS) ritornano identici in Java, con un nome diverso:

| FreeRTOS (modulo 1) | Java | Dove si studia |
| --- | --- | --- |
| Task (`xTaskCreate`) | `Thread`, `Runnable` | Modulo 8 |
| `vTaskDelay()` | `Thread.sleep()` | Modulo 9 |
| Mutex (`xSemaphoreTake` / `xSemaphoreGive`) | `synchronized` | Modulo 10 |
| Notifica a un task | `wait()` / `notify()` | Modulo 10 |
| Mutex con timeout | `ReentrantLock.tryLock()` | Modulo 11 |
| Sezione critica, operazioni atomiche | `AtomicInteger` | Modulo 11 |
| Coda (`xQueueSend` / `xQueueReceive`) | `BlockingQueue` (`put` / `take`) | Modulo 12 |
| Semaforo contatore | `Semaphore` | Modulo 11 |
| Event group | `CountDownLatch`, `CyclicBarrier` | Modulo 12 |

I problemi sono gli stessi: race condition, deadlock, inversione di priorità e starvation. Cambiano gli strumenti per evitarli.

---

## Come compilare ed eseguire gli esempi

Serve un JDK recente: consigliato **JDK 21** o **JDK 25** (versioni LTS). Queste istruzioni valgono anche per i moduli 9, 10, 11 e 12.

```bash
java -version                                # verifica l'installazione

cd esempi
java 07-implementare_runnable.java           # da Java 11 un singolo file si esegue direttamente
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

[⬅ Modulo 7 – La comunicazione tra processi](../B.06-la_comunicazione_tra_processi/README.md) · [Indice del corso](../README.md) · [Modulo 9 – Il ciclo di vita dei thread ➡](../C.02-ciclo_di_vita_dei_thread/README.md)
