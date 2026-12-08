# Capitolo 3 – Lock espliciti e variabili atomiche

*`synchronized` è semplice ma rigido: non permette di rinunciare a un lock, di interrompere un’attesa o di avere più code di attesa. Il capitolo presenta i lock espliciti di `java.util.concurrent.locks` e le variabili atomiche basate sul Compare-And-Swap, e aiuta a scegliere lo strumento giusto per ogni situazione.*

> [← I problemi classici della concorrenza](02-problemi_classici.md) · [Indice](README.md)

## Obiettivi

- Conoscere i limiti di `synchronized` e quando conviene un lock esplicito.
- Usare `ReentrantLock` con lo schema `lock()` / `try` / `finally` / `unlock()`.
- Evitare deadlock e attese infinite con `tryLock()` e `lockInterruptibly()`.
- Scegliere tra lock equi e non equi.
- Usare più `Condition` sullo stesso lock, `ReentrantReadWriteLock` e `StampedLock`.
- Usare le **variabili atomiche** e capire il funzionamento del **Compare-And-Swap**.
- Scegliere lo strumento adatto a ogni situazione.

---

## 3.1 I limiti di `synchronized`

`synchronized` è semplice e sicuro: il lock viene rilasciato automaticamente all’uscita dal blocco, anche in caso di eccezione. Per molti programmi basta. Ma ha dei limiti:

| Limite di `synchronized` | Conseguenza | Alternativa |
| --- | --- | --- |
| L’attesa del lock non ha un **timeout** | Un deadlock è definitivo | `tryLock(tempo)` |
| L’attesa del lock **non è interrompibile** | Un thread `BLOCKED` ignora `interrupt()` | `lockInterruptibly()` |
| Il lock **non è equo** | Possibile starvation | `new ReentrantLock(true)` |
| Una sola coda di attesa per oggetto | `notifyAll()` sveglia anche chi non può proseguire | Più `Condition` |
| I lettori si escludono a vicenda | Poco parallelismo per dati letti spesso | `ReentrantReadWriteLock`, `StampedLock` |
| Il lock va preso e rilasciato **nello stesso blocco** | Non si può prendere in un metodo e rilasciare in un altro | `lock()` / `unlock()` |

Il package `java.util.concurrent.locks` offre lock **espliciti**, cioè oggetti con metodi, che superano questi limiti. In cambio è il programmatore a doversi ricordare di **rilasciarli**.

## 3.2 `ReentrantLock`

`ReentrantLock` ha la stessa semantica di `synchronized`: mutua esclusione, visibilità (il rilascio happens-before l’acquisizione successiva) e rientranza. Lo schema d’uso è **sempre** questo:

```java
private final ReentrantLock lock = new ReentrantLock();

void incrementa() {
    lock.lock();            // FUORI dal try
    try {
        valore++;           // sezione critica
    } finally {
        lock.unlock();      // SEMPRE nel finally
    }
}
```

- `lock()` va **prima** del `try`: se fallisse dentro il `try`, il `finally` chiamerebbe `unlock()` su un lock non posseduto (`IllegalMonitorStateException`).
- `unlock()` va **nel `finally`**: se la sezione critica lancia un’eccezione e `unlock()` non viene eseguito, il lock resta preso **per sempre** e tutti gli altri thread si bloccano.

| Metodo | Che cosa fa |
| --- | --- |
| `lock()` / `unlock()` | Acquisisce / rilascia il lock |
| `tryLock()` | Prova ad acquisire subito; restituisce `false` se è occupato |
| `tryLock(tempo, unità)` | Aspetta al massimo il tempo indicato |
| `lockInterruptibly()` | Aspetta, ma l’attesa si può interrompere |
| `newCondition()` | Crea una coda di attesa associata al lock |
| `getHoldCount()`, `isLocked()`, `isHeldByCurrentThread()`, `getQueueLength()` | Informazioni utili per test e diagnostica |

> 💻 **Esempio 16** – [`16-reentrant_lock.java`](esempi/16-reentrant_lock.java): contatore corretto, rientranza (`getHoldCount` sale a 2) e un `unlock()` dimenticato che blocca il lock per sempre.

## 3.3 `tryLock`: rinunciare invece di aspettare per sempre

Con `tryLock` un thread che non ottiene il lock può fare altro: rinunciare, segnalare un errore, oppure rilasciare i lock che ha già e riprovare. È il modo per rompere le condizioni di Coffman *possesso e attesa* e *nessuna prelazione*.

```java
while (true) {
    primo.lock();
    try {
        if (secondo.tryLock(50, TimeUnit.MILLISECONDS)) {
            try {
                lavora();                     // ho entrambi i lock
                return;
            } finally {
                secondo.unlock();
            }
        }
    } finally {
        primo.unlock();                       // rilascio il primo in ogni caso
    }
    Thread.sleep(ThreadLocalRandom.current().nextInt(10, 100));   // backoff casuale contro il livelock
}
```

> 💻 **Esempio 17** – [`17-try_lock.java`](esempi/17-try_lock.java): lo scenario stampante/scanner dell’esempio 09 con `tryLock`: qualche rinuncia, nessun deadlock.

## 3.4 `lockInterruptibly`: un’attesa che si può annullare

Un thread `BLOCKED` all’ingresso di un blocco `synchronized` **ignora** `interrupt()`: il flag viene impostato, ma il thread continua ad aspettare. Con `lockInterruptibly()` invece l’attesa termina con `InterruptedException`. Serve per poter **annullare** un’operazione (l’utente preme *Annulla*, il programma si sta chiudendo) anche se il lock non si libera.

```java
try {
    lock.lockInterruptibly();
    try {
        lavora();
    } finally {
        lock.unlock();
    }
} catch (InterruptedException e) {
    // attesa annullata: non ho il lock, quindi NON chiamo unlock()
}
```

> 💻 **Esempio 18** – [`18-lock_interrompibile.java`](esempi/18-lock_interrompibile.java): con `synchronized` l’impaziente aspetta 2 secondi nonostante l’interruzione; con `lockInterruptibly()` smette dopo 0,3 s.

## 3.5 Lock equi e non equi

```java
new ReentrantLock();        // non equo (predefinito)
new ReentrantLock(true);    // equo
```

- Un lock **non equo** permette a un thread che arriva di “scavalcare” quelli in coda, se in quel momento il lock è libero. È più veloce, perché evita di svegliare un thread addormentato quando un altro è già pronto, ma può causare starvation.
- Un lock **equo** assegna il lock al thread che aspetta da più tempo. Nessuna starvation, ma più cambi di contesto e quindi meno operazioni al secondo.

> 💻 **Esempio 19** – [`19-lock_equo.java`](esempi/19-lock_equo.java): con il lock non equo il thread più fortunato entra anche molte volte più del meno fortunato; con il lock equo gli ingressi sono quasi identici.

Si usa il lock equo solo quando serve davvero una garanzia di equità. Nota: `tryLock()` senza parametri **non** rispetta l’equità nemmeno su un lock equo.

## 3.6 `Condition`: più code di attesa sullo stesso lock

Con `wait()`/`notify()` ogni oggetto ha **una sola** coda di attesa. Nel produttore-consumatore produttori e consumatori aspettano insieme, e `notifyAll()` sveglia tutti, anche chi non può proseguire. Un `ReentrantLock` può creare più **`Condition`**, ognuna con la propria coda:

| Monitor intrinseco | Lock esplicito |
| --- | --- |
| `synchronized (this) { ... }` | `lock.lock(); try { ... } finally { lock.unlock(); }` |
| `wait()` | `condizione.await()` |
| `wait(ms)` | `condizione.await(tempo, unità)` (restituisce `false` se il tempo è scaduto) |
| `notify()` | `condizione.signal()` |
| `notifyAll()` | `condizione.signalAll()` |

```java
private final ReentrantLock lock = new ReentrantLock();
private final Condition nonPieno = lock.newCondition();   // qui aspettano i produttori
private final Condition nonVuoto = lock.newCondition();   // qui aspettano i consumatori

void inserisci(int x) throws InterruptedException {
    lock.lock();
    try {
        while (quanti == dati.length) nonPieno.await();
        // ...inserisci x...
        nonVuoto.signal();                                 // sveglia solo un consumatore
    } finally {
        lock.unlock();
    }
}
```

Le regole del modulo 9 restano valide: `await()` solo tenendo il lock, **sempre in un `while`**. Con code separate per condizioni diverse, `signal()` diventa sicuro: chi viene svegliato aspetta proprio la condizione che è diventata vera.

> 💻 **Esempio 20** – [`20-condition.java`](esempi/20-condition.java): buffer limitato con due `Condition`, 100.000 elementi trasferiti senza perdite.

## 3.7 `ReentrantReadWriteLock`

È la soluzione pronta del problema lettori-scrittori (capitolo 2). Contiene due lock collegati:

- `readLock()`: **condiviso**, più lettori insieme se nessuno scrive;
- `writeLock()`: **esclusivo**, uno scrittore e nessun lettore.

```java
private final ReadWriteLock rw = new ReentrantReadWriteLock();

Double prezzo(String prodotto) {
    rw.readLock().lock();
    try { return prezzi.get(prodotto); }
    finally { rw.readLock().unlock(); }
}

void aggiorna(String prodotto, double prezzo) {
    rw.writeLock().lock();
    try { prezzi.put(prodotto, prezzo); }
    finally { rw.writeLock().unlock(); }
}
```

> 💻 **Esempio 21** – [`21-read_write_lock.java`](esempi/21-read_write_lock.java): con 8 lettori lenti il `ReadWriteLock` è molte volte più veloce di un lock esclusivo.

Attenzione:

- conviene solo se le letture sono **molte più** delle scritture e **non brevissime**; altrimenti il costo maggiore del lock annulla il vantaggio;
- **non** si può passare dal lock di lettura a quello di scrittura (*upgrade*): un thread che tiene il `readLock` e chiama `writeLock().lock()` si blocca per sempre, perché aspetta che tutti i lettori, lui compreso, abbiano finito. Si deve rilasciare il lock di lettura e poi prendere quello di scrittura, ricontrollando la condizione;
- il contrario (*downgrade*: prendere il `readLock` mentre si tiene il `writeLock`, poi rilasciare il `writeLock`) è permesso.

## 3.8 `StampedLock` e la lettura ottimistica

`StampedLock` (Java 8) aggiunge una terza modalità: la **lettura ottimistica**, che non prende alcun lock.

```java
long stamp = sl.tryOptimisticRead();     // 1) un "timbro", nessun lock
double cx = x, cy = y;                   // 2) copia locale dei campi
if (!sl.validate(stamp)) {               // 3) qualcuno ha scritto nel frattempo?
    stamp = sl.readLock();               // 4) sì: rileggi con un vero lock di lettura
    try { cx = x; cy = y; }
    finally { sl.unlockRead(stamp); }
}
return Math.sqrt(cx * cx + cy * cy);     // usa SOLO le copie locali
```

Quando le scritture sono rare quasi tutte le letture riescono senza lock, quindi senza alcuna contesa tra lettori. In cambio `StampedLock` **non è rientrante**, non ha `Condition` e il codice è più delicato: si devono usare solo le copie locali, e solo dopo `validate`.

> 💻 **Esempio 22** – [`22-stamped_lock.java`](esempi/22-stamped_lock.java): tre milioni di letture, quasi tutte ottimistiche.

## 3.9 Le variabili atomiche

Il package `java.util.concurrent.atomic` offre variabili su cui le operazioni di lettura-modifica-scrittura sono **atomiche senza lock**. Sono anche `volatile`: ogni modifica è subito visibile.

| Classe | Uso tipico |
| --- | --- |
| `AtomicInteger`, `AtomicLong` | Contatori, generatori di identificativi, massimi e minimi |
| `AtomicBoolean` | Flag da cambiare una sola volta (“il primo che arriva inizializza”) |
| `AtomicReference<V>` | Sostituire atomicamente un riferimento a un oggetto immutabile |
| `AtomicIntegerArray`, `AtomicLongArray` | Array con celle atomiche |
| `LongAdder`, `LongAccumulator` | Contatori e statistiche molto aggiornati da molti thread |

Metodi principali di `AtomicInteger`:

| Metodo | Effetto |
| --- | --- |
| `get()`, `set(v)` | Lettura e scrittura (volatile) |
| `incrementAndGet()`, `decrementAndGet()` | `++x`, `--x` atomici |
| `getAndIncrement()`, `getAndAdd(d)` | `x++`, restituisce il valore **precedente** |
| `addAndGet(d)` | `x += d`, restituisce il valore **nuovo** |
| `compareAndSet(atteso, nuovo)` | Se il valore è `atteso` lo sostituisce con `nuovo` e restituisce `true`; altrimenti non fa nulla e restituisce `false` |
| `updateAndGet(f)`, `accumulateAndGet(x, f)` | Applica una funzione in modo atomico (con un ciclo CAS interno) |

```java
AtomicInteger massimo = new AtomicInteger(Integer.MIN_VALUE);
massimo.accumulateAndGet(misura, Math::max);         // aggiorna il massimo senza lock

AtomicBoolean avviato = new AtomicBoolean(false);
if (avviato.compareAndSet(false, true)) {            // vero per UN solo thread
    inizializza();
}
```

> 💻 **Esempio 23** – [`23-variabili_atomiche.java`](esempi/23-variabili_atomiche.java)

**Attenzione alle operazioni composte su più variabili atomiche.** Ogni singola operazione è atomica, ma due operazioni in sequenza no:

```java
if (contatore.get() < MAX) contatore.incrementAndGet();      // SBAGLIATO: controlla-poi-agisci
contatore.getAndUpdate(x -> x < MAX ? x + 1 : x);            // GIUSTO: un'unica operazione atomica
```

Allo stesso modo, due `AtomicInteger` che devono cambiare **insieme** (minimo e massimo, somma e conteggio) non diventano coerenti per magia: servono un lock oppure un unico `AtomicReference` a un oggetto immutabile che li contiene entrambi.

## 3.10 Compare-And-Swap e algoritmi lock-free

Le classi atomiche si basano su un’istruzione del processore, **Compare-And-Swap** (CAS, detta anche *compare-and-exchange*): “se la variabile vale ancora A, scrivi B; altrimenti non fare nulla e dimmi che non ci sei riuscito”. Il processore la esegue in modo atomico.

Con CAS si costruisce qualsiasi aggiornamento con un **ciclo di tentativi**:

```java
long vecchio, nuovo;
do {
    vecchio = valore.get();                 // 1) leggi
    nuovo = calcola(vecchio);               // 2) calcola il nuovo valore
} while (!valore.compareAndSet(vecchio, nuovo));   // 3) scrivi solo se nessuno ha cambiato il valore
```

Se un altro thread ha modificato la variabile tra 1) e 3), il CAS fallisce e si riprova con il valore aggiornato.

| | Lock (pessimistico) | CAS (ottimistico) |
| --- | --- | --- |
| Idea | “Qualcuno potrebbe disturbarmi: blocco tutti” | “Probabilmente nessuno mi disturba: provo, e se sbaglio riprovo” |
| Un thread lento o sospeso | Blocca tutti quelli che aspettano il lock | Non blocca nessuno |
| Deadlock | Possibile | Impossibile |
| Con molta contesa | Thread in attesa (senza consumare CPU) | Molti tentativi ripetuti (consumano CPU) |
| Adatto a | Operazioni su più dati, sezioni critiche lunghe | Aggiornamenti di **una** variabile, calcoli brevi |

Gli algoritmi costruiti solo con CAS si chiamano **lock-free**: garantiscono che, a ogni istante, almeno un thread faccia progressi. Esempi: lo stack di Treiber (un `AtomicReference` alla cima della pila) e le code di `java.util.concurrent` (modulo 11).

> 💻 **Esempio 24** – [`24-cas_a_mano.java`](esempi/24-cas_a_mano.java): un ciclo CAS scritto a mano, con il conteggio dei tentativi falliti.

**Il problema ABA.** Il CAS controlla solo che il valore sia **uguale**, non che **nessuno l’abbia toccato**. Se un thread legge A, un altro cambia A in B e poi di nuovo in A, il CAS del primo riesce comunque. Per i numeri di solito non importa; per le strutture collegate (stack, liste) può corrompere i dati. `AtomicStampedReference` risolve associando al riferimento un numero di versione.

## 3.11 `LongAdder`: contatori molto contesi

Quando molti thread incrementano lo stesso `AtomicLong`, i CAS falliscono spesso e la linea di cache rimbalza tra i core (vedi il false sharing, capitolo 1). `LongAdder` distribuisce il conteggio su **più celle**: ogni thread aggiorna di solito una cella diversa, e la lettura (`sum()`) somma tutte le celle.

- `increment()` e `add(x)` sono molto veloci anche con molti thread;
- `sum()` è più lenta e **non** è un’istantanea atomica se intanto altri thread incrementano.

È ideale per statistiche e contatori di eventi, letti di rado. Non va bene quando serve il valore esatto a ogni operazione, per esempio un generatore di identificativi.

> 💻 **Esempio 25** – [`25-confronto_contatori.java`](esempi/25-confronto_contatori.java): `synchronized`, `ReentrantLock`, `AtomicLong` e `LongAdder` con 1, 2 e 4 thread.

## 3.12 Quale strumento scegliere?

| Esigenza | Strumento consigliato |
| --- | --- |
| Proteggere una sezione critica, caso generale | `synchronized` (semplice, rilascio automatico) |
| Serve un timeout, l’interruzione dell’attesa o l’equità | `ReentrantLock` |
| Più condizioni di attesa sullo stesso stato | `ReentrantLock` + più `Condition` |
| Dati letti molto spesso e scritti di rado | `ReentrantReadWriteLock`; `StampedLock` se le letture sono brevissime e le prestazioni critiche |
| Un contatore, un identificativo, un massimo | `AtomicInteger` / `AtomicLong` |
| Contatore di statistiche aggiornato da moltissimi thread | `LongAdder` |
| Un flag da cambiare una sola volta | `AtomicBoolean.compareAndSet` |
| Uno stato composto che cambia di rado | Oggetto immutabile in un `volatile` o in un `AtomicReference` |
| Code, mappe e sincronizzatori pronti | `java.util.concurrent` (modulo 11) |

La regola generale: usa lo strumento **più semplice** che risolve il problema. `synchronized` e le classi di `java.util.concurrent` coprono la maggior parte dei casi. Gli strumenti di questo capitolo servono quando c’è un motivo preciso.

---

## Best practice

- Con un lock esplicito usa **sempre** lo schema `lock()` prima del `try`, `unlock()` nel `finally`.
- Con `tryLock` controlla il valore restituito e chiama `unlock()` **solo** se il lock è stato ottenuto.
- Dopo un `tryLock` fallito riprova con un’attesa **casuale**.
- Con le `Condition` usa `await()` in un `while`, come con `wait()`.
- Non tentare l’*upgrade* da lock di lettura a lock di scrittura.
- Usa le variabili atomiche per **una** variabile alla volta; per invarianti su più variabili usa un lock o un oggetto immutabile in un `AtomicReference`.
- Misura prima di ottimizzare: i vantaggi di `ReadWriteLock`, `StampedLock` e `LongAdder` dipendono dal carico reale.

## Errori frequenti

- Dimenticare `unlock()` o chiamarlo fuori dal `finally`.
- Chiamare `lock()` dentro il `try`: se fallisce, il `finally` esegue `unlock()` su un lock non posseduto.
- Chiamare `unlock()` dopo un `tryLock()` che ha restituito `false`.
- Usare `condizione.await()` con `if` invece di `while`, oppure chiamarlo senza tenere il lock.
- Usare un lock come monitor sbagliato: `synchronized (lock)` su un oggetto `ReentrantLock` **non** acquisisce il `ReentrantLock`.
- Fare `if (x.get() == 0) x.set(1)` con una variabile atomica invece di `x.compareAndSet(0, 1)`.
- Usare `LongAdder.sum()` come se fosse un valore esatto e atomico mentre altri thread incrementano.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 12 | [Il parcheggio con pazienza](esercizi/01-base.md#esercizio-12--il-parcheggio-con-pazienza) | ★ base |
| 13 | [Trova l’errore: lock e variabili atomiche](esercizi/02-intermedio.md#esercizio-13--trova-lerrore-lock-e-variabili-atomiche) | ★★ intermedio |
| 14 | [Una cache con `ReadWriteLock`](esercizi/02-intermedio.md#esercizio-14--una-cache-con-readwritelock) | ★★ intermedio |
| 15 | [Generatore di identificativi e statistiche](esercizi/02-intermedio.md#esercizio-15--generatore-di-identificativi-e-statistiche) | ★★ intermedio |
| 16 | [Trasferimenti con `tryLock`](esercizi/03-avanzato.md#esercizio-16--trasferimenti-con-trylock) | ★★★ avanzato |
| 17 | [Uno stack lock-free](esercizi/03-avanzato.md#esercizio-17--uno-stack-lock-free) | ★★★ avanzato |

---

## Domande di verifica

1. Indica tre limiti di `synchronized` che `ReentrantLock` supera.
2. Perché `unlock()` va nel `finally` e `lock()` fuori dal `try`?
3. Come aiuta `tryLock(tempo)` a evitare il deadlock? Perché dopo un fallimento conviene un’attesa casuale?
4. Che differenza c’è tra un lock equo e uno non equo? Quale è il predefinito e perché?
5. Quale vantaggio danno più `Condition` sullo stesso lock rispetto a `wait()`/`notifyAll()`?
6. Quando conviene un `ReentrantReadWriteLock`? Che cosa succede se un thread che tiene il lock di lettura chiede quello di scrittura?
7. Che cos’è il Compare-And-Swap? Descrivi il ciclo di tentativi.
8. Perché `if (c.get() < MAX) c.incrementAndGet();` è sbagliato anche se `c` è un `AtomicInteger`?

<details>
<summary>Risposte</summary>

1. L’attesa del lock senza timeout, l’attesa non interrompibile, la mancanza di equità, una sola coda di attesa per oggetto, l’esclusione reciproca dei lettori, l’obbligo di prendere e rilasciare il lock nello stesso blocco (bastano tre).
2. `unlock()` nel `finally` garantisce il rilascio anche se la sezione critica lancia un’eccezione; altrimenti il lock resterebbe preso per sempre. `lock()` fuori dal `try` evita che, se l’acquisizione fallisce, il `finally` chiami `unlock()` su un lock non posseduto.
3. Se il secondo lock non arriva entro il tempo, il thread rilascia il primo: si rompono le condizioni di possesso e attesa e di nessuna prelazione, e il ciclo di attese non può durare. L’attesa casuale evita che i thread riprovino tutti insieme e si scontrino all’infinito (livelock).
4. Il lock equo assegna il lock al thread che aspetta da più tempo; quello non equo permette a chi arriva di scavalcare la coda. Il predefinito è non equo, perché è più veloce (meno cambi di contesto).
5. Ogni condizione ha la propria coda: si sveglia solo chi aspetta la condizione diventata vera, e si può usare `signal()` invece di `signalAll()` in modo sicuro.
6. Quando le letture sono molto più frequenti delle scritture e non brevissime. L’*upgrade* non è permesso: il thread si blocca per sempre, perché lo scrittore deve aspettare che tutti i lettori, lui compreso, abbiano finito.
7. È un’istruzione atomica del processore che scrive un nuovo valore solo se la variabile contiene ancora il valore atteso. Il ciclo: leggi il valore, calcola il nuovo, prova il CAS; se fallisce perché un altro thread ha cambiato il valore, ricomincia.
8. Perché è un controlla-poi-agisci composto da due operazioni atomiche separate: tra `get()` e `incrementAndGet()` altri thread possono incrementare, e il contatore può superare `MAX`. Serve un’unica operazione atomica, come `getAndUpdate(x -> x < MAX ? x + 1 : x)`.

</details>

---

## Conclusione del modulo

Ora conosci le garanzie del Java Memory Model, i problemi di vitalità e gli strumenti di sincronizzazione di basso livello di Java. Prima di proseguire prova il [progetto di fine modulo](esercizi/03-avanzato.md#progetto-di-fine-modulo-il-magazzino-automatizzato).

Nel [modulo 11](../C.04-java_util_concurrent/README.md) vedremo la libreria `java.util.concurrent`. Thread pool, collezioni concorrenti e sincronizzatori sono costruiti proprio con questi strumenti, e permettono di scrivere programmi concorrenti senza gestire lock e thread a mano.

---

[← I problemi classici della concorrenza](02-problemi_classici.md) · [Indice](README.md) · [Modulo 11 →](../C.04-java_util_concurrent/README.md)
