# Capitolo 2 – Creare e gestire i thread

> [← Dai processi ai thread](01-dai_processi_ai_thread.md) · [Indice](README.md) · [Modulo 9 – Comunicazione e sincronizzazione di base →](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md)

## Obiettivi

- Creare thread estendendo `Thread`, implementando `Runnable` e con le lambda.
- Spiegare la differenza tra `start()` e `run()`.
- Attendere la fine di un thread con `join()` e raccoglierne i risultati.
- Sospendere un thread con `sleep()` e fermarlo in modo pulito con `interrupt()`.
- Descrivere gli stati di un thread e le transizioni tra di essi.
- Usare nomi, priorità, thread daemon, gestori di eccezioni e virtual thread.

---

## 2.1 Primo modo: estendere `Thread`

Si crea una sottoclasse di `java.lang.Thread` e si ridefinisce il metodo `run()`, che contiene il codice da eseguire nel nuovo thread.

```java
class ContaFinoA extends Thread {
    private final int fino;

    ContaFinoA(String nome, int fino) {
        super(nome);                         // nome del thread
        this.fino = fino;
    }

    @Override
    public void run() {                      // il "main" del nuovo thread
        for (int i = 1; i <= fino; i++) {
            System.out.println(getName() + " conta " + i);
        }
    }
}

// nel main:
ContaFinoA a = new ContaFinoA("A", 5);
ContaFinoA b = new ContaFinoA("B", 5);
a.start();                                   // avvia il thread A
b.start();                                   // avvia il thread B
```

Dopo `start()` ci sono **tre** thread che avanzano insieme: `main`, `A` e `B`. L’ordine delle righe stampate cambia da un’esecuzione all’altra: lo decide lo scheduler.

> 💻 **Esempio 04** – [`04-estendere_thread.java`](esempi/04-estendere_thread.java)

## 2.2 Secondo modo: implementare `Runnable`

`Runnable` è un’interfaccia con un solo metodo, `void run()`. Rappresenta il **compito** da svolgere, separato dal **thread** che lo esegue:

```java
class Stampatore implements Runnable {
    private final String messaggio;
    Stampatore(String messaggio) { this.messaggio = messaggio; }

    @Override
    public void run() {
        System.out.println(messaggio + " [" + Thread.currentThread().getName() + "]");
    }
}

Thread t = new Thread(new Stampatore("ciao"), "t1");   // compito + nome del thread
t.start();
```

Dentro un `Runnable` non si può chiamare `getName()` direttamente: per sapere quale thread sta eseguendo si usa `Thread.currentThread()`.

È il modo **consigliato**:

- la classe resta libera di estendere un’altra classe (Java non ha l’ereditarietà multipla);
- lo stesso compito può essere eseguito da più thread, oppure passato a un *thread pool* ([modulo 11](../C.04-java_util_concurrent/README.md)) senza modifiche;
- separa *che cosa* fare da *come* eseguirlo.

## 2.3 Terzo modo: lambda e method reference

`Runnable` è un’interfaccia funzionale, quindi si può scrivere con una **lambda**. È la forma più usata per compiti brevi:

```java
Thread t = new Thread(() -> {
    for (int i = 0; i < 3; i++) {
        System.out.println("giro " + i);
    }
}, "lavoratore");
t.start();

Thread s = new Thread(MiaClasse::saluta);    // method reference a un metodo statico void saluta()
s.start();
```

Una lambda può usare le variabili locali del metodo che la contiene solo se sono **effettivamente final** (mai riassegnate). Per passare l’indice di un ciclo si copia in una variabile final:

```java
for (int i = 0; i < 3; i++) {
    final int id = i;                        // copia final per la lambda
    new Thread(() -> System.out.println("sono il thread " + id)).start();
}
```

> 💻 **Esempio 05** – [`05-implementare_runnable.java`](esempi/05-implementare_runnable.java): classe `Runnable`, lambda, method reference e lo stesso `Runnable` eseguito da due thread.

| Modo | Quando usarlo |
| --- | --- |
| `extends Thread` | Esempi semplici; quando il thread ha uno stato proprio da esporre (es. un risultato) |
| `implements Runnable` | Compiti riutilizzabili, classi che estendono già altro, codice da passare a un pool |
| Lambda | Compiti brevi definiti sul posto |

## 2.4 `start()` non è `run()`

`run()` è un metodo come gli altri: se lo chiami direttamente viene eseguito **nel thread corrente**, in sequenza, e nessun nuovo thread viene creato. Solo `start()` chiede alla JVM di creare un nuovo thread, che poi eseguirà `run()`.

```java
Thread t = new Thread(lavoro);
t.run();      // SBAGLIATO: esegue lavoro nel main, nessuna concorrenza
t.start();    // GIUSTO: nuovo thread
```

Inoltre un thread si può avviare **una sola volta**: un secondo `start()` lancia `IllegalThreadStateException`. Per ripetere un lavoro si crea un nuovo `Thread`.

> 💻 **Esempio 06** – [`06-start_vs_run.java`](esempi/06-start_vs_run.java): con `run()` due lavori da 500 ms durano 1 s ed eseguono nel thread `main`; con `start()` durano 0,5 s.

## 2.5 Aspettare un thread: `join()`

`t.join()` sospende il thread che la chiama finché `t` non è terminato. Si usa quando il `main` (o un altro thread) ha bisogno dei risultati prodotti da `t`.

```java
long[] parziali = new long[NT];              // una cella per thread
for (int k = 0; k < NT; k++) {
    final int id = k, da = k * fetta, a = da + fetta;
    lavoratori[k] = new Thread(() -> {
        long somma = 0;
        for (int i = da; i < a; i++) somma += dati[i];
        parziali[id] = somma;                // ognuno scrive nella SUA cella
    });
    lavoratori[k].start();
}
for (Thread t : lavoratori) t.join();        // aspetta tutti
long totale = 0;
for (long p : parziali) totale += p;         // ora i parziali sono pronti
```

`join()` garantisce anche che tutto ciò che il thread ha scritto in memoria sia **visibile** a chi ha atteso: dopo `join()` il `main` può leggere i parziali senza altre precauzioni.

Varianti:

- `join(millisecondi)`: aspetta al massimo il tempo indicato; poi si controlla con `isAlive()` se il thread è terminato;
- `isAlive()`: `true` se il thread è stato avviato e non è ancora terminato.

> 💻 **Esempio 07** – [`07-join.java`](esempi/07-join.java): somma parallela di 50 milioni di numeri con 4 thread e uso di `join(200)`.

**Passare dati e raccogliere risultati.** Un thread non ha parametri né valore di ritorno (`run()` è `void`). Le tecniche più semplici:

- **in ingresso**: parametri del costruttore (`Runnable` o sottoclasse di `Thread`) oppure variabili final catturate dalla lambda;
- **in uscita**: un campo del thread o una cella di un array, letti **dopo** `join()`.

Nel [modulo 11](../C.04-java_util_concurrent/README.md) vedremo `Callable` e `Future`, pensati proprio per restituire un risultato.

## 2.6 Dormire: `Thread.sleep()`

`Thread.sleep(ms)` sospende il thread **corrente** per almeno il tempo indicato, senza consumare CPU. È un metodo statico: `t.sleep(1000)` addormenta comunque chi lo chiama, non `t`.

`sleep()` può lanciare `InterruptedException`, un’eccezione controllata: va catturata oppure dichiarata con `throws`.

## 2.7 Fermare un thread: `interrupt()`

Java **non** offre un modo sicuro per fermare un thread con la forza: `stop()` è deprecato perché interrompe il thread in un punto qualsiasi, magari a metà dell’aggiornamento di un oggetto. Si usa invece un meccanismo **cooperativo**:

1. chi vuole fermare il thread chiama `t.interrupt()`, che imposta un **flag di interruzione**;
2. il thread controlla il flag con `Thread.currentThread().isInterrupted()` e, quando lo trova attivo, termina in modo ordinato;
3. se il thread sta dormendo o aspettando (`sleep`, `wait`, `join`) viene svegliato subito con una `InterruptedException`.

```java
Thread lavoratore = new Thread(() -> {
    try {
        while (!Thread.currentThread().isInterrupted()) {
            lavora();
            Thread.sleep(100);
        }
    } catch (InterruptedException e) {
        Thread.currentThread().interrupt();  // ripristina il flag (l'eccezione lo azzera)
    }
    pulisci();                               // chiusura ordinata: file, connessioni...
});
lavoratore.start();
// ...
lavoratore.interrupt();                      // "per favore, fermati"
lavoratore.join();
```

**Mai ignorare `InterruptedException`** con un `catch` vuoto: il thread perderebbe la richiesta di fermarsi. Le scelte corrette sono terminare, rilanciare l’eccezione oppure ripristinare il flag con `interrupt()`.

> 💻 **Esempio 08** – [`08-sleep_e_interrupt.java`](esempi/08-sleep_e_interrupt.java): un thread che dorme, uno che calcola e uno che alterna lavoro e pause, tutti fermati con `interrupt()`.

## 2.8 Gli stati di un thread

`t.getState()` restituisce uno dei valori di `Thread.State`:

```
            start()
   NEW ───────────────> RUNNABLE <─────────────────────────────┐
                          │  │  │                               │
     synchronized occupato│  │  │ sleep(ms), wait(ms), join(ms) │ tempo scaduto,
                          ▼  │  ▼                               │ notify, interrupt
                    BLOCKED  │  TIMED_WAITING ──────────────────┤
                          │  │                                  │
          lock acquisito  │  │ wait(), join()                   │
                          └──┼──> WAITING ──────────────────────┘
                             │
                  fine di run()
                             ▼
                        TERMINATED
```

| Stato | Significato |
| --- | --- |
| `NEW` | Creato ma non ancora avviato con `start()` |
| `RUNNABLE` | In esecuzione **oppure** pronto e in attesa della CPU (Java non distingue i due casi) |
| `BLOCKED` | In attesa di entrare in un blocco `synchronized` occupato da un altro thread (modulo 9) |
| `WAITING` | In attesa senza limite di tempo: `wait()`, `join()` |
| `TIMED_WAITING` | In attesa con limite di tempo: `sleep(ms)`, `wait(ms)`, `join(ms)` |
| `TERMINATED` | `run()` è finito, normalmente o per un’eccezione |

Confrontali con gli stati dei processi del [modulo 2](../B.01-dal_programma_al_processo/05-ciclo_di_vita_e_stati_dei_processi.md) e dei task di FreeRTOS del [modulo 1](../A.01-introduzione_alla_programmazione_concorrente/07-rtos-freertos.md): *Ready/Running* corrispondono a `RUNNABLE`, *Blocked* ai tre stati di attesa.

> 💻 **Esempio 09** – [`09-stati_del_thread.java`](esempi/09-stati_del_thread.java): porta un thread in tutti e sei gli stati e li stampa.

## 2.9 Nomi e priorità

- **Nome**: `new Thread(compito, "nome")`, `setName()`, `getName()`. Il nome compare nei messaggi di errore e negli strumenti di diagnosi: scegline sempre uno significativo.
- **Priorità**: un intero da `Thread.MIN_PRIORITY` (1) a `Thread.MAX_PRIORITY` (10), predefinito `NORM_PRIORITY` (5). È solo un **suggerimento** per lo scheduler del sistema operativo: su Linux, di norma, non ha effetto. Un programma la cui correttezza dipende dalle priorità è un programma sbagliato.

> 💻 **Esempio 11** – [`11-nomi_e_priorita.java`](esempi/11-nomi_e_priorita.java): thread con priorità massima e minima in competizione per la CPU. Sulla maggior parte dei sistemi le differenze sono minime.

## 2.10 Thread daemon

La JVM termina quando sono terminati tutti i thread **non daemon**. Un thread **daemon** è un thread di servizio (monitoraggio, salvataggio automatico, pulizia) che non tiene in vita il programma: quando l’ultimo thread normale finisce, i daemon vengono chiusi bruscamente.

```java
Thread autosave = new Thread(this::salvaPeriodicamente);
autosave.setDaemon(true);                    // PRIMA di start()
autosave.start();
```

Poiché un daemon può essere fermato a metà di un’operazione, non va usato per lavori che devono completarsi (per esempio la scrittura di un file).

> 💻 **Esempio 10** – [`10-thread_daemon.java`](esempi/10-thread_daemon.java)

## 2.11 Eccezioni nei thread

Un’eccezione non catturata in `run()` termina **solo quel thread**: stampa lo stack trace e il resto del programma continua, senza che il `main` se ne accorga. Per non perdere gli errori:

- cattura le eccezioni dentro `run()` e salva l’errore in un campo da controllare dopo `join()`;
- oppure registra un gestore con `setUncaughtExceptionHandler((thread, eccezione) -> ...)`.

> 💻 **Esempio 13** – [`13-eccezioni_nei_thread.java`](esempi/13-eccezioni_nei_thread.java)

## 2.12 I virtual thread (Java 21)

I thread visti finora sono **platform thread**: ognuno corrisponde a un thread del sistema operativo, con uno stack riservato e un costo di creazione non trascurabile. Se ne possono avere migliaia, non milioni.

Da Java 21 esistono anche i **virtual thread**, gestiti dalla JVM: molti virtual thread vengono eseguiti a turno su pochi thread del sistema operativo. Quando un virtual thread si blocca (`sleep`, attesa di rete o di disco), la JVM lo “parcheggia” e usa il thread del SO per un altro.

```java
Thread v = Thread.ofVirtual().start(() -> System.out.println("ciao"));
Thread p = Thread.ofPlatform().name("classico").start(compito);
Thread.startVirtualThread(compito);          // forma breve
```

| | Platform thread | Virtual thread |
| --- | --- | --- |
| Gestito da | Sistema operativo | JVM |
| Costo di creazione e memoria | Alti | Molto bassi |
| Quanti | Migliaia | Milioni |
| Ideale per | Calcolo intensivo | Compiti che aspettano molto (rete, disco) |

Le regole di sincronizzazione del [modulo 9](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md) valgono identiche per entrambi.

> 💻 **Esempio 12** – [`12-virtual_thread.java`](esempi/12-virtual_thread.java): 2.000 platform thread e 100.000 virtual thread che dormono un secondo.

## 2.13 Riepilogo dell’API di `Thread`

| Metodo | Effetto |
| --- | --- |
| `start()` | Avvia il thread (una sola volta) |
| `run()` | Codice del thread; non chiamarlo direttamente |
| `join()`, `join(ms)` | Attende la fine del thread |
| `Thread.sleep(ms)` | Sospende il thread corrente |
| `interrupt()` | Chiede al thread di fermarsi |
| `isInterrupted()` | Legge il flag di interruzione |
| `isAlive()` | Il thread è avviato e non terminato? |
| `getState()` | Stato corrente (`Thread.State`) |
| `Thread.currentThread()` | Il thread che sta eseguendo |
| `setName()`, `getName()` | Nome |
| `setPriority()`, `getPriority()` | Priorità (solo un suggerimento) |
| `setDaemon(true)` | Thread di servizio (prima di `start()`) |
| `setUncaughtExceptionHandler()` | Gestore delle eccezioni non catturate |
| `Thread.ofVirtual()`, `Thread.ofPlatform()` | Costruttori di virtual e platform thread (Java 21) |

Metodi da **non** usare: `stop()`, `suspend()`, `resume()` (deprecati perché lasciano gli oggetti in stato incoerente o causano blocchi).

---

## Best practice

- Preferisci `Runnable` o le lambda all’estensione di `Thread`.
- Dai un nome a ogni thread.
- Avvia con `start()`, mai con `run()`.
- Prima di leggere i risultati di un thread, aspettalo con `join()`.
- Ferma i thread con `interrupt()` e gestisci sempre `InterruptedException`.
- Non affidarti alle priorità per ottenere un ordine di esecuzione.

## Errori frequenti

- Chiamare `run()` invece di `start()`: il programma “funziona” ma è sequenziale.
- Dimenticare `join()` e leggere un risultato non ancora calcolato.
- Chiamare `join()` subito dopo ogni `start()` dentro lo stesso ciclo: i thread vengono eseguiti uno alla volta.

  ```java
  for (Thread t : lista) { t.start(); t.join(); }   // SBAGLIATO: sequenziale
  for (Thread t : lista) t.start();                 // GIUSTO: prima avvia tutti...
  for (Thread t : lista) t.join();                  // ...poi aspetta tutti
  ```
- `catch (InterruptedException e) { }` vuoto: la richiesta di interruzione va persa.
- Pensare che `t.sleep(1000)` addormenti `t`: addormenta il thread corrente.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 07 | [Saluti](esercizi/01-base.md#esercizio-07--saluti) | ★ base |
| 08 | [Conto alla rovescia](esercizi/01-base.md#esercizio-08--conto-alla-rovescia) | ★ base |
| 09 | [Trova l’errore](esercizi/01-base.md#esercizio-09--trova-lerrore) | ★ base |
| 10 | [Corsa di thread](esercizi/02-intermedio.md#esercizio-10--corsa-di-thread) | ★★ intermedio |
| 11 | [Somma parallela e speedup](esercizi/02-intermedio.md#esercizio-11--somma-parallela-e-speedup) | ★★ intermedio |
| 12 | [Cronometro interrompibile](esercizi/02-intermedio.md#esercizio-12--cronometro-interrompibile) | ★★ intermedio |
| 13 | [Thread monitor](esercizi/02-intermedio.md#esercizio-13--thread-monitor) | ★★ intermedio |
| 14 | [Ricerca parallela con interruzione](esercizi/03-avanzato.md#esercizio-14--ricerca-parallela-con-interruzione) | ★★★ avanzato |
| 15 | [Platform e virtual thread a confronto](esercizi/03-avanzato.md#esercizio-15--platform-e-virtual-thread-a-confronto) | ★★★ avanzato |

---

## Domande di verifica

1. Quali sono i tre modi per definire il codice di un thread? Quale è preferibile e perché?
2. Che cosa succede se chiami `run()` invece di `start()`? E se chiami `start()` due volte?
3. A che cosa serve `join()`? Perché è necessario prima di leggere i risultati di un thread?
4. Perché `stop()` è deprecato? Come si ferma correttamente un thread?
5. In quale stato si trova un thread che esegue `Thread.sleep(500)`? E uno che esegue `t.join()`?
6. Che differenza c’è tra un thread daemon e uno normale?
7. Che cosa succede al programma se un thread lancia un’eccezione non catturata?
8. Quando conviene usare i virtual thread?

<details>
<summary>Risposte</summary>

1. Estendere `Thread`, implementare `Runnable`, usare una lambda (o un method reference). È preferibile `Runnable`/lambda: separa il compito dal thread, lascia libera l’ereditarietà e il compito si può passare anche a un thread pool.
2. Con `run()` il codice è eseguito nel thread corrente, senza concorrenza. Un secondo `start()` lancia `IllegalThreadStateException`.
3. `join()` sospende il chiamante fino alla fine del thread. Senza `join()` si potrebbe leggere un risultato non ancora calcolato; inoltre `join()` garantisce che le scritture del thread siano visibili a chi ha atteso.
4. `stop()` termina il thread in un punto qualsiasi, lasciando oggetti a metà aggiornamento e rilasciando i lock in stato incoerente. Si usa `interrupt()` e il thread controlla il flag o gestisce `InterruptedException`, terminando in modo ordinato.
5. `TIMED_WAITING` per `sleep(500)`; `WAITING` per `join()` senza timeout.
6. La JVM non aspetta i thread daemon: quando terminano tutti i thread non daemon, il programma finisce e i daemon vengono chiusi.
7. Termina solo il thread che ha lanciato l’eccezione; il resto del programma continua. L’errore va raccolto con un `UncaughtExceptionHandler` o gestito dentro `run()`.
8. Quando ci sono moltissimi compiti che passano gran parte del tempo ad aspettare (rete, disco), per esempio un server con migliaia di connessioni. Per il calcolo intensivo non danno vantaggi.

</details>

---

## Conclusione del modulo

Ora sai creare, avviare, attendere e interrompere i thread e osservarne gli stati. Hai visto anche che i thread condividono la memoria: nel [modulo 9](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md) impareremo a proteggere i dati condivisi con `synchronized` e a far collaborare i thread con `wait()` e `notify()`.

---

[← Dai processi ai thread](01-dai_processi_ai_thread.md) · [Indice](README.md) · [Modulo 9 – Comunicazione e sincronizzazione di base →](../C.02-comunicazione_e_sincronizzazione_base_nei_thread/README.md)
