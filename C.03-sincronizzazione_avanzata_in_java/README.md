# Modulo 10 – Sincronizzazione avanzata in Java

*Guida al modulo: che cosa vede un thread della memoria scritta da un altro, quali errori nascono quando più thread si contendono le risorse e quali strumenti offre Java oltre a `synchronized`. Con esempi, best practice, esercizi, domande di verifica e un progetto finale.*

Nei moduli [8](../C.01-i_thread_java/README.md) e [9](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md) abbiamo creato i thread, protetto i dati condivisi con `synchronized` e fatto collaborare i thread con `wait()` e `notify()`. Bastano per molti programmi, ma lasciano aperte tre domande:

- **Visibilità**: perché un thread a volte non “vede” un valore scritto da un altro, anche senza race condition? Risponde il **Java Memory Model**.
- **Errori di coordinamento**: che cosa succede quando i thread si aspettano a vicenda per sempre (deadlock), si danno precedenza all’infinito (livelock) o non ottengono mai la risorsa (starvation)?
- **Strumenti più flessibili**: come si attende un lock con un timeout, come si separano lettori e scrittori, come si aggiorna un contatore senza lock?

Lo studio dei thread Java è diviso in quattro moduli:

| Modulo | Contenuto |
| --- | --- |
| [8 – I thread in Java: le basi](../C.01-i_thread_java/README.md) | Processi e thread, creazione e gestione dei thread, stati, interruzione, virtual thread |
| [9 – Comunicazione e sincronizzazione di base nei thread](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md) | Race condition, `synchronized`, classi thread-safe, `wait()`/`notify()`, produttore-consumatore |
| **10 – Sincronizzazione avanzata in Java** (questo modulo) | Java Memory Model e `volatile`, problemi classici (deadlock, starvation…), lock espliciti e variabili atomiche |
| [11 – La libreria `java.util.concurrent`](../C.04-java_util_concurrent/README.md) | Thread pool ed Executor, collezioni concorrenti, sincronizzatori |

---

## Obiettivi del modulo

Al termine del modulo saprai:

- spiegare perché serve `volatile` e che cosa garantisce la relazione *happens-before*;
- pubblicare in modo sicuro un oggetto condiviso e sfruttare l’immutabilità;
- riconoscere deadlock, livelock, starvation e inversione di priorità, e applicare le contromisure;
- risolvere i problemi classici: filosofi a cena, lettori-scrittori, barbiere addormentato;
- usare `ReentrantLock`, `Condition`, `ReadWriteLock`, `StampedLock` e le variabili atomiche, scegliendo lo strumento adatto.

**Prerequisiti**: [modulo 8 – I thread in Java: le basi](../C.01-i_thread_java/README.md) e [modulo 9 – Comunicazione e sincronizzazione di base nei thread](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md).

---

## Struttura della cartella

```
C.03-sincronizzazione_avanzata_in_java/
├── README.md        ← sei qui: indice del modulo
├── 01-…md … 03-…md  ← GUIDA in 3 capitoli
├── esempi/          ← 25 programmi Java commentati, numerati 01-…java … 25-…java
└── esercizi/        ← 17 esercizi in tre file (base, intermedio, avanzato) e progetto di fine modulo
    └── soluzioni/   ← soluzioni per il docente: escluse dal repository con .gitignore
```

---

## 📘 Guida

| # | Capitolo | Argomenti principali | Esempi | Esercizi |
| --- | --- | --- | --- | --- |
| 1 | [Visibilità e Java Memory Model](01-java_memory_model.md) | Registri, cache e compilatore; relazione *happens-before*; `volatile` (visibilità sì, atomicità no); riordino delle istruzioni; pubblicazione sicura, campi `final`, fuga di `this`; singleton e double-checked locking; `long`/`double`; false sharing | 01–08 | 01–05 |
| 2 | [I problemi classici della concorrenza](02-problemi_classici.md) | Sicurezza e vitalità; deadlock e condizioni di Coffman; prevenzione (ordine dei lock, chiamate aperte); thread dump e `jstack`; filosofi a cena; livelock; starvation ed equità; inversione di priorità; lettori-scrittori; barbiere addormentato | 09–15 | 06–11 |
| 3 | [Lock espliciti e variabili atomiche](03-lock_e_variabili_atomiche.md) | Limiti di `synchronized`; `ReentrantLock`, `tryLock`, `lockInterruptibly`, lock equi; `Condition`; `ReentrantReadWriteLock`, `StampedLock`; variabili atomiche; Compare-And-Swap e algoritmi lock-free; problema ABA; `LongAdder`; quale strumento scegliere | 16–25 | 12–17 |

**Struttura di ogni capitolo**: obiettivi, teoria con esempi di codice commentati, best practice, errori frequenti, elenco degli esercizi del capitolo e domande di verifica con le risposte. Il testo completo degli esercizi è nella cartella `esercizi/`, diviso per livello (★ base, ★★ intermedio, ★★★ avanzato).

📂 **[Esempi](esempi/README.md)** · 🛠 **[Esercizi](esercizi/README.md)**: [★ base](esercizi/01-base.md) · [★★ intermedio](esercizi/02-intermedio.md) · [★★★ avanzato](esercizi/03-avanzato.md) · 🏭 **[Progetto di fine modulo: il magazzino automatizzato](esercizi/03-avanzato.md#progetto-di-fine-modulo-il-magazzino-automatizzato)**

---

## Percorso consigliato

1. Con il capitolo 1 esegui l’esempio 01 (il thread che non si ferma) e poi il 02 (lo stesso con `volatile`); con l’esempio 03 verifica che `volatile` non basta per un contatore. Risolvi gli esercizi 01, 02 e 03.
2. Studia pubblicazione sicura e singleton con gli esempi 06 e 07, poi risolvi l’esercizio 04.
3. Con il capitolo 2 esegui l’esempio 09 e, mentre è bloccato, prova `jstack`; poi confrontalo con il 10. Risolvi gli esercizi 06, 07 e 08.
4. Studia i problemi classici con gli esempi 11–15 e risolvi l’esercizio 09.
5. Con il capitolo 3 riscrivi con `ReentrantLock` un monitor del modulo 9 (esercizio 12), poi studia `Condition` (esempio 20), `ReadWriteLock` (esempio 21) e le variabili atomiche (esempi 23–25). Risolvi gli esercizi 13, 14 e 15.
6. Concludi con il progetto del magazzino e prosegui con il [modulo 11](../C.04-java_util_concurrent/README.md).

Per trovare un deadlock in un programma in esecuzione serve un *thread dump*: usa `jstack <pid>` oppure premi `Ctrl+\` (Linux) / `Ctrl+Break` (Windows) nel terminale del programma. Le istruzioni per compilare ed eseguire gli esempi sono nel [modulo 8](../C.01-i_thread_java/README.md#come-compilare-ed-eseguire-gli-esempi).

---

## Quale strumento scelgo?

| Esigenza | Strumento | Capitolo |
| --- | --- | --- |
| Un flag scritto da un thread e letto da altri | `volatile boolean` | 1 |
| Uno stato composto che cambia di rado | Oggetto immutabile in un campo `volatile` | 1 |
| Un singleton pigro | Classe *holder* | 1 |
| Più lock da prendere insieme | Ordine globale dei lock, oppure `tryLock` | 2, 3 |
| Attesa di un lock con timeout o annullabile | `tryLock(tempo)`, `lockInterruptibly()` | 3 |
| Più condizioni di attesa sullo stesso stato | `ReentrantLock` + `Condition` | 3 |
| Dati letti spesso e scritti di rado | `ReentrantReadWriteLock`, `StampedLock` | 3 |
| Contatori, identificativi, massimi | `AtomicInteger`, `AtomicLong`, `LongAdder` | 3 |

---

## Dal modulo 1 ai thread Java

| FreeRTOS e sistemi embedded (modulo 1) | Java (questo modulo) |
| --- | --- |
| Variabili condivise con un’ISR dichiarate `volatile` in C | `volatile` in Java (con garanzie più forti: happens-before) |
| Sezione critica con interrupt disabilitati | `synchronized`, `ReentrantLock` |
| `xSemaphoreTake(mutex, timeout)` | `tryLock(tempo, unità)` |
| Ereditarietà della priorità dei mutex | Inversione di priorità (§ 2.9) |
| Operazioni atomiche del processore | Variabili atomiche e Compare-And-Swap |

---

## Per approfondire

- [Java Concurrency Tutorial](https://docs.oracle.com/javase/tutorial/essential/concurrency/) (Oracle), sezioni *Liveness*, *Lock Objects* e *Atomic Variables*.
- [Java Language Specification, capitolo 17 – Threads and Locks](https://docs.oracle.com/javase/specs/jls/se21/html/jls-17.html) (il Java Memory Model).
- Documentazione dei package [`java.util.concurrent.locks`](https://docs.oracle.com/en/java/javase/21/docs/api/java.base/java/util/concurrent/locks/package-summary.html) e [`java.util.concurrent.atomic`](https://docs.oracle.com/en/java/javase/21/docs/api/java.base/java/util/concurrent/atomic/package-summary.html).
- Brian Goetz, *Java Concurrency in Practice*, capitoli 3, 10, 13, 15 e 16.
- Gli stessi problemi visti sui microcontrollori: [I problemi della concorrenza](../A.01-introduzione_alla_programmazione_concorrente/09-problemi-della-concorrenza.md) (modulo 1).

---

[⬅ Modulo 9 – Comunicazione e sincronizzazione di base nei thread](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md) · [Indice del corso](../README.md) · [Modulo 11 – La libreria java.util.concurrent ➡](../C.04-java_util_concurrent/README.md)
