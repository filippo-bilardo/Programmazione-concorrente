# Corso di Programmazione Concorrente

## Indice del Corso

### Modulo 1: Introduzione alla Programmazione Concorrente

📂 **Cartella del modulo:** [01-introduzione_alla_programmazione_concorrente](01-introduzione_alla_programmazione_concorrente/README.md)

📘 **Guida del modulo** ([indice](01-introduzione_alla_programmazione_concorrente/README.md))

*Introduzione generale*

1. [Introduzione alla programmazione concorrente](01-introduzione_alla_programmazione_concorrente/01-introduzione-alla-concorrenza.md)
2. [Multitasking nella vita quotidiana](01-introduzione_alla_programmazione_concorrente/02-multitasking-vita-quotidiana.md)

*Sistemi embedded: bare metal e RTOS*

3. [La concorrenza nei sistemi embedded](01-introduzione_alla_programmazione_concorrente/03-concorrenza-nei-sistemi-embedded.md)
4. [Super-loop e polling](01-introduzione_alla_programmazione_concorrente/04-polling-e-super-loop.md)
5. [Interrupt](01-introduzione_alla_programmazione_concorrente/05-interrupt.md)
6. [Multitasking cooperativo e macchine a stati](01-introduzione_alla_programmazione_concorrente/06-multitasking-cooperativo-fsm.md)
7. [Introduzione agli RTOS (FreeRTOS)](01-introduzione_alla_programmazione_concorrente/07-rtos-freertos.md)
8. [Comunicazione e sincronizzazione tra task](01-introduzione_alla_programmazione_concorrente/08-comunicazione-sincronizzazione.md)
9. [I problemi della concorrenza](01-introduzione_alla_programmazione_concorrente/09-problemi-della-concorrenza.md)
10. [Parallelismo reale: multicore e DMA](01-introduzione_alla_programmazione_concorrente/10-parallelismo-reale.md)
11. [Progettare, testare e fare debug](01-introduzione_alla_programmazione_concorrente/11-progettazione-test-debug.md)
12. [Progetto finale](01-introduzione_alla_programmazione_concorrente/12-progetto-finale.md)
13. [Soluzioni dei quiz](01-introduzione_alla_programmazione_concorrente/13-soluzioni-quiz.md)

💻 **Esempi pratici:** [esempi/](01-introduzione_alla_programmazione_concorrente/esempi/README.md) · **Esercitazioni:** [ES01 - Sistema Controllo LED](01-introduzione_alla_programmazione_concorrente/esercizi/ES01-SistemaControlloLED/README.md)

---

### Modulo 2: Dal programma al processo

📂 **Cartella del modulo:** [02-dal_programma_al_processo](02-dal_programma_al_processo/)

📚 **Guide del modulo:**
- [Concetti fondamentali sui processi](02-dal_programma_al_processo/01-concetti_fondamentali_sui_processi.md)
- [Il ruolo del kernel nella gestione dei processi](02-dal_programma_al_processo/03-il_ruolo_del_kernel_nella_gestione_dei_processi.md)
- [Panoramica sulle system call](02-dal_programma_al_processo/04-panoramica_sulle_system_call.md)
- [Ciclo di vita e stati dei processi](02-dal_programma_al_processo/05-ciclo_di_vita_e_stati_dei_processi.md)
- [Differenze tra processo e thread](02-dal_programma_al_processo/06-differenze_tra_processo_e_thread.md)
- [Multitasking e schedulazione](02-dal_programma_al_processo/07-multitasking_e_schedulazione.md)

🛠 **Esercitazioni:** [Installazione di Git sul PC di casa](02-dal_programma_al_processo/esercizi/01-installazione-di-git.md) · [Git senza privilegi amministrativi](02-dal_programma_al_processo/esercizi/02-installazione-git-no-admin.md) · [Git e GitHub](02-dal_programma_al_processo/esercizi/03-Git_e_GitHub.md)

---

### Moduli 3–7: processi nei sistemi Linux (in preparazione)

| Modulo | Cartella | Stato |
| --- | --- | --- |
| 3 – System call per la gestione dei processi | `03-system_call_per_la_gestione_dei_processi/` | 🚧 In preparazione |
| 4 – Le system call exit, wait ed exec | `04-le_system_call_exit,_wait_ed_exec/` | 🚧 In preparazione |
| 5 – Le system call exec | `05-le_system_call_exec/` | 🚧 In preparazione |
| 6 – Sincronizzazione dei processi tramite segnali | `06-sincronizzazione_dei_processi_tramite_segnali/` | 🚧 In preparazione |
| 7 – La comunicazione tra processi | `07-la_comunicazione_tra_processi/` | 🚧 In preparazione |

---

## Materiale da riorganizzare

Le cartelle `T02-…` e `T03-…` contengono il materiale delle versioni precedenti del corso, in attesa di essere distribuito nei nuovi moduli.

### T02 – Processi nei sistemi Linux con Python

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

### T03 – Thread in C e in Java

📂 **Cartella:** [T03-Thread](T03-Thread/)

📚 **Guide:**
- [Introduzione ai thread (C)](<T03-Thread/Slide4-C Thread/01 Introduzione ai thread.md>)
- [Thread in Java – indice](T03-Thread/Thread-Java/README.md)
- [01 - Introduzione Thread](T03-Thread/Thread-Java/01-introduzione-thread.md) - Creazione, stati, API base, daemon, priorità
- [02 - Sincronizzazione](T03-Thread/Thread-Java/02-sincronizzazione.md) - `synchronized`, wait/notify, deadlock, volatile, immutabilità
- [02b - Problemi classici della concorrenza](T03-Thread/Thread-Java/02-problemi_classici_concorrenza.md) - Produttore-consumatore, lettori-scrittori, filosofi, barbiere
- [03 - Memory Model](T03-Thread/Thread-Java/03-memory-model.md) - JMM, volatile, happens-before, atomicità, safe publication
- [04 - Executor Framework](T03-Thread/Thread-Java/04-executor-framework.md) - Pool, Callable, Future, CompletableFuture, schedulazione
- [05 - Concurrent Collections](T03-Thread/Thread-Java/05-concurrent-collections.md) - ConcurrentHashMap, BlockingQueue, CopyOnWriteArrayList
- [06 - Lock e Atomic](T03-Thread/Thread-Java/06-lock-atomic.md) - ReentrantLock, ReadWriteLock, StampedLock, AtomicInteger, CAS

💻 **Esempi pratici:** [esempi/](T03-Thread/Thread-Java/esempi/)

**Contenuti:**

1. **Introduzione ai thread**
   - Thread vs Processi (spazio memoria condiviso, context switch veloce)
   - Stati thread: NEW, RUNNABLE, RUNNING, WAITING, BLOCKED, TERMINATED
   - Creazione: estendere `Thread`, implementare `Runnable`, lambda expressions
   - API base: start(), run(), join(), sleep(), interrupt()
   - Thread daemon e priorità
   - Thread groups

2. **Sincronizzazione dei thread**
   - Race condition e problemi di concorrenza
   - **Synchronized**
     - Metodi sincronizzati (su istanza o classe)
     - Blocchi sincronizzati (lock esplicito su oggetti)
     - Monitor object (intrinsic lock)
     - Rientranza (reentrant lock)
   - **Comunicazione tra thread**
     - wait() - rilascia lock e attende
     - notify() - sveglia un thread
     - notifyAll() - sveglia tutti i thread
     - Pattern Producer-Consumer
   - **Deadlock**
     - Cause: ordine lock non deterministico
     - Prevenzione: ordine fisso, tryLock(), timeout
   - **Volatile keyword**
     - Garanzie: visibilità, ordering (no reordering)
     - Limitazioni: NON garantisce atomicità per operazioni composite
   - **Atomic variables**
     - AtomicInteger, AtomicLong, AtomicBoolean, AtomicReference
     - Operazioni atomiche: incrementAndGet(), compareAndSet()
     - Compare-And-Swap (CAS) - operazione hardware lock-free
     - Performance superiori rispetto a synchronized

3. **Java Memory Model (JMM)**
   - Architettura memoria: CPU cache, main memory
   - Happens-Before relationship
   - Regole JMM: program order, monitor lock, volatile variable, thread start/join
   - Reordering e ottimizzazioni compiler/CPU
   - Atomicità operazioni (32-bit atomico, 64-bit NO senza volatile)
   - Safe publication patterns

4. **Executor Framework**
   - Interfacce: Executor, ExecutorService, ScheduledExecutorService
   - Factory methods:
     - newFixedThreadPool(n) - pool fisso
     - newCachedThreadPool() - pool dinamico
     - newSingleThreadExecutor() - esecuzione seriale
     - newScheduledThreadPool(n) - task periodici
     - newWorkStealingPool() - ForkJoinPool con work-stealing
   - Callable e Future - task con ritorno valore
   - invokeAll() e invokeAny() - esecuzione batch
   - ThreadPoolExecutor - configurazione avanzata pool
   - CompletableFuture (Java 8+) - API fluent per composizione asincrona

5. **Concurrent Collections**
   - **ConcurrentHashMap**
     - Lock segmentati (alta concorrenza)
     - Operazioni atomiche: putIfAbsent(), compute(), merge()
     - Bulk operations: forEach(), search(), reduce()
   - **CopyOnWriteArrayList/Set**
     - Copy-on-Write: ogni modifica copia array
     - Ottimizzate per read-heavy workload
     - Iterator snapshot (no ConcurrentModificationException)
   - **BlockingQueue**
     - ArrayBlockingQueue - bounded con array
     - LinkedBlockingQueue - optionally bounded
     - PriorityBlockingQueue - coda con priorità
     - DelayQueue - elementi disponibili dopo delay
     - SynchronousQueue - handoff diretto (no capacità)
   - **ConcurrentSkipListMap/Set** - collezioni ordinate thread-safe

6. **Lock espliciti**
   - **ReentrantLock**
     - tryLock() - acquisizione non bloccante
     - tryLock(timeout) - acquisizione con timeout
     - lockInterruptibly() - lock interrompibile
     - Fair vs unfair lock
   - **ReadWriteLock**
     - Lock separati: readLock() e writeLock()
     - Multipli reader O singolo writer
     - Ottimo per read-heavy workload
   - **StampedLock** (Java 8+)
     - Optimistic read - nessun lock per letture
     - Validation - controllo consistenza
     - Performance massime
   - **Condition variables**
     - Alternative a wait/notify più flessibili
     - Condition multiple per lock singolo

8. **Problemi classici di sincronizzazione**
   - Produttore-Consumatore
   - Lettori-Scrittori
   - Filosofi a cena
   - Barbiere addormentato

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

