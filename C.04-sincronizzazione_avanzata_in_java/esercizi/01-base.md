# Modulo 11 – Esercizi di livello base ★

> [Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)

Esercizi per verificare di aver capito i concetti fondamentali del modulo: visibilità, `volatile`, deadlock e lock espliciti. Ognuno richiede da 20 a 45 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 01 | [Flag di arresto](#esercizio-01--flag-di-arresto) | 1 | Codice |
| 02 | [Vero o falso sul Java Memory Model](#esercizio-02--vero-o-falso-sul-java-memory-model) | 1 | Teoria |
| 06 | [Un deadlock a tre](#esercizio-06--un-deadlock-a-tre) | 2 | Codice |
| 07 | [Le condizioni di Coffman](#esercizio-07--le-condizioni-di-coffman) | 2 | Teoria |
| 12 | [Il parcheggio con pazienza](#esercizio-12--il-parcheggio-con-pazienza) | 3 | Codice |
| 18 | [Il laboratorio con `Semaphore`](#esercizio-18--il-laboratorio-con-semaphore) | 4 | Codice |

**Come consegnare**: per gli esercizi di codice un file `NN-nome_esercizio.java` che si esegue con `java NN-nome_esercizio.java` (vedi [come eseguire gli esempi](../../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi)); per quelli di teoria un breve testo con le risposte motivate.


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 01 – Flag di arresto

**Capitolo 1** · Codice · *Concetti: `volatile`, `interrupt()`, tempo di reazione*

Ci sono due modi per chiedere a un thread di fermarsi: un **flag `volatile`** controllato nel ciclo, oppure **`interrupt()`**. In questo esercizio li confronti.

1. Scrivi una classe `Lavoratore implements Runnable` con un metodo `ferma()`. Nel `run()` il lavoratore ripete, finché non gli viene chiesto di fermarsi:
   - un po’ di calcolo (per esempio somma un milione di numeri);
   - una pausa di 300 ms con `Thread.sleep(300)`.
2. Il ciclo deve terminare sia se viene chiamato `ferma()` sia se il thread viene interrotto.
3. Nel `main` avvia il lavoratore, aspetta un secondo, poi:
   - **prova A**: chiama `ferma()`;
   - **prova B** (con un nuovo lavoratore): chiama `interrupt()`.
4. Per ogni prova misura quanto tempo passa tra la richiesta e la fine del thread (`join()`).

```java
class Lavoratore implements Runnable {
    private volatile boolean attivo = true;

    void ferma() { attivo = false; }

    @Override
    public void run() {
        try {
            while (attivo && !Thread.currentThread().isInterrupted()) {
                // calcolo...
                Thread.sleep(300);
            }
        } catch (InterruptedException e) {
            // interrotto durante sleep(): esci
        }
    }
}
```

Output possibile:

```
flag volatile : fermato dopo  213 ms
interrupt()   : fermato dopo    0 ms
```

**Domande**:

1. Perché con il flag il tempo di reazione può arrivare a 300 ms, mentre con `interrupt()` è quasi zero?
2. Che cosa può succedere se togli `volatile` dal flag e il ciclo **non** contiene `sleep()`? (Rivedi l’esempio 01.)
3. In quali situazioni preferiresti il flag e in quali `interrupt()`?

---

## Esercizio 02 – Vero o falso sul Java Memory Model

**Capitolo 1** · Teoria · *Concetti: visibilità, `volatile`, happens-before, immutabilità*

Per ciascuna affermazione indica **vero** o **falso** e **motiva** la risposta in una o due righe.

1. Se un thread scrive una variabile normale, prima o poi gli altri thread vedranno sicuramente il nuovo valore.
2. Dichiarare `volatile` un contatore rende sicuro `contatore++` eseguito da più thread.
3. Tutto ciò che un thread scrive prima di rilasciare un lock è visibile a un altro thread che acquisisce **lo stesso** lock.
4. Tutto ciò che un thread scrive prima di rilasciare un lock è visibile a un altro thread che acquisisce **un altro** lock.
5. Le scritture fatte da un thread prima di terminare sono visibili al thread che ha chiamato `join()` su di esso.
6. Un oggetto con tutti i campi `final`, costruito senza far fuggire `this`, può essere letto da più thread senza sincronizzazione.
7. Se il riferimento a una `ArrayList` è `volatile`, più thread possono chiamare `add()` su di essa in sicurezza.
8. Il double-checked locking è corretto anche senza `volatile`, perché il secondo controllo avviene dentro il blocco `synchronized`.
9. Il compilatore e il processore possono cambiare l’ordine di due istruzioni che riguardano variabili diverse, se il risultato del singolo thread non cambia.
10. Il *false sharing* può produrre risultati sbagliati.

---

## Esercizio 06 – Un deadlock a tre

**Capitolo 2** · Codice · *Concetti: attesa circolare, diagnosi, ordine dei lock*

Il deadlock dell’esempio 09 coinvolge due thread. Qui ne costruisci uno con **tre** thread e tre risorse `R0`, `R1`, `R2`.

1. Il thread `T0` prende `R0` e poi `R1`; `T1` prende `R1` e poi `R2`; `T2` prende `R2` e poi `R0`. Tra le due acquisizioni inserisci una pausa di 100 ms.

   ```
   T0 ──tiene──> R0     T0 aspetta R1
   T1 ──tiene──> R1     T1 aspetta R2
   T2 ──tiene──> R2     T2 aspetta R0      → ciclo T0 → T1 → T2 → T0
   ```

2. Rendi i thread **daemon**, aspetta un secondo e usa `ThreadMXBean` per stampare chi aspetta chi:

   ```java
   ThreadMXBean mx = ManagementFactory.getThreadMXBean();
   long[] id = mx.findDeadlockedThreads();          // null se non c'è deadlock
   if (id != null) {
       for (ThreadInfo info : mx.getThreadInfo(id)) {
           System.out.println(info.getThreadName() + " aspetta un lock posseduto da "
                   + info.getLockOwnerName());
       }
   }
   ```

3. Mentre il programma è bloccato (allunga l’attesa a 30 secondi), apri un altro terminale ed esegui `jps` e `jstack <PID>`. Copia nella relazione la parte che inizia con `Found one Java-level deadlock`.
4. Correggi il programma imponendo un ordine globale: ogni thread prende **prima la risorsa con il numero minore**. Verifica che tutti e tre terminino.

Output atteso:

```
--- Prova 1
T0 aspetta un lock posseduto da T1
T1 aspetta un lock posseduto da T2
T2 aspetta un lock posseduto da T0
Deadlock: ciclo di 3 thread.
--- Prova 2
T1 ha usato R1 e R2
T0 ha usato R0 e R1
T2 ha usato R0 e R2
Nessun deadlock.
```

**Domanda**: nella versione corretta quale thread cambia l’ordine delle acquisizioni? Perché basta cambiarne uno solo?

---

## Esercizio 07 – Le condizioni di Coffman

**Capitolo 2** · Teoria · *Concetti: le quattro condizioni, prevenzione del deadlock*

**Parte 1.** Un incrocio senza semaforo, con quattro auto che arrivano contemporaneamente dalle quattro direzioni. Ognuna entra nell’incrocio e occupa il proprio quarto, ma per proseguire ha bisogno del quarto occupato dall’auto alla sua sinistra. Per ciascuna delle quattro condizioni di Coffman spiega se è vera in questa situazione e perché.

**Parte 2.** Per ciascuna tecnica indica **quale** condizione di Coffman rompe:

| # | Tecnica |
| --- | --- |
| a | Tutti i thread prendono i lock in ordine crescente di numero |
| b | Un thread chiede tutte le risorse di cui avrà bisogno in un’unica operazione, prima di iniziare |
| c | Se il secondo lock non arriva entro 50 ms, il thread rilascia il primo e riprova |
| d | Nei filosofi a cena, un cameriere fa sedere al massimo 4 filosofi su 5 |
| e | Invece di proteggere un listino con un lock, lo si rende immutabile e lo si sostituisce in blocco |
| f | Il sistema operativo può togliere una risorsa a un processo e restituirla più tardi |

**Parte 3.** Tre thread prendono i lock in questi ordini. Per ogni caso di’ se un deadlock è **possibile** e, se sì, descrivi una sequenza che lo produce.

```
Caso 1:   T1: A → B      T2: B → C      T3: A → C
Caso 2:   T1: A → B      T2: B → C      T3: C → A
Caso 3:   T1: A → B → C  T2: A → C      T3: B → C
```

<details>
<summary>Suggerimento</summary>

Disegna un grafo con un arco da X a Y ogni volta che un thread prende Y mentre tiene X. Un deadlock è possibile solo se il grafo contiene un **ciclo**.

</details>

---

## Esercizio 12 – Il parcheggio con pazienza

**Capitolo 3** · Codice · *Concetti: `ReentrantLock`, `Condition`, attesa con timeout*

Riscrivi il parcheggio del modulo 10 (esempio 14) con un `ReentrantLock` e una `Condition`, aggiungendo una novità: ogni auto ha una **pazienza** limitata. Se entro quel tempo non si libera un posto, rinuncia e se ne va.

1. Completa la classe:

   ```java
   class Parcheggio {
       private final ReentrantLock lock = new ReentrantLock();
       private final Condition postoLibero = lock.newCondition();
       private final int posti;
       private int occupati = 0;

       Parcheggio(int posti) { this.posti = posti; }

       /** Aspetta un posto al massimo pazienzaMs; restituisce false se rinuncia. */
       boolean entra(long pazienzaMs) throws InterruptedException {
           lock.lock();
           try {
               long restanti = TimeUnit.MILLISECONDS.toNanos(pazienzaMs);
               while (occupati == posti) {
                   if (restanti <= 0) return false;
                   restanti = postoLibero.awaitNanos(restanti);   // restituisce il tempo rimasto
               }
               // occupa il posto
               return true;
           } finally {
               lock.unlock();
           }
       }

       void esci() {
           // libera il posto e sveglia UN'auto in attesa
       }
   }
   ```

2. Simula un parcheggio con **3 posti** e **10 auto** che arrivano a 20–80 ms l’una dall’altra, restano parcheggiate 200–500 ms e hanno una pazienza di 300 ms.
3. Stampa quante auto hanno parcheggiato, quante hanno rinunciato e il massimo di posti occupati contemporaneamente (deve essere ≤ 3).

Output possibile:

```
AUTO-1 parcheggiata (occupati: 1)
AUTO-2 parcheggiata (occupati: 2)
AUTO-3 parcheggiata (occupati: 3)
AUTO-4 ha aspettato troppo e se ne va
...
Parcheggiate: 9, rinunce: 1, massimo occupati: 3 (≤ 3)
```

**Domande**:

1. Perché in `esci()` basta `signal()` e non serve `signalAll()`?
2. Perché si usa il valore restituito da `awaitNanos()` invece di chiamare ogni volta `await(300, MILLISECONDS)`?
3. Come faresti la stessa cosa con `synchronized` e `wait(ms)`? Che cosa diventa più scomodo?

---

## Esercizio 18 – Il laboratorio con `Semaphore`

**Capitolo 4** · Codice · *Concetti: semaforo contatore, `acquire`/`release`, `tryAcquire` con timeout*

Nel modulo 10 ([esercizio 13](../../C.03-comunicazione_e_sincronizzazione_tra_thread/esercizi/02-intermedio.md#esercizio-13--semaforo-fatto-a-mano)) hai costruito a mano un semaforo con `wait()` e `notifyAll()` per simulare un laboratorio con 3 PC e 10 studenti. Ora usa la classe pronta `java.util.concurrent.Semaphore`.

1. Simula il laboratorio con un `Semaphore` da **3 permessi** e **10 studenti** (thread): ogni studente entra, lavora per un tempo casuale tra 200 e 600 ms ed esce. Usa lo schema `acquire()` / `try` / `finally` / `release()`.
2. Tieni con un `AtomicInteger` il numero di studenti presenti e il **massimo** contemporaneo, che non deve mai superare 3.
3. Aggiungi la **pazienza**: ogni studente aspetta un PC al massimo **400 ms** con `tryAcquire(400, TimeUnit.MILLISECONDS)`; se non lo ottiene, stampa che rinuncia e termina.
4. Alla fine stampa quanti studenti hanno lavorato e quanti hanno rinunciato.

```java
static final Semaphore pc = new Semaphore(3);

static void studente(int id) throws InterruptedException {
    if (!pc.tryAcquire(400, TimeUnit.MILLISECONDS)) {
        // rinuncia
        return;
    }
    try {
        // entra, lavora, esce
    } finally {
        pc.release();
    }
}
```

Output possibile:

```
Studente 1 entra   (dentro: 1)
Studente 2 entra   (dentro: 2)
Studente 5 entra   (dentro: 3)
Studente 2 esce
Studente 3 entra   (dentro: 3)
...
Studente 9 ha aspettato troppo e rinuncia
...
Hanno lavorato: 8, hanno rinunciato: 2, massimo contemporaneo: 3 ✔
```

**Domande**:

1. Confronta il tuo codice con il semaforo fatto a mano del modulo 10: quali righe non servono più?
2. Perché `release()` va nel `finally`? Che cosa succederebbe al laboratorio se il lavoro di uno studente lanciasse un’eccezione e il `release()` fosse fuori dal `finally`?
3. Perché nel ramo della rinuncia **non** si deve chiamare `release()`?
4. Con `new Semaphore(3, true)` (semaforo equo) cambia qualcosa nell’ordine in cui gli studenti in coda entrano?

---

[Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)
