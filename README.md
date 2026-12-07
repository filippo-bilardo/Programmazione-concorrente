# Corso di Programmazione Concorrente

## Indice del Corso

### Modulo 1: Introduzione alla Programmazione Concorrente

📂 **Cartella del modulo:** [A.01-introduzione_alla_programmazione_concorrente](A.01-introduzione_alla_programmazione_concorrente/README.md)

📘 **Guida del modulo** ([indice](A.01-introduzione_alla_programmazione_concorrente/README.md))

*Introduzione generale*

1. [Introduzione alla programmazione concorrente](A.01-introduzione_alla_programmazione_concorrente/01-introduzione-alla-concorrenza.md)
2. [Multitasking nella vita quotidiana](A.01-introduzione_alla_programmazione_concorrente/02-multitasking-vita-quotidiana.md)

*Sistemi embedded: bare metal e RTOS*

3. [La concorrenza nei sistemi embedded](A.01-introduzione_alla_programmazione_concorrente/03-concorrenza-nei-sistemi-embedded.md)
4. [Super-loop e polling](A.01-introduzione_alla_programmazione_concorrente/04-polling-e-super-loop.md)
5. [Interrupt](A.01-introduzione_alla_programmazione_concorrente/05-interrupt.md)
6. [Multitasking cooperativo e macchine a stati](A.01-introduzione_alla_programmazione_concorrente/06-multitasking-cooperativo-fsm.md)
7. [Introduzione agli RTOS (FreeRTOS)](A.01-introduzione_alla_programmazione_concorrente/07-rtos-freertos.md)
8. [Comunicazione e sincronizzazione tra task](A.01-introduzione_alla_programmazione_concorrente/08-comunicazione-sincronizzazione.md)
9. [I problemi della concorrenza](A.01-introduzione_alla_programmazione_concorrente/09-problemi-della-concorrenza.md)
10. [Parallelismo reale: multicore e DMA](A.01-introduzione_alla_programmazione_concorrente/10-parallelismo-reale.md)
11. [Progettare, testare e fare debug](A.01-introduzione_alla_programmazione_concorrente/11-progettazione-test-debug.md)
12. [Progetto finale](A.01-introduzione_alla_programmazione_concorrente/12-progetto-finale.md)
13. [Soluzioni dei quiz](A.01-introduzione_alla_programmazione_concorrente/13-soluzioni-quiz.md)

💻 **Esempi pratici:** [esempi/](A.01-introduzione_alla_programmazione_concorrente/esempi/README.md) · **Esercitazioni:** [ES01 - Sistema Controllo LED](A.01-introduzione_alla_programmazione_concorrente/esercizi/ES01-SistemaControlloLED/README.md)

---

### Modulo 2: Dal programma al processo

📂 **Cartella del modulo:** [B.01-dal_programma_al_processo](B.01-dal_programma_al_processo/)

📚 **Guide del modulo:**
- [Concetti fondamentali sui processi](B.01-dal_programma_al_processo/01-concetti_fondamentali_sui_processi.md)
- [Il ruolo del kernel nella gestione dei processi](B.01-dal_programma_al_processo/03-il_ruolo_del_kernel_nella_gestione_dei_processi.md)
- [Panoramica sulle system call](B.01-dal_programma_al_processo/04-panoramica_sulle_system_call.md)
- [Ciclo di vita e stati dei processi](B.01-dal_programma_al_processo/05-ciclo_di_vita_e_stati_dei_processi.md)
- [Differenze tra processo e thread](B.01-dal_programma_al_processo/06-differenze_tra_processo_e_thread.md)
- [Multitasking e schedulazione](B.01-dal_programma_al_processo/07-multitasking_e_schedulazione.md)

🛠 **Esercitazioni:** [Installazione di Git sul PC di casa](B.01-dal_programma_al_processo/esercizi/01-installazione-di-git.md) · [Git senza privilegi amministrativi](B.01-dal_programma_al_processo/esercizi/02-installazione-git-no-admin.md) · [Git e GitHub](B.01-dal_programma_al_processo/esercizi/03-Git_e_GitHub.md)

---

### Moduli 3–6: processi nei sistemi Linux (in preparazione)

| Modulo | Cartella | Stato |
| --- | --- | --- |
| 3 – System call per la gestione dei processi | `B.02-system_call_per_la_gestione_dei_processi/` | 🚧 In preparazione |
| 4 – Le system call exit e wait | `B.03-le_system_call_exit_e_wait/` | 🚧 In preparazione |
| 5 – Le system call exec | `B.04-le_system_call_exec/` | 🚧 In preparazione |
| 6 – Sincronizzazione dei processi tramite segnali | `B.05-sincronizzazione_dei_processi_tramite_segnali/` | 🚧 In preparazione |

---

### Modulo 7: La comunicazione tra processi

📂 **Cartella del modulo:** [B.06-la_comunicazione_tra_processi](B.06-la_comunicazione_tra_processi/README.md)

📘 **Guida del modulo** ([indice](B.06-la_comunicazione_tra_processi/README.md))

1. [Introduzione alla comunicazione tra processi](B.06-la_comunicazione_tra_processi/01-introduzione_ipc.md)
2. [Le pipe](B.06-la_comunicazione_tra_processi/02-pipe.md)
3. [Le FIFO (named pipe)](B.06-la_comunicazione_tra_processi/03-fifo.md)
4. [Memoria condivisa e semafori](B.06-la_comunicazione_tra_processi/04-memoria_condivisa_e_semafori.md)
5. [Code di messaggi e socket locali](B.06-la_comunicazione_tra_processi/05-code_di_messaggi_e_socket.md)

💻 **Esempi:** [26 programmi in C e in Python](B.06-la_comunicazione_tra_processi/esempi/README.md) · 🛠 **Esercizi:** [13 esercizi su tre livelli](B.06-la_comunicazione_tra_processi/esercizi/README.md) · 🐚 **Progetto:** [la mini shell](B.06-la_comunicazione_tra_processi/esercizi/03-avanzato.md#progetto-di-fine-modulo-la-mini-shell)

---

### Modulo 8: I thread in Java – le basi

📂 **Cartella del modulo:** [C.01-i_thread_java](C.01-i_thread_java/README.md)

📘 **Guida del modulo** ([indice](C.01-i_thread_java/README.md))

1. [Dai processi ai thread](C.01-i_thread_java/01-dai_processi_ai_thread.md)
2. [Creare e gestire i thread](C.01-i_thread_java/02-creare_e_gestire_i_thread.md)

💻 **Esempi:** [13 programmi Java](C.01-i_thread_java/esempi/README.md) · 🛠 **Esercizi:** [15 esercizi su tre livelli](C.01-i_thread_java/esercizi/README.md)

---

### Modulo 9: Comunicazione e sincronizzazione di base nei thread

📂 **Cartella del modulo:** [C.02-comunicazione_e_sincronizzazione_base_nei_thread](C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md)

📘 **Guida del modulo** ([indice](C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md))

1. [Race condition e `synchronized`](C.02-comunicazione_e_sincronizzazione_base_nei_thread/01-race_condition_e_synchronized.md)
2. [Comunicazione tra thread: `wait()` e `notify()`](C.02-comunicazione_e_sincronizzazione_base_nei_thread/02-comunicazione_tra_thread.md)

💻 **Esempi:** [14 programmi Java](C.02-comunicazione_e_sincronizzazione_base_nei_thread/esempi/README.md) · 🛠 **Esercizi:** [16 esercizi su tre livelli](C.02-comunicazione_e_sincronizzazione_base_nei_thread/esercizi/README.md) · 🍕 **Progetto:** [la pizzeria](C.02-comunicazione_e_sincronizzazione_base_nei_thread/esercizi/03-avanzato.md#progetto-di-fine-modulo-la-pizzeria)

---

### Modulo 10: Sincronizzazione avanzata in Java

📂 **Cartella del modulo:** [C.03-sincronizzazione_avanzata_in_java](C.03-sincronizzazione_avanzata_in_java/README.md)

📘 **Guida del modulo** ([indice](C.03-sincronizzazione_avanzata_in_java/README.md))

1. [Visibilità e Java Memory Model](C.03-sincronizzazione_avanzata_in_java/01-java_memory_model.md)
2. [I problemi classici della concorrenza](C.03-sincronizzazione_avanzata_in_java/02-problemi_classici.md)
3. [Lock espliciti e variabili atomiche](C.03-sincronizzazione_avanzata_in_java/03-lock_e_variabili_atomiche.md)

💻 **Esempi:** [25 programmi Java](C.03-sincronizzazione_avanzata_in_java/esempi/README.md) · 🛠 **Esercizi:** [17 esercizi su tre livelli](C.03-sincronizzazione_avanzata_in_java/esercizi/README.md) · 🏭 **Progetto:** [il magazzino automatizzato](C.03-sincronizzazione_avanzata_in_java/esercizi/03-avanzato.md#progetto-di-fine-modulo-il-magazzino-automatizzato)

---

### Modulo 11: La libreria `java.util.concurrent`

📂 **Cartella del modulo:** [C.04-java_util_concurrent](C.04-java_util_concurrent/README.md) – 🚧 in preparazione (indice pronto): thread pool ed Executor, collezioni concorrenti, sincronizzatori.

---

## Materiale da riorganizzare

La cartella `T02-Processi-Linux/` contiene il materiale della versione precedente del corso sui processi in Linux con Python, in attesa di essere distribuito nei moduli 3–6.

### Processi nei sistemi Linux con Python (versione precedente)

📂 **Cartella:** [T02-Processi-Linux](T02-Processi-Linux/README.md)

📚 **Guide:**
- [01 - Modello Processi](T02-Processi-Linux/01-modello-processi.md)
- [02 - System Call](T02-Processi-Linux/02-system-call.md)
- [02b - Differenze nei linguaggi C e Java](<T02-Processi-Linux/02b-differenze nei linguaggi C e Java.md>)
- [03 - Processi Python os](T02-Processi-Linux/03-processi-python-os.md)
- [04 - Modulo multiprocessing](T02-Processi-Linux/04-multiprocessing.md)
- [05 - Comunicazione IPC](T02-Processi-Linux/05-ipc.md)
- [06 - Sincronizzazione](T02-Processi-Linux/06-sincronizzazione.md)
- [Creazione e gestione dei processi (slide)](<T02-Processi-Linux/Slide2-Creazione e Gestione dei Processi/>)
- [Sincronizzazione dei processi tramite segnali (slide)](<T02-Processi-Linux/Slide3-Sincronizzazione dei processi tramite Segnali/03-Sincronizzazione_processi_tramite_Segnali.md>)

💻 **Esempi pratici:** [esempi/](T02-Processi-Linux/esempi/)

**Contenuti:**

1. **Il modello a processi**
   - Definizione e ciclo di vita di un processo
   - Process Control Block (PCB)
   - Stati di un processo
   - Context switching

2. **System call per la gestione dei processi**
   - `fork()` - creazione di processi
   - `exec()` - sostituzione dell'immagine del processo
   - `wait()` e `waitpid()` - sincronizzazione padre-figlio
   - `exit()` - terminazione di un processo
   - `getpid()` e `getppid()` - identificatori di processo

3. **Processi in Python con il modulo `os`**
   - `os.fork()` - creazione di processi figli
   - `os.execv()` e varianti - esecuzione di programmi
   - `os.wait()` - attesa terminazione processi figli
   - Gestione dei processi zombie e orfani
   - Esempi pratici di creazione e gestione processi

4. **Il modulo `multiprocessing` in Python**
   - Classe `Process`
   - Creazione e avvio di processi
   - `join()` e `is_alive()`
   - Pool di processi
   - Passaggio di parametri ai processi

5. **Comunicazione tra processi (IPC)**
   - **Pipe**
     - Pipe anonime con `os.pipe()`
     - `multiprocessing.Pipe()`
   - **Code (Queue)**
     - `multiprocessing.Queue()`
     - Produttore-Consumatore con code
   - **Memoria condivisa**
     - `multiprocessing.Value` e `multiprocessing.Array`
     - `multiprocessing.shared_memory`
   - **Segnali**
     - Modulo `signal` in Python
     - Gestione dei segnali comuni (SIGTERM, SIGINT, SIGUSR1, SIGUSR2)

6. **Sincronizzazione tra processi**
   - `multiprocessing.Lock`
   - `multiprocessing.Semaphore`
   - `multiprocessing.Event`
   - `multiprocessing.Condition`
   - `multiprocessing.Barrier`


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

