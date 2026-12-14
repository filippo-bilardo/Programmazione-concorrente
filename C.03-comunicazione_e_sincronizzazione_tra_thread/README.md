# Modulo 10 – Comunicazione e sincronizzazione tra thread

*Guida al modulo: perché i thread che condividono dati possono produrre risultati sbagliati, come si proteggono i dati condivisi con `synchronized` e come si fanno collaborare più thread con `wait()` e `notify()`. Con esempi, best practice, esercizi, domande di verifica e un progetto finale.*

Nei moduli [8](../C.01-java_thread/README.md) e [9](../C.02-ciclo_di_vita_dei_thread/README.md) abbiamo imparato a creare i thread e a gestirne il ciclo di vita, e abbiamo visto che condividono la stessa memoria. È il loro punto di forza, perché comunicano semplicemente leggendo e scrivendo gli stessi oggetti, ma anche la principale fonte di errori. In questo modulo affrontiamo i due problemi fondamentali della programmazione concorrente:

- **mutua esclusione**: impedire che due thread modifichino contemporaneamente lo stesso dato (race condition);
- **sincronizzazione delle condizioni**: far aspettare un thread finché un altro non ha fatto qualcosa (buffer non vuoto, posto libero, turno arrivato), senza sprecare CPU.

Sono gli stessi problemi già visti sui microcontrollori con i mutex e i semafori di FreeRTOS ([modulo A.06](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)) e tra processi con segnali e IPC (moduli 6 e 7).

Lo studio dei thread Java è diviso in cinque moduli:

| Modulo | Contenuto |
| --- | --- |
| [8 – I thread in Java: le basi](../C.01-java_thread/README.md) | Processi e thread, memoria condivisa, creazione dei thread (`Thread`, `Runnable`, classi anonime, lambda), `start()` e `run()` |
| [9 – Il ciclo di vita dei thread](../C.02-ciclo_di_vita_dei_thread/README.md) | Gli stati di un thread e le transizioni: `sleep()`, `join()`, `interrupt()`, daemon, nomi e priorità, eccezioni, virtual thread |
| **10 – Comunicazione e sincronizzazione di base nei thread** (questo modulo) | Race condition, `synchronized`, classi thread-safe, `wait()`/`notify()`, produttore-consumatore |
| [11 – Sincronizzazione avanzata in Java](../C.04-sincronizzazione_avanzata_in_java/README.md) | Java Memory Model e `volatile`, problemi classici (deadlock, starvation…), lock espliciti, variabili atomiche e semafori |
| [12 – La libreria `java.util.concurrent`](../C.05-java_util_concurrent/README.md) | Thread pool ed Executor, `CompletableFuture` e Fork/Join, collezioni concorrenti, sincronizzatori |

---

## Obiettivi del modulo

Al termine del modulo saprai:

- riconoscere una **race condition**, compreso lo schema *controlla-poi-agisci*, e spiegare perché `contatore++` non è atomico;
- individuare le **sezioni critiche** e proteggerle con metodi e blocchi `synchronized`, scegliendo il lock corretto;
- progettare classi **thread-safe**: incapsulamento, invarianti, immutabilità;
- evitare l’**attesa attiva** e far attendere i thread con `wait()`, `notify()` e `notifyAll()`;
- progettare un **monitor** e risolvere il problema **produttore-consumatore** con un buffer limitato.

**Prerequisiti**: [modulo 8 – I thread in Java: le basi](../C.01-java_thread/README.md) (creare e avviare i thread) e [modulo 9 – Il ciclo di vita dei thread](../C.02-ciclo_di_vita_dei_thread/README.md) (attendere i thread con `join()`, interruzione, stati di un thread).

---

## Struttura della cartella

```
C.03-comunicazione_e_sincronizzazione_tra_thread/
├── README.md        ← sei qui: indice del modulo
├── 01-…md, 02-…md   ← GUIDA in 2 capitoli
├── esempi/          ← 14 programmi Java commentati, numerati 01-…java … 14-…java
└── esercizi/        ← 16 esercizi in tre file (base, intermedio, avanzato) e progetto di fine modulo
    └── soluzioni/   ← soluzioni per il docente: escluse dal repository con .gitignore
```

---

## 📘 Guida

| # | Capitolo | Argomenti principali | Esempi | Esercizi |
| --- | --- | --- | --- | --- |
| 1 | [Race condition e `synchronized`](01-race_condition_e_synchronized.md) | `contatore++` non atomico, controlla-poi-agisci, sezione critica e mutua esclusione, lock intrinseco, metodi e blocchi `synchronized`, `static synchronized`, rientranza, classi thread-safe, immutabilità, costo della sincronizzazione | 01–08 | 01–08 |
| 2 | [Comunicazione tra thread: `wait()` e `notify()`](02-comunicazione_tra_thread.md) | Attesa attiva, `wait()`, `notify()`, `notifyAll()`, le tre regole d’oro, il monitor, produttore-consumatore con buffer limitato, pillola avvelenata, turni, limiti di `wait`/`notify` | 09–14 | 09–16 |

**Struttura di ogni capitolo**: obiettivi, teoria con esempi di codice commentati, best practice, errori frequenti, elenco degli esercizi del capitolo e domande di verifica con le risposte. Il testo completo degli esercizi è nella cartella `esercizi/`, diviso per livello (★ base, ★★ intermedio, ★★★ avanzato).

📂 **[Esempi](esempi/README.md)** · 🛠 **[Esercizi](esercizi/README.md)**: [★ base](esercizi/01-base.md) · [★★ intermedio](esercizi/02-intermedio.md) · [★★★ avanzato](esercizi/03-avanzato.md) · 🍕 **[Progetto di fine modulo: la pizzeria](esercizi/03-avanzato.md#progetto-di-fine-modulo-la-pizzeria)**

---

## Percorso consigliato

1. Con il capitolo 1 esegui più volte l’esempio 01 (risultato sbagliato e sempre diverso) e poi il 03 (risultato sempre corretto); l’esempio 02 mostra lo stesso problema in una biglietteria. Risolvi gli esercizi 01, 02, 03 e 04.
2. Studia gli esempi 04–08 e risolvi almeno uno tra gli esercizi 05, 06 e 07.
3. Con il capitolo 2 confronta l’esempio 09 (attesa attiva) con il 10 (`wait`/`notifyAll`), poi esegui l’esempio 13 per capire perché serve il `while`.
4. Studia il produttore-consumatore (esempio 11) e risolvi gli esercizi 09, 11, 12 e 13.
5. Concludi con il progetto della pizzeria e prosegui con il [modulo 11](../C.04-sincronizzazione_avanzata_in_java/README.md).

---

## Dal modulo 1 ai thread Java

| FreeRTOS (modulo 1) | Java (questo modulo) |
| --- | --- |
| Sezione critica (`taskENTER_CRITICAL`) | Metodo o blocco `synchronized` |
| Mutex (`xSemaphoreTake` / `xSemaphoreGive`) | Lock intrinseco di un oggetto |
| Task bloccato in attesa di un semaforo | Thread in `wait()` (stato `WAITING`) |
| `xSemaphoreGive` / notifica a un task | `notify()` / `notifyAll()` |
| Coda (`xQueueSend` / `xQueueReceive`) | Buffer limitato scritto a mano (poi `BlockingQueue`, modulo 12) |

---

## Come compilare ed eseguire gli esempi

Valgono le istruzioni del [modulo 8](../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi):

```bash
cd esempi
java 01-race_condition.java
```

Molti esempi danno risultati **diversi a ogni esecuzione**: è proprio ciò che si vuole osservare. Eseguili più volte.

---

## Per approfondire

- [Java Concurrency Tutorial](https://docs.oracle.com/javase/tutorial/essential/concurrency/) (Oracle), sezioni *Synchronization* e *Guarded Blocks*.
- Brian Goetz, *Java Concurrency in Practice*, capitoli 2, 3 e 14.
- Gli stessi problemi visti sui microcontrollori: [I problemi della concorrenza](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md) (modulo 1).

---

[⬅ Modulo 9 – Il ciclo di vita dei thread](../C.02-ciclo_di_vita_dei_thread/README.md) · [Indice del corso](../README.md) · [Modulo 11 – Sincronizzazione avanzata in Java ➡](../C.04-sincronizzazione_avanzata_in_java/README.md)
