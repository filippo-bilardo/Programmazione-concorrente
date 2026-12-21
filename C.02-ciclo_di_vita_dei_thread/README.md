# Modulo 9 – Il ciclo di vita dei thread

*Guida al modulo: che cosa succede a un thread dopo `new` e dopo `start()`. I sei stati di `Thread.State`, i metodi che fanno passare un thread da uno stato all’altro (`sleep()`, `join()`, `interrupt()`), la configurazione (nomi, priorità, daemon), le eccezioni e i virtual thread di Java 21. Con esempi, best practice, esercizi, domande di verifica e un quiz finale.*

Nel [modulo 8](../C.01-java_thread/README.md) abbiamo visto che cos’è un thread e come si crea e si avvia. Ma un thread non si limita a partire: ogni tanto si ferma ad aspettare (il tempo che passa, un altro thread che finisce, un lock che si libera), può essere invitato a fermarsi e alla fine termina, per sempre. Come i processi del [modulo 2](../B.01-dal_programma_al_processo/05-ciclo_di_vita_e_stati_dei_processi.md) e i task di FreeRTOS del [modulo A.05](../A.05-rtos/01-rtos-freertos.md), anche un thread Java ha un **ciclo di vita**, descritto da sei stati. In questo modulo lo percorriamo dall’inizio alla fine.

Lo studio dei thread Java è diviso in cinque moduli:

| Modulo | Contenuto |
| --- | --- |
| [8 – I thread in Java: le basi](../C.01-java_thread/README.md) | Processi e thread, memoria condivisa, creazione dei thread (`Thread`, `Runnable`, classi anonime, lambda), `start()` e `run()` |
| **9 – Il ciclo di vita dei thread** (questo modulo) | Gli stati di un thread e le transizioni: `sleep()`, `join()`, `interrupt()`, daemon, nomi e priorità, eccezioni, virtual thread |
| [10 – Comunicazione e sincronizzazione di base nei thread](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md) | Race condition, `synchronized`, classi thread-safe, `wait()`/`notify()`, produttore-consumatore |
| [11 – Sincronizzazione avanzata in Java](../C.04-sincronizzazione_avanzata_in_java/README.md) | Java Memory Model e `volatile`, problemi classici (deadlock, starvation…), lock espliciti, variabili atomiche e semafori |
| [12 – La libreria `java.util.concurrent`](../C.05-java_util_concurrent/README.md) | Thread pool ed Executor, `CompletableFuture` e Fork/Join, collezioni concorrenti, sincronizzatori |

---

## Obiettivi del modulo

Al termine del modulo saprai:

- descrivere i sei stati di un thread e le transizioni tra di essi;
- configurare un thread prima di avviarlo: nome, priorità, daemon, gestore delle eccezioni;
- mettere in pausa un thread con `sleep()` e aspettarne la fine con `join()`, raccogliendo i risultati;
- fermare un thread in modo pulito con `interrupt()` e gestire `InterruptedException`;
- gestire la fine di un thread e le eccezioni non catturate;
- spiegare che cosa sono i virtual thread di Java 21 e quando convengono.

**Prerequisiti**: [modulo 8 – I thread in Java: le basi](../C.01-java_thread/README.md).

---

## Struttura della cartella

```
C.02-ciclo_di_vita_dei_thread/
├── README.md        ← sei qui: indice del modulo
├── 01-…md           ← GUIDA in 1 capitolo
├── 02-quiz.md       ← 30 domande a scelta multipla con le soluzioni
├── img/             ← diagramma del ciclo di vita
├── esempi/          ← 7 programmi Java commentati, numerati 01-…java … 07-…java
└── esercizi/        ← 8 esercizi in tre file (base, intermedio, avanzato)
    └── soluzioni/   ← soluzioni per il docente: escluse dal repository con .gitignore
```

---

## 📘 Guida

| # | Capitolo | Argomenti principali | Esempi | Esercizi |
| --- | --- | --- | --- | --- |
| 1 | [Il ciclo di vita di un thread](01-ciclo_di_vita_di_un_thread.md) | I sei stati e le transizioni: `NEW` e configurazione (nomi, priorità, daemon), `start()`, `sleep()`, `join()`, `BLOCKED`, `interrupt()`, `TERMINATED` ed eccezioni; virtual thread (Java 21) | 01–07 | 01–08 |

**Struttura del capitolo**: obiettivi, teoria con esempi di codice commentati, best practice, errori frequenti, elenco degli esercizi e domande di verifica con le risposte. Il testo completo degli esercizi è nella cartella `esercizi/`, diviso per livello (★ base, ★★ intermedio, ★★★ avanzato).

📂 **[Esempi](esempi/README.md)** · 🛠 **[Esercizi](esercizi/README.md)**: [★ base](esercizi/01-base.md) · [★★ intermedio](esercizi/02-intermedio.md) · [★★★ avanzato](esercizi/03-avanzato.md) · ❓ **[Quiz](02-quiz.md)**: 30 domande a scelta multipla in tre parti (§ 1.1–1.3, § 1.4–1.6, § 1.7–1.10)

---

## Percorso consigliato

1. Studia il diagramma del ciclo di vita (§ 1.1) ed esegui l’esempio 03, che porta un thread in tutti e sei gli stati.
2. Con l’esempio 01 (`join()`) impara ad aspettare i thread e a raccoglierne i risultati; risolvi gli esercizi 01, 03 e 04.
3. Con l’esempio 02 studia l’interruzione; risolvi gli esercizi 02 e 05.
4. Osserva daemon, priorità ed eccezioni con gli esempi 04, 05 e 07; risolvi l’esercizio 06.
5. Esegui l’esempio 06 per vedere i virtual thread all’opera e, se vuoi una sfida, risolvi gli esercizi 07 e 08.
6. Verifica la preparazione con il [quiz](02-quiz.md): rispondi senza guardare il testo, poi controlla le soluzioni e ripassa i paragrafi indicati per le risposte sbagliate.
7. Prosegui con il [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md), dove si impara a proteggere i dati condivisi.

Le istruzioni per compilare ed eseguire gli esempi sono nel [modulo 8](../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi).

---

## Dal modulo 1 ai thread Java

| FreeRTOS (modulo 1) | Java (questo modulo) |
| --- | --- |
| Stati di un task: *Running*, *Ready* | `RUNNABLE` (Java non distingue i due casi) |
| Stato *Blocked* (attesa di tempo, coda, semaforo) | `TIMED_WAITING`, `WAITING`, `BLOCKED` |
| Stato *Suspended* (`vTaskSuspend`) | Nessun equivalente: `suspend()` è deprecato |
| `vTaskDelay()` | `Thread.sleep()` |
| `vTaskDelete()` | Fine di `run()`: stato `TERMINATED` |
| Notifica che sveglia un task bloccato | `interrupt()` |

---

## Per approfondire

- [Java Concurrency Tutorial](https://docs.oracle.com/javase/tutorial/essential/concurrency/) (Oracle), sezioni *Pausing Execution with Sleep*, *Interrupts* e *Joins*.
- [JEP 444: Virtual Threads](https://openjdk.org/jeps/444).
- Documentazione di [`Thread.State`](https://docs.oracle.com/en/java/javase/21/docs/api/java.base/java/lang/Thread.State.html).

---

[⬅ Modulo 8 – I thread in Java: le basi](../C.01-java_thread/README.md) · [Indice del corso](../README.md) · [Modulo 10 – Comunicazione e sincronizzazione di base nei thread ➡](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md)
