# Corso di Programmazione Concorrente

## Indice del Corso

## Parte A – La programmazione concorrente nei sistemi embedded

Undici moduli, ognuno pensato come un’esercitazione di laboratorio: un capitolo di teoria, esempi, esercizi e un quiz con le soluzioni. Si lavora sempre sulla scheda ESP32 DevKit V1, anche con il simulatore Wokwi: come microcontrollore semplice (*bare metal*) nei moduli A.01–A.04, con FreeRTOS dal modulo A.05.

| Modulo | Capitolo | Esempi |
| --- | --- | --- |
| **[A.01 – Introduzione alla programmazione concorrente](A.01-introduzione_alla_programmazione_concorrente/README.md)** | [Capitolo 1 – Introduzione alla programmazione concorrente](A.01-introduzione_alla_programmazione_concorrente/01-introduzione-alla-concorrenza.md)<br>[Capitolo 2 – Multitasking nella vita quotidiana](A.01-introduzione_alla_programmazione_concorrente/02-multitasking-vita-quotidiana.md)<br>[Capitolo 3 – La concorrenza nei sistemi embedded: bare metal e RTOS](A.01-introduzione_alla_programmazione_concorrente/03-concorrenza-nei-sistemi-embedded.md) | [`01_led_sequenziale.ino`](A.01-introduzione_alla_programmazione_concorrente/esempi/01_led_sequenziale.ino) |
| **[A.02 – Super-loop e polling](A.02-polling_e_super_loop/README.md)** | [Capitolo 4 – Super-loop e polling](A.02-polling_e_super_loop/01-polling-e-super-loop.md)<br>[Capitolo 5 – La comunicazione tra task](A.02-polling_e_super_loop/02-comunicazione-tra-task.md) | [`01_led_polling.ino`](A.02-polling_e_super_loop/esempi/01_led_polling.ino) e altri nove esempi |
| **[A.03 – Interrupt](A.03-interrupt/README.md)** | [Capitolo 6 – Interrupt](A.03-interrupt/01-interrupt.md) | [`01_led_interrupt_essenziale.ino`](A.03-interrupt/esempi/01_led_interrupt_essenziale.ino), [`02_led_interrupt.ino`](A.03-interrupt/esempi/02_led_interrupt.ino), [`03_interrupt_task_separati.ino`](A.03-interrupt/esempi/03_interrupt_task_separati.ino), [`04_interrupt_pulsanti.ino`](A.03-interrupt/esempi/04_interrupt_pulsanti.ino), [`05_coda_eventi_isr.ino`](A.03-interrupt/esempi/05_coda_eventi_isr.ino), [`06_parametri_loop_isr.ino`](A.03-interrupt/esempi/06_parametri_loop_isr.ino) |
| **[A.04 – Macchine a stati e multitasking cooperativo](A.04-FSM_e_multitasking_cooperativo/README.md)** | [Capitolo 7 – Multitasking cooperativo e macchine a stati](A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md) | nel testo |
| **[A.05 – Introduzione agli RTOS: FreeRTOS](A.05-rtos/README.md)** | [Capitolo 8 – Introduzione agli RTOS (FreeRTOS)](A.05-rtos/01-rtos-freertos.md) | [`01_led_rtos.ino`](A.05-rtos/esempi/01_led_rtos.ino) |
| **[A.06 – Comunicazione e sincronizzazione tra task](A.06-comunicazione_tra_task/README.md)** | [Capitolo 9 – Comunicazione e sincronizzazione tra task: code, semafori, mutex](A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) | nel testo |
| **[A.07 – I problemi della concorrenza](A.07-problemi_della_concorrenza/README.md)** | [Capitolo 10 – I problemi della concorrenza: race condition, deadlock, inversione di priorità, starvation](A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md) | nel testo |
| **[A.08 – I problemi classici di sincronizzazione](A.08-problemi_classici/README.md)** | [Capitolo 11 – I problemi classici di sincronizzazione](A.08-problemi_classici/01-problemi-classici.md) | nel testo |
| **[A.09 – Parallelismo reale](A.09-parallelismo_reale/README.md)** | [Capitolo 12 – Parallelismo reale: sistemi multicore, DMA e periferiche hardware](A.09-parallelismo_reale/01-parallelismo-reale.md) | nel testo |
| **[A.10 – Progettare, testare e fare debug](A.10-progettazione_test_e_debug/README.md)** | [Capitolo 13 – Progettare, testare e fare debug di sistemi concorrenti](A.10-progettazione_test_e_debug/01-progettazione-test-debug.md) | nel testo |
| **[A.11 – Progetto finale](A.11-progetto_finale/README.md)** | [Capitolo 14 – Progetto finale: centralina di monitoraggio ambientale con allarme](A.11-progetto_finale/01-progetto-finale.md)<br>[Concorrenza nei sistemi embedded: tecniche, pattern e best practice](A.11-progetto_finale/02-riepilogo-tecniche-embedded.md) | nel testo |

🛠 **Esercitazione trasversale:** [ES01 – Sistema di controllo LED](A.01-introduzione_alla_programmazione_concorrente/esercizi/ES01-SistemaControlloLED/README.md), svolta un approccio per volta nei moduli A.01, A.02, A.03 e A.05 · 💻 [Confronto tra i quattro approcci](A.01-introduzione_alla_programmazione_concorrente/esempi/README.md) · [Setup di Wokwi](A.01-introduzione_alla_programmazione_concorrente/esempi/WOKWI_SETUP.md)

---

## Parte B – Processi nei sistemi Linux

### B.01 – Dal programma al processo

📂 **Cartella del modulo:** [B.01-dal_programma_al_processo](B.01-dal_programma_al_processo/README.md)

📚 **Guide del modulo:**
- [Concetti fondamentali sui processi](B.01-dal_programma_al_processo/01-concetti_fondamentali_sui_processi.md)
- [Il ruolo del kernel nella gestione dei processi](B.01-dal_programma_al_processo/03-il_ruolo_del_kernel_nella_gestione_dei_processi.md)
- [Panoramica sulle system call](B.01-dal_programma_al_processo/04-panoramica_sulle_system_call.md)
- [Ciclo di vita e stati dei processi](B.01-dal_programma_al_processo/05-ciclo_di_vita_e_stati_dei_processi.md)
- [Differenze tra processo e thread](B.01-dal_programma_al_processo/06-differenze_tra_processo_e_thread.md)
- [Multitasking e schedulazione](B.01-dal_programma_al_processo/07-multitasking_e_schedulazione.md)

🛠 **Esercitazioni:** [Installazione di Git sul PC di casa](B.01-dal_programma_al_processo/esercizi/01-installazione-di-git.md) · [Git senza privilegi amministrativi](B.01-dal_programma_al_processo/esercizi/02-installazione-git-no-admin.md) · [Git e GitHub](B.01-dal_programma_al_processo/esercizi/03-Git_e_GitHub.md)

---

### B.02 – System call per la gestione dei processi

📂 **Cartella del modulo:** [B.02-system_call_per_la_gestione_dei_processi](B.02-system_call_per_la_gestione_dei_processi/README.md)

📚 **Capitoli:**
1. [La system call `fork()`](<B.02-system_call_per_la_gestione_dei_processi/01-La_system_call_fork().md>)
2. [Differenziare tra processo padre e figlio](B.02-system_call_per_la_gestione_dei_processi/02-Differenziare_tra_processo_padre_e_figlio.md)

💻 **Esempi in C e Python:** [esempi/](B.02-system_call_per_la_gestione_dei_processi/README.md#esempi) · 🛠 **Esercizi:** [esercizi/](B.02-system_call_per_la_gestione_dei_processi/README.md#esercizi)

---

### B.03 – Le system call exit e wait

📂 **Cartella del modulo:** [B.03-le_system_call_exit_e_wait](B.03-le_system_call_exit_e_wait/README.md)

📚 **Capitoli:**
1. [Terminazione dei processi](B.03-le_system_call_exit_e_wait/01-Terminazione_dei_processi.md)
2. [La chiamata `wait()` e la sincronizzazione tra processi](<B.03-le_system_call_exit_e_wait/02-La_chiamata_wait()_e_la_sincronizzazione_tra_processi.md>)
3. [Gestione degli errori nelle system call](B.03-le_system_call_exit_e_wait/03-Gestione_degli_errori_nelle_system_call.md)

💻 **Esempi in C e Python:** [esempi/](B.03-le_system_call_exit_e_wait/README.md#esempi)

---

### B.04 – Le system call exec

📂 **Cartella del modulo:** [B.04-le_system_call_exec](B.04-le_system_call_exec/README.md)

📚 **Capitoli:**
1. [`exec()`, sostituzione dell’immagine di processo](<B.04-le_system_call_exec/01-exec(),_sostituzione_dell’immagine_di_processo.md>)

💻 **Esempi in C e Python:** [esempi/](B.04-le_system_call_exec/README.md#esempi)

---

### B.05 – Sincronizzazione dei processi tramite segnali

📂 **Cartella del modulo:** [B.05-sincronizzazione_dei_processi_tramite_segnali](B.05-sincronizzazione_dei_processi_tramite_segnali/README.md)

📚 **Capitoli:**
1. [Sincronizzazione dei processi tramite Segnali Linux](B.05-sincronizzazione_dei_processi_tramite_segnali/01-Sincronizzazione_processi_tramite_Segnali.md)

💻 **Esempi in C e Python:** [esempi/](B.05-sincronizzazione_dei_processi_tramite_segnali/README.md#esempi) · 🛠 **Esercizi:** [esercizi/](B.05-sincronizzazione_dei_processi_tramite_segnali/README.md#esercizi)

---

### B.06 – La comunicazione tra processi

📂 **Cartella del modulo:** [B.06-la_comunicazione_tra_processi](B.06-la_comunicazione_tra_processi/README.md)

📘 **Guida del modulo** ([indice](B.06-la_comunicazione_tra_processi/README.md))

1. [Introduzione alla comunicazione tra processi](B.06-la_comunicazione_tra_processi/01-introduzione_ipc.md)
2. [Le pipe](B.06-la_comunicazione_tra_processi/02-pipe.md)
3. [Le FIFO (named pipe)](B.06-la_comunicazione_tra_processi/03-fifo.md)
4. [Memoria condivisa e semafori](B.06-la_comunicazione_tra_processi/04-memoria_condivisa_e_semafori.md)
5. [Code di messaggi e socket locali](B.06-la_comunicazione_tra_processi/05-code_di_messaggi_e_socket.md)

💻 **Esempi:** [26 programmi in C e in Python](B.06-la_comunicazione_tra_processi/esempi/README.md) · 🛠 **Esercizi:** [13 esercizi su tre livelli](B.06-la_comunicazione_tra_processi/esercizi/README.md) · 🐚 **Progetto:** [la mini shell](B.06-la_comunicazione_tra_processi/esercizi/03-avanzato.md#progetto-di-fine-modulo-la-mini-shell)

---

## Parte C – I thread in Java

### C.01 – I thread in Java – le basi

📂 **Cartella del modulo:** [C.01-java_thread](C.01-java_thread/README.md)

📘 **Guida del modulo** ([indice](C.01-java_thread/README.md))

1. [Dai processi ai thread](C.01-java_thread/01-dai_processi_ai_thread.md)
2. [Creare i thread](C.01-java_thread/02-creare_i_thread.md)

💻 **Esempi:** [8 programmi Java](C.01-java_thread/esempi/README.md) · 🛠 **Esercizi:** [8 esercizi su tre livelli](C.01-java_thread/esercizi/README.md) · ❓ **Quiz:** [30 domande a scelta multipla](C.01-java_thread/03-quiz.md)

---

### C.02 – Il ciclo di vita dei thread

📂 **Cartella del modulo:** [C.02-ciclo_di_vita_dei_thread](C.02-ciclo_di_vita_dei_thread/README.md)

📘 **Guida del modulo** ([indice](C.02-ciclo_di_vita_dei_thread/README.md))

1. [Il ciclo di vita di un thread](C.02-ciclo_di_vita_dei_thread/01-ciclo_di_vita_di_un_thread.md)

💻 **Esempi:** [7 programmi Java](C.02-ciclo_di_vita_dei_thread/esempi/README.md) · 🛠 **Esercizi:** [8 esercizi su tre livelli](C.02-ciclo_di_vita_dei_thread/esercizi/README.md) · ❓ **Quiz:** [30 domande a scelta multipla](C.02-ciclo_di_vita_dei_thread/02-quiz.md)

---

### C.03 – Comunicazione e sincronizzazione di base nei thread

📂 **Cartella del modulo:** [C.03-comunicazione_e_sincronizzazione_tra_thread](C.03-comunicazione_e_sincronizzazione_tra_thread/README.md)

📘 **Guida del modulo** ([indice](C.03-comunicazione_e_sincronizzazione_tra_thread/README.md))

1. [Race condition e `synchronized`](C.03-comunicazione_e_sincronizzazione_tra_thread/01-race_condition_e_synchronized.md)
2. [Comunicazione tra thread: `wait()` e `notify()`](C.03-comunicazione_e_sincronizzazione_tra_thread/02-comunicazione_tra_thread.md)

💻 **Esempi:** [14 programmi Java](C.03-comunicazione_e_sincronizzazione_tra_thread/esempi/README.md) · 🛠 **Esercizi:** [16 esercizi su tre livelli](C.03-comunicazione_e_sincronizzazione_tra_thread/esercizi/README.md) · 🍕 **Progetto:** [la pizzeria](C.03-comunicazione_e_sincronizzazione_tra_thread/esercizi/03-avanzato.md#progetto-di-fine-modulo-la-pizzeria)

---

### C.04 – Sincronizzazione avanzata in Java

📂 **Cartella del modulo:** [C.04-sincronizzazione_avanzata_in_java](C.04-sincronizzazione_avanzata_in_java/README.md)

📘 **Guida del modulo** ([indice](C.04-sincronizzazione_avanzata_in_java/README.md))

1. [Visibilità e Java Memory Model](C.04-sincronizzazione_avanzata_in_java/01-java_memory_model.md)
2. [I problemi classici della concorrenza](C.04-sincronizzazione_avanzata_in_java/02-problemi_classici.md)
3. [Lock espliciti e variabili atomiche](C.04-sincronizzazione_avanzata_in_java/03-lock_e_variabili_atomiche.md)
4. [I semafori](C.04-sincronizzazione_avanzata_in_java/04-semafori.md)

💻 **Esempi:** [28 programmi Java](C.04-sincronizzazione_avanzata_in_java/esempi/README.md) · 🛠 **Esercizi:** [21 esercizi su tre livelli](C.04-sincronizzazione_avanzata_in_java/esercizi/README.md) · 🏭 **Progetto:** [il magazzino automatizzato](C.04-sincronizzazione_avanzata_in_java/esercizi/03-avanzato.md#progetto-di-fine-modulo-il-magazzino-automatizzato)

---

### C.05 – La libreria `java.util.concurrent`

📂 **Cartella del modulo:** [C.05-java_util_concurrent](C.05-java_util_concurrent/README.md)

📘 **Guida del modulo** ([indice](C.05-java_util_concurrent/README.md))

1. [Thread pool ed Executor](C.05-java_util_concurrent/01-executor_framework.md)
2. [Programmazione asincrona e parallela](C.05-java_util_concurrent/02-completable_future_e_fork_join.md)
3. [Collezioni concorrenti](C.05-java_util_concurrent/03-collezioni_concorrenti.md)
4. [Sincronizzatori](C.05-java_util_concurrent/04-sincronizzatori.md)

💻 **Esempi:** [19 programmi Java](C.05-java_util_concurrent/esempi/README.md) · 🛠 **Esercizi:** [11 esercizi su tre livelli](C.05-java_util_concurrent/esercizi/README.md) · 📚 **Progetto:** [il motore di ricerca della biblioteca](C.05-java_util_concurrent/esercizi/03-avanzato.md#progetto-di-fine-modulo-il-motore-di-ricerca-della-biblioteca)

---

## Argomenti in programma

### Pattern e Tecniche Avanzate
1. **Pattern di programmazione concorrente**
   - Thread Pool Pattern
   - Future Pattern
   - Producer-Consumer Pattern
   - Pipeline Pattern
   - Fork-Join Pattern
   - Actor Model

2. **Fork-Join Framework in Java**
   - Classe `ForkJoinPool`
   - `RecursiveTask` e `RecursiveAction`
   - Work-stealing algorithm
   - Esempi di parallelizzazione divide-et-impera

3. **Stream paralleli in Java**
   - Conversione stream sequenziali in paralleli
   - `parallel()` e `sequential()`
   - Operazioni parallele su collezioni
   - Prestazioni e considerazioni

4. **Programmazione asincrona**
   - `CompletableFuture` in Java
   - Composizione di operazioni asincrone
   - Gestione degli errori
   - Async/await pattern

---

### Comunicazione e Sincronizzazione Avanzate
1. **Semafori**
   - Semafori binari e counting
   - Implementazione in Python (`multiprocessing.Semaphore`)
   - Implementazione in Java (`java.util.concurrent.Semaphore`)
   - Applicazioni pratiche

2. **Monitor**
   - Concetto di monitor
   - Monitor in Java (synchronized + wait/notify)
   - Condition variables

3. **Barriere**
   - `multiprocessing.Barrier` in Python
   - `CyclicBarrier` in Java
   - `CountDownLatch` in Java
   - `Phaser` in Java

4. **Message Passing**
   - Code di messaggi
   - Mailbox pattern
   - Request-Reply pattern

5. **Comunicazione tramite socket**
   - Socket TCP/IP per comunicazione tra processi
   - Client-Server concorrenti
   - Thread pool per gestione connessioni

---

### Programmazione Distribuita
1. **Introduzione ai sistemi distribuiti**
   - Caratteristiche dei sistemi distribuiti
   - Modelli di comunicazione

2. **Remote Procedure Call (RPC)**
   - Concetti base
   - Esempi con gRPC
   - XML-RPC e JSON-RPC in Python

3. **Java RMI (Remote Method Invocation)**
   - Architettura RMI
   - Registry e Naming
   - Serializzazione degli oggetti
   - Esempio pratico di sistema distribuito

4. **Message Queues**
   - RabbitMQ
   - Apache Kafka (cenni)
   - ZeroMQ in Python

---

### Testing e Debugging
1. **Debugging di programmi concorrenti**
   - Race condition detection
   - Deadlock detection
   - Tools di debugging (gdb, jdb)
   - Thread dump analysis

2. **Testing**
   - Unit testing di codice concorrente
   - Stress testing
   - Tools: JUnit per Java, unittest per Python
   - Coverage analysis

3. **Profiling e ottimizzazione**
   - Profiling di applicazioni multi-thread
   - Identificazione di bottleneck
   - Tools: VisualVM, JProfiler, cProfile

---

### Best Practices e Anti-pattern
1. **Best practices**
   - Immutabilità
   - Thread-local storage
   - Minimize shared state
   - Lock-free programming (cenni)
   - Documentazione del codice concorrente

2. **Anti-pattern da evitare**
   - Lock troppo granulari o troppo grossolani
   - Nested locks e deadlock
   - Busy waiting
   - Priority inversion

3. **Design patterns per la concorrenza**
   - Immutable objects
   - Thread-safe singleton
   - Double-checked locking
   - Thread pool sizing

---

### Progetti Pratici
1. **Progetto 1: Web Server Concorrente**
   - Server HTTP multi-threaded in Java
   - Gestione delle richieste con thread pool
   - Static file serving

2. **Progetto 2: Sistema Producer-Consumer**
   - Implementazione con processi in Python
   - Implementazione con thread in Java
   - Confronto prestazioni

3. **Progetto 3: Parallel Data Processing**
   - Elaborazione parallela di file di grandi dimensioni
   - Map-Reduce pattern
   - Fork-Join in Java

4. **Progetto 4: Chat System**
   - Server multi-client
   - Comunicazione tramite socket
   - Sincronizzazione messaggi

5. **Progetto 5: Distributed Task Queue**
   - Sistema distribuito Python-Java
   - Code di task condivise
   - Worker pools

---

### Appendici
**Appendice A: Riferimenti System Call Linux**
- Manual pages delle principali system call
- Codici di errore e gestione

**Appendice B: Java Concurrency API Reference**
- Package `java.util.concurrent`
- Package `java.util.concurrent.atomic`
- Package `java.util.concurrent.locks`

**Appendice C: Python Multiprocessing Reference**
- Modulo `multiprocessing`
- Modulo `threading`
- Modulo `concurrent.futures`

**Appendice D: Glossario**
- Terminologia della programmazione concorrente

---

### Bibliografia e Risorse
- "Java Concurrency in Practice" - Brian Goetz
- "Operating System Concepts" - Silberschatz, Galvin, Gagne
- "The Art of Multiprocessor Programming" - Herlihy, Shavit
- Documentazione ufficiale Python e Java
- Linux man pages

