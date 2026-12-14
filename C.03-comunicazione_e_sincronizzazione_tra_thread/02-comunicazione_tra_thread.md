# Capitolo 2 – Comunicazione tra thread: `wait()` e `notify()`

*Proteggere i dati non basta: spesso un thread deve aspettare che un altro abbia fatto qualcosa. Il capitolo mostra perché l’attesa attiva è da evitare e come far collaborare i thread con `wait()`, `notify()` e `notifyAll()`, fino a costruire un monitor e a risolvere il problema produttore-consumatore.*

> [← Race condition e `synchronized`](01-race_condition_e_synchronized.md) · [Indice](README.md)

## Obiettivi

- Capire perché l’attesa attiva spreca CPU e come evitarla.
- Usare `wait()`, `notify()` e `notifyAll()` per far attendere un thread finché una condizione diventa vera.
- Applicare le regole fondamentali: lock posseduto, condizione in un `while`, `notifyAll()` dopo ogni cambiamento.
- Progettare un **monitor**: una classe che incapsula stato, lock e condizioni di attesa.
- Risolvere il problema **produttore-consumatore** con un buffer limitato.

---

## 2.1 Il problema: aspettare una condizione

Con `synchronized` i thread non si danneggiano a vicenda, ma spesso devono anche **coordinarsi**: un thread deve aspettare che un altro abbia fatto qualcosa.

- Un consumatore deve aspettare che il buffer contenga un elemento.
- Un produttore deve aspettare che nel buffer ci sia posto.
- Un’auto deve aspettare che nel parcheggio si liberi un posto.
- I corridori devono aspettare il “via” dello starter.

`join()` non basta: permette di aspettare solo la **fine** di un thread, non una condizione qualsiasi.

## 2.2 La soluzione sbagliata: attesa attiva

L’idea più semplice è controllare la condizione in un ciclo:

```java
while (!pronto) {
    // gira a vuoto finché un altro thread non mette pronto = true
}
```

È l’**attesa attiva** (*busy waiting*): funziona, ma il thread occupa un core al 100% senza fare nulla di utile, come un cuoco che fissa la pentola aspettando che l’acqua bolla ([modulo A.01](../A.01-introduzione_alla_programmazione_concorrente/02-multitasking-vita-quotidiana.md)). Aggiungere una `sleep` nel ciclo riduce lo spreco ma introduce un ritardo e resta un **polling**. Inoltre, senza le dovute precauzioni (`volatile` o `synchronized`), il thread potrebbe non vedere mai la modifica del flag.

> 💻 **Esempio 09** – [`09-attesa_attiva.java`](esempi/09-attesa_attiva.java): in un secondo di attesa il consumatore esegue miliardi di controlli inutili.

Serve un modo per dire: *“sospendimi senza consumare CPU, e svegliami quando la condizione potrebbe essere cambiata”*. È esattamente ciò che fanno `wait()` e `notify()`.

## 2.3 `wait()`, `notify()` e `notifyAll()`

Sono metodi della classe `Object`, quindi disponibili su qualunque oggetto, e lavorano insieme al suo lock intrinseco:

| Metodo | Effetto |
| --- | --- |
| `wait()` | Rilascia il lock dell’oggetto e sospende il thread (stato `WAITING`) finché un altro thread non chiama `notify()`/`notifyAll()` sullo stesso oggetto. Al risveglio il thread **riacquisisce il lock** prima di proseguire. |
| `wait(ms)` | Come `wait()`, ma si risveglia comunque dopo il tempo indicato (`TIMED_WAITING`). |
| `notify()` | Sveglia **un** thread qualsiasi tra quelli in attesa su quell’oggetto. |
| `notifyAll()` | Sveglia **tutti** i thread in attesa su quell’oggetto. |

```
Thread A (consumatore)                        Thread B (produttore)
synchronized (buf) {                          
  while (buf.vuoto())                         
     buf.wait();  ── rilascia il lock ──┐     
                  (A dorme)             └──>  synchronized (buf) {
                                                 buf.aggiungi(x);
                  (A svegliato, ma deve   <───── buf.notifyAll();
                   riprendere il lock)        }  ── rilascia il lock
  <── riacquisisce il lock                    
  ricontrolla: non vuoto → esce dal while    
  x = buf.togli();                            
}                                             
```

È lo stesso schema dei semafori e delle notifiche tra task di FreeRTOS ([modulo A.06](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)): il task si blocca senza consumare CPU e viene risvegliato da un altro.

## 2.4 Le tre regole d’oro

**Regola 1 – Si chiamano solo possedendo il lock dell’oggetto.** `wait()`, `notify()` e `notifyAll()` vanno chiamati dentro un metodo o blocco `synchronized` sullo **stesso** oggetto; altrimenti viene lanciata `IllegalMonitorStateException`. È logico: la condizione da controllare riguarda dati condivisi, che vanno letti sotto lock.

```java
synchronized (buffer) {
    while (buffer.isEmpty()) buffer.wait();   // OK: possiedo il lock di buffer
}
buffer.notifyAll();                           // ERRORE: lock non posseduto
```

**Regola 2 – La condizione si controlla sempre in un `while`, mai in un `if`.** Quando un thread si risveglia, la condizione potrebbe **non** essere vera:

- con `notifyAll()` si svegliano più thread, ma magari solo il primo trova l’elemento: quando gli altri riprendono il lock, il buffer è di nuovo vuoto;
- un altro thread può “rubare” l’elemento tra la `notify` e il momento in cui il thread risvegliato riprende il lock;
- la JVM ammette risvegli **spuri** (*spurious wakeup*), senza alcuna notify.

Con il `while` il thread risvegliato **ricontrolla** e, se la condizione è ancora falsa, torna ad aspettare.

```java
if (coda.isEmpty()) wait();       // SBAGLIATO
while (coda.isEmpty()) wait();    // GIUSTO
```

> 💻 **Esempio 13** – [`13-if_vs_while.java`](esempi/13-if_vs_while.java): lo stesso buffer con `if` preleva centinaia di volte da una coda vuota; con `while` nessun errore.

**Regola 3 – Dopo aver cambiato lo stato, notifica; nel dubbio usa `notifyAll()`.** Ogni volta che un metodo modifica lo stato in modo che una condizione attesa possa diventare vera, chiama `notifyAll()`. `notify()` sveglia un solo thread scelto a caso: se aspettano thread con condizioni **diverse** (produttori che aspettano posto e consumatori che aspettano dati), potrebbe svegliare quello sbagliato, che si rimette ad aspettare senza svegliare nessuno, e il programma si blocca. `notify()` è sicuro solo quando tutti i thread in attesa aspettano la **stessa** condizione e ne basta uno per gestirla.

## 2.5 Il monitor: lo schema completo

Un **monitor** è una classe che incapsula:

- lo **stato** condiviso (campi `private`);
- il **lock** (il lock intrinseco dell’oggetto, usato da metodi `synchronized`);
- le **condizioni** su cui i thread aspettano (`wait()` in un `while`).

Lo schema di ogni metodo è sempre lo stesso:

```java
synchronized TipoRisultato operazione(...) throws InterruptedException {
    while (!condizioneCheMiPermetteDiProcedere) {
        wait();
    }
    // modifica lo stato
    notifyAll();          // altre condizioni potrebbero essere diventate vere
    return ...;
}
```

Primo esempio: una casella postale che contiene al massimo un messaggio.

```java
class CasellaPostale {
    private String messaggio = null;                  // null = vuota

    synchronized void deposita(String m) throws InterruptedException {
        while (messaggio != null) wait();             // piena: aspetta che si svuoti
        messaggio = m;
        notifyAll();
    }

    synchronized String ricevi() throws InterruptedException {
        while (messaggio == null) wait();             // vuota: aspetta un messaggio
        String m = messaggio;
        messaggio = null;
        notifyAll();
        return m;
    }
}
```

> 💻 **Esempio 10** – [`10-wait_notify.java`](esempi/10-wait_notify.java)

Un secondo monitor: il **parcheggio**. Le auto entrano se c’è posto, altrimenti aspettano; quando un’auto esce sveglia chi aspetta.

```java
class Parcheggio {
    private int liberi;
    Parcheggio(int posti) { liberi = posti; }

    synchronized void entra() throws InterruptedException {
        while (liberi == 0) wait();
        liberi--;
    }

    synchronized void esci() {
        liberi++;
        notifyAll();
    }
}
```

> 💻 **Esempio 14** – [`14-parcheggio.java`](esempi/14-parcheggio.java): 8 auto e 3 posti.

## 2.6 Il problema produttore-consumatore

È il problema classico della comunicazione tra thread. Uno o più **produttori** generano dati, uno o più **consumatori** li elaborano; tra di loro c’è un **buffer di capacità limitata**.

```
[Produttore 1] ─┐                         ┌─> [Consumatore 1]
                ├─> [ buffer: max N ] ────┤
[Produttore 2] ─┘                         └─> [Consumatore 2]
```

Vincoli:

- un produttore che trova il buffer **pieno** deve aspettare;
- un consumatore che trova il buffer **vuoto** deve aspettare;
- nessun elemento deve andare perso o essere consumato due volte.

Il buffer serve a **disaccoppiare** le velocità: se per un attimo i produttori sono più veloci, il buffer si riempie; se lo sono i consumatori, si svuota. La capacità limitata evita che un produttore troppo veloce esaurisca la memoria.

```java
class BufferLimitato<T> {
    private final Queue<T> coda = new ArrayDeque<>();
    private final int capacita;

    BufferLimitato(int capacita) { this.capacita = capacita; }

    synchronized void inserisci(T elemento) throws InterruptedException {
        while (coda.size() == capacita) wait();      // pieno
        coda.add(elemento);
        notifyAll();                                 // ora non è vuoto
    }

    synchronized T preleva() throws InterruptedException {
        while (coda.isEmpty()) wait();               // vuoto
        T elemento = coda.remove();
        notifyAll();                                 // ora non è pieno
        return elemento;
    }
}
```

**Come terminare i consumatori?** Un consumatore resta in un ciclo infinito su `preleva()`. Due tecniche comuni:

- **pillola avvelenata** (*poison pill*): quando i produttori hanno finito si inserisce un valore speciale, uno per consumatore; chi lo preleva termina;
- **interruzione**: si chiama `interrupt()` sui consumatori, che escono da `wait()` con `InterruptedException`.

> 💻 **Esempio 11** – [`11-produttore_consumatore.java`](esempi/11-produttore_consumatore.java): due produttori veloci, due consumatori lenti, buffer da 5 e terminazione con pillola avvelenata.

Nel [modulo 12](../C.05-java_util_concurrent/README.md) vedremo che Java offre già un buffer limitato pronto: `ArrayBlockingQueue`, con i metodi `put()` e `take()`. Scriverlo a mano serve a capire come funziona.

## 2.7 Turni e alternanza

Con una variabile di stato che indica **di chi è il turno** si può imporre un ordine preciso tra thread:

```java
class Tavolo {
    private int turno = 0;                        // 0 = ping, 1 = pong

    synchronized void gioca(String colpo, int mioTurno) throws InterruptedException {
        while (turno != mioTurno) wait();
        System.out.println(colpo);
        turno = 1 - mioTurno;                     // passa il turno
        notifyAll();
    }
}
```

> 💻 **Esempio 12** – [`12-ping_pong.java`](esempi/12-ping_pong.java): anche se `pong` parte per primo, le stampe sono sempre ping, pong, ping, pong…

## 2.8 Limiti di `wait()`/`notify()`

- Ogni oggetto ha **un solo** insieme di thread in attesa: produttori e consumatori aspettano sullo stesso oggetto e `notifyAll()` li sveglia tutti, anche quelli che non possono procedere. Le `Condition` di `ReentrantLock` ([modulo 11](../C.04-sincronizzazione_avanzata_in_java/README.md)) permettono code di attesa separate.
- Non c’è un modo semplice per attendere con un timeout e sapere se la condizione è diventata vera o se il tempo è scaduto: va gestito a mano.
- È facile sbagliare (un `if` al posto del `while`, una notify dimenticata). Nei programmi reali si preferiscono le classi di `java.util.concurrent` ([modulo 12](../C.05-java_util_concurrent/README.md)): `BlockingQueue`, `Semaphore`, `CountDownLatch`, `CyclicBarrier`, tutte costruite su questi stessi principi.

---

## Best practice

- Racchiudi ogni coordinamento in una classe **monitor** con stato privato e metodi `synchronized`: chi la usa non deve sapere nulla di lock e `wait()`.
- Chiama `wait()` sempre in un `while` che ricontrolla la condizione.
- Chiama `notifyAll()` dopo ogni modifica dello stato che può sbloccare qualcuno; usa `notify()` solo se sei certo che tutti attendono la stessa condizione.
- Non fare lavoro lento (I/O, calcoli lunghi) dentro il monitor: preleva il dato e lavoralo fuori.
- Prevedi sempre come **terminare** i thread in attesa (pillola avvelenata o `interrupt()`).

## Errori frequenti

- Chiamare `wait()`/`notify()` fuori da `synchronized`: `IllegalMonitorStateException`.
- Chiamare `wait()` su un oggetto e `notify()` su un altro: nessuno viene svegliato.
- Usare `if` invece di `while`.
- Usare `notify()` con thread che aspettano condizioni diverse: il programma si blocca.
- Chiamare `notify()` **prima** che l’altro thread si metta in attesa senza aver cambiato lo stato: la notifica va persa (`wait`/`notify` non hanno memoria; per questo l’attesa si basa sempre su una variabile di stato).
- Usare `Thread.sleep()` per “dare tempo” all’altro thread invece di sincronizzarsi davvero.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 09 | [Pronti, partenza, via!](esercizi/01-base.md#esercizio-09--pronti-partenza-via) | ★ base |
| 10 | [Ping, pong, pang](esercizi/01-base.md#esercizio-10--ping-pong-pang) | ★ base |
| 11 | [Trova l’errore: `wait` e `notify`](esercizi/02-intermedio.md#esercizio-11--trova-lerrore-wait-e-notify) | ★★ intermedio |
| 12 | [Produttore-consumatore verificato](esercizi/02-intermedio.md#esercizio-12--produttore-consumatore-verificato) | ★★ intermedio |
| 13 | [Semaforo fatto a mano](esercizi/02-intermedio.md#esercizio-13--semaforo-fatto-a-mano) | ★★ intermedio |
| 14 | [Barriera fatta a mano](esercizi/02-intermedio.md#esercizio-14--barriera-fatta-a-mano) | ★★ intermedio |
| 15 | [Pipeline a tre stadi](esercizi/03-avanzato.md#esercizio-15--pipeline-a-tre-stadi) | ★★★ avanzato |
| 16 | [Ponte a senso unico alternato](esercizi/03-avanzato.md#esercizio-16--ponte-a-senso-unico-alternato) | ★★★ avanzato |

---

## Domande di verifica

1. Perché l’attesa attiva è da evitare? Che cosa fa invece `wait()`?
2. Che cosa fa `wait()` con il lock dell’oggetto? E che cosa succede al risveglio?
3. Perché `wait()` va chiamato dentro un ciclo `while`?
4. Che differenza c’è tra `notify()` e `notifyAll()`? Quando `notify()` può bloccare il programma?
5. Che cosa succede se chiami `notify()` fuori da un blocco `synchronized`?
6. Nel produttore-consumatore, su quali condizioni aspettano i produttori e i consumatori?
7. Perché il buffer ha una capacità limitata?
8. Che cos’è una pillola avvelenata?

<details>
<summary>Risposte</summary>

1. Perché occupa la CPU senza fare lavoro utile e, senza sincronizzazione, può non vedere mai il cambiamento. `wait()` sospende il thread senza consumare CPU finché un altro thread non lo notifica.
2. Lo rilascia, così altri thread possono entrare nel monitor e cambiare lo stato. Al risveglio il thread deve riacquisire il lock prima di continuare.
3. Perché al risveglio la condizione può essere ancora falsa: un altro thread risvegliato può averla già “consumata”, la notifica può riguardare un’altra condizione, e possono esserci risvegli spuri.
4. `notify()` sveglia un solo thread qualsiasi, `notifyAll()` li sveglia tutti. `notify()` può bloccare il programma quando i thread in attesa aspettano condizioni diverse: se viene svegliato un thread che non può procedere, quello si rimette in attesa e chi poteva procedere non viene mai svegliato.
5. Viene lanciata `IllegalMonitorStateException`, perché il thread non possiede il lock dell’oggetto.
6. I produttori aspettano che il buffer non sia pieno; i consumatori che non sia vuoto.
7. Per limitare la memoria usata e rallentare i produttori quando i consumatori non riescono a tenere il passo.
8. Un valore speciale inserito nel buffer per segnalare la fine dei dati: il consumatore che lo preleva termina. Se ne inserisce uno per ogni consumatore.

</details>

---

## Conclusione del modulo

Con i moduli 8, 9 e 10 sai creare e gestire thread, proteggere i dati condivisi e far collaborare più thread. Prima di proseguire prova il [progetto di fine modulo](esercizi/03-avanzato.md#progetto-di-fine-modulo-la-pizzeria).

Nel [modulo 11](../C.04-sincronizzazione_avanzata_in_java/README.md) vedremo che cosa può ancora andare storto (visibilità della memoria, deadlock, starvation) e gli strumenti per gestirlo meglio.

---

[← Race condition e `synchronized`](01-race_condition_e_synchronized.md) · [Indice](README.md) · [Modulo 11 →](../C.04-sincronizzazione_avanzata_in_java/README.md)
