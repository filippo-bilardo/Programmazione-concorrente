# Capitolo 1 – Il ciclo di vita di un thread

*Dalla creazione alla terminazione, un thread attraversa i sei stati di `Thread.State`. Il capitolo percorre questo ciclo di vita uno stato alla volta e mostra che i metodi per gestire un thread (`start()`, `sleep()`, `join()`, `interrupt()`) sono transizioni tra stati; chiudono il capitolo le eccezioni nei thread e i virtual thread di Java 21.*

> [← Modulo 8 – I thread in Java: le basi](../C.01-java_thread/README.md) · [Indice](README.md) · [Modulo 10 – Comunicazione e sincronizzazione di base →](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md)

## Obiettivi

- Descrivere il ciclo di vita di un thread: i sei stati di `Thread.State` e le transizioni tra di essi.
- Configurare un thread mentre è ancora nello stato `NEW`: nome, priorità, daemon, gestore delle eccezioni.
- Usare `sleep()` e `join()` e riconoscere in quale stato di attesa portano il thread.
- Riportare un thread fuori da un’attesa e fermarlo in modo pulito con `interrupt()`.
- Gestire la fine di un thread: lettura dei risultati, eccezioni non catturate, impossibilità di riavviarlo.
- Spiegare che anche i virtual thread di Java 21 seguono lo stesso ciclo di vita.

---

## Introduzione

Nel [modulo 8](../C.01-java_thread/02-creare_i_thread.md) abbiamo creato e avviato dei thread. Ma che cosa succede a un thread dopo `new` e dopo `start()`? Come un processo (lo abbiamo visto nel [modulo 2](../B.01-dal_programma_al_processo/05-ciclo_di_vita_e_stati_dei_processi.md)), anche un thread ha un **ciclo di vita**: viene creato, viene avviato, lavora, ogni tanto si ferma ad aspettare qualcosa e alla fine termina, per sempre.

Java descrive questo percorso con **sei stati**. I metodi che si usano per gestire un thread (`start()`, `sleep()`, `join()`, `interrupt()`) non sono altro che il modo di farlo passare da uno stato all’altro. Per questo partiamo dalla mappa completa del ciclo di vita e poi la percorriamo dall’inizio alla fine, uno stato alla volta.

## 1.1 Il ciclo di vita in breve

In ogni istante un thread si trova in uno dei sei stati dell’enumerazione `Thread.State`, che si legge con `t.getState()`:

![Il ciclo di vita di un thread: i sei stati di Thread.State e le transizioni tra di essi](img/ciclo_vita_thread.png)

*`park()` e `unpark()` sono metodi di basso livello della classe `LockSupport`, usati internamente dai lock e dalle code di `java.util.concurrent` ([modulo 12](../C.05-java_util_concurrent/README.md)): portano in `WAITING` e fuori come `wait()` e `notify()`. Anche `interrupt()` fa uscire un thread da `WAITING` e `TIMED_WAITING` (§ 1.7).*

<details>
<summary>Lo stesso diagramma in versione testuale</summary>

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

</details>

| Stato | Significato | Ci entra con | Ne esce con |
| --- | --- | --- | --- |
| `NEW` | Creato ma non ancora avviato | `new Thread(...)` | `start()` |
| `RUNNABLE` | In esecuzione **oppure** pronto e in attesa della CPU (Java non distingue i due casi) | `start()`; fine di un’attesa | inizio di un’attesa; fine di `run()` |
| `BLOCKED` | In attesa di entrare in un blocco `synchronized` occupato da un altro thread | tentativo di entrare in un `synchronized` occupato | il lock si libera e il thread lo ottiene |
| `WAITING` | In attesa senza limite di tempo | `join()`, `wait()` | il thread atteso termina, `notify()`, `interrupt()` |
| `TIMED_WAITING` | In attesa con un limite di tempo | `sleep(ms)`, `join(ms)`, `wait(ms)` | tempo scaduto, evento atteso, `interrupt()` |
| `TERMINATED` | `run()` è finito, normalmente o per un’eccezione | fine di `run()` | **nessuna uscita**: non si torna indietro |

Tre osservazioni guidano tutto il capitolo:

- il ciclo di vita ha un **solo ingresso** (`NEW`) e una **sola uscita** (`TERMINATED`); in mezzo il thread può passare molte volte da `RUNNABLE` a uno stato di attesa e tornare indietro;
- dagli stati di attesa si torna sempre in `RUNNABLE`, **non** direttamente in esecuzione: il thread deve aspettare che lo scheduler gli assegni di nuovo la CPU;
- un thread non decide da solo quando ripartire: lo sblocca un evento esterno (il tempo che scade, un altro thread che termina, un lock che si libera, un’interruzione).

Confronta questi stati con quelli dei processi del [modulo 2](../B.01-dal_programma_al_processo/05-ciclo_di_vita_e_stati_dei_processi.md) e dei task di FreeRTOS del [modulo A.05](../A.05-rtos/01-rtos-freertos.md): *Ready* e *Running* corrispondono a `RUNNABLE`, *Blocked* ai tre stati di attesa.

> 💻 **Esempio 03** – [`03-stati_del_thread.java`](esempi/03-stati_del_thread.java): porta un thread in tutti e sei gli stati e li stampa.

<details>
<summary>Output possibile dell’esempio 03</summary>

```
Dopo new:            NEW
Mentre calcola:      RUNNABLE
Mentre dorme:        TIMED_WAITING
Dopo la fine:        TERMINATED
Durante join():      WAITING
Davanti a synchronized: BLOCKED
```

</details>

## 1.2 `NEW`: il thread appena creato

Dopo `new Thread(...)` esiste solo un **oggetto Java**: il thread del sistema operativo non è ancora stato creato e il codice di `run()` non è partito.

```java
Thread t = new Thread(compito);
System.out.println(t.getState());            // NEW
System.out.println(t.isAlive());             // false
```

È il momento giusto per **configurare** il thread: alcune impostazioni sono possibili **solo** in questo stato.

```java
Thread autosave = new Thread(this::salvaPeriodicamente);
autosave.setName("autosave");                          // nome
autosave.setPriority(Thread.MIN_PRIORITY);             // priorità
autosave.setDaemon(true);                              // SOLO prima di start()
autosave.setUncaughtExceptionHandler((th, ex) ->       // gestore degli errori (§ 1.8)
        System.err.println(th.getName() + " è terminato: " + ex));
autosave.start();                                      // ora esce da NEW
```

**Nome.** `new Thread(compito, "nome")`, `setName()`, `getName()`. Il nome compare nei messaggi di errore e negli strumenti di diagnosi: scegline sempre uno significativo.

**Priorità.** Un intero da `Thread.MIN_PRIORITY` (1) a `Thread.MAX_PRIORITY` (10), predefinito `NORM_PRIORITY` (5). È solo un **suggerimento** per lo scheduler del sistema operativo: su Linux, di norma, non ha effetto. Un programma la cui correttezza dipende dalle priorità è un programma sbagliato.

> 💻 **Esempio 05** – [`05-nomi_e_priorita.java`](esempi/05-nomi_e_priorita.java): thread con priorità massima e minima in competizione per la CPU. Sulla maggior parte dei sistemi le differenze sono minime.

<details>
<summary>Output possibile dell’esempio 05</summary>

```
T0   priorità 10  giri 9,311,042
T1   priorità  1  giri 9,247,165
T2   priorità 10  giri 8,447,321
T3   priorità  1  giri 8,082,507
Totale priorità alta: 17,758,363   bassa: 17,329,672
La differenza (se c'è) dipende dal sistema operativo: non contarci.
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

**Daemon.** La JVM termina quando **tutti i thread non daemon** sono arrivati in `TERMINATED`. Un thread **daemon** è un thread di servizio (monitoraggio, salvataggio automatico, pulizia) che non tiene in vita il programma: quando l’ultimo thread normale termina, i daemon vengono chiusi bruscamente, in qualunque stato si trovino. Per questo un daemon non va usato per lavori che devono completarsi (per esempio la scrittura di un file). `setDaemon(true)` si può chiamare solo in `NEW`: dopo `start()` lancia `IllegalThreadStateException`.

> 💻 **Esempio 04** – [`04-thread_daemon.java`](esempi/04-thread_daemon.java)

<details>
<summary>Output possibile dell’esempio 04</summary>

```
  [autosave] salvataggio n. 1
main: scrivo il paragrafo 1
  [autosave] salvataggio n. 2
main: scrivo il paragrafo 2
  [autosave] salvataggio n. 3
main: scrivo il paragrafo 3
  [autosave] salvataggio n. 4
main: finito. La JVM termina e chiude anche il daemon.
  [autosave] salvataggio n. 5
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

## 1.3 Da `NEW` a `RUNNABLE`: `start()`

`start()` chiede alla JVM di creare il thread del sistema operativo e porta il thread in `RUNNABLE`. Da questo momento `isAlive()` restituisce `true` e resterà vero fino a `TERMINATED`.

`RUNNABLE` riunisce due situazioni che Java non distingue:

- il thread **è in esecuzione** su un core;
- il thread **è pronto** ma aspetta che lo scheduler gli assegni la CPU.

Il passaggio tra le due è deciso dallo scheduler del sistema operativo, decine o centinaia di volte al secondo, e il programma non lo vede: per questo l’ordine delle stampe di più thread cambia da un’esecuzione all’altra.

`start()` è l’**unica** transizione che esce da `NEW` e si può fare **una sola volta**: chiamarlo su un thread già avviato o terminato lancia `IllegalThreadStateException` ([modulo 8, § 2.5](../C.01-java_thread/02-creare_i_thread.md#25-start-non-è-run)).

Dentro `run()` il thread che sta eseguendo si ottiene con `Thread.currentThread()`.

## 1.4 `TIMED_WAITING`: `Thread.sleep()`

`Thread.sleep(ms)` porta il thread **corrente** in `TIMED_WAITING` per almeno il tempo indicato, senza consumare CPU. Allo scadere del tempo il thread torna in `RUNNABLE`: riprenderà a eseguire quando lo scheduler gli darà di nuovo la CPU, quindi la pausa reale può essere un po’ più lunga di quella richiesta.

```
RUNNABLE ──sleep(500)──> TIMED_WAITING ──500 ms dopo──> RUNNABLE
```

È un metodo statico: `t.sleep(1000)` addormenta comunque chi lo chiama, non `t`. Un thread può mettere in attesa **solo sé stesso**.

`sleep()` può lanciare `InterruptedException`, un’eccezione controllata: va catturata oppure dichiarata con `throws`. È il modo in cui un altro thread può svegliarlo prima del tempo (§ 1.7).

## 1.5 `WAITING`: aspettare un altro thread con `join()`

`t.join()` porta il thread che la chiama in `WAITING` finché `t` non arriva in `TERMINATED`. Si usa quando il `main` (o un altro thread) ha bisogno dei risultati prodotti da `t`.

```
main:  RUNNABLE ──t.join()──> WAITING ─────────────────> RUNNABLE
t:     RUNNABLE ─────────────────────── fine di run() ──> TERMINATED
```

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
for (Thread t : lavoratori) t.join();        // aspetta che tutti siano TERMINATED
long totale = 0;
for (long p : parziali) totale += p;         // ora i parziali sono pronti
```

`join()` garantisce anche che tutto ciò che il thread ha scritto in memoria sia **visibile** a chi ha atteso: dopo `join()` il `main` può leggere i parziali senza altre precauzioni.

Varianti:

- `join(millisecondi)`: il chiamante va in `TIMED_WAITING` e aspetta al massimo il tempo indicato; poi si controlla con `isAlive()` se il thread è davvero terminato;
- `isAlive()`: `true` se il thread è stato avviato e non è ancora in `TERMINATED`.

> 💻 **Esempio 01** – [`01-join.java`](esempi/01-join.java): somma parallela di 50 milioni di numeri con 4 thread e uso di `join(200)`.

<details>
<summary>Output possibile dell’esempio 01</summary>

```
Somma con 4 thread: 225000000 in 30.7 ms
Dopo join(200) il thread lento è ancora vivo? true
Dopo join() il thread lento è ancora vivo? false
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

**Passare dati e raccogliere risultati.** Un thread non ha parametri né valore di ritorno (`run()` è `void`). Le tecniche più semplici:

- **in ingresso**, mentre il thread è ancora in `NEW`: parametri del costruttore (`Runnable` o sottoclasse di `Thread`) oppure variabili final catturate dalla lambda;
- **in uscita**, quando il thread è in `TERMINATED`: un campo del thread o una cella di un array, letti **dopo** `join()`.

Nel [modulo 12](../C.05-java_util_concurrent/README.md) vedremo `Callable` e `Future`, pensati proprio per restituire un risultato.

## 1.6 `BLOCKED`: in attesa di un lock

Un thread va in `BLOCKED` quando prova a entrare in un blocco `synchronized` mentre un altro thread lo sta già eseguendo. Ci resta finché il lock non si libera e lui riesce a ottenerlo; allora torna in `RUNNABLE`.

```java
synchronized (lucchetto) {      // se un altro thread è già qui dentro,
    aggiorna();                 // questo thread resta BLOCKED sulla riga precedente
}
```

`synchronized` e i lock sono l’argomento del [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md): qui basta riconoscere lo stato. Una differenza importante rispetto a `WAITING` e `TIMED_WAITING`: un thread in `BLOCKED` **non** può essere svegliato con `interrupt()`, aspetta comunque il lock.

## 1.7 Uscire da un’attesa e fermarsi: `interrupt()`

Java **non** offre un modo sicuro per portare un thread in `TERMINATED` con la forza: `stop()` è deprecato perché interrompe il thread in un punto qualsiasi, magari a metà dell’aggiornamento di un oggetto. Si usa invece un meccanismo **cooperativo**: si chiede al thread di fermarsi, e il thread stesso raggiunge la fine di `run()` in modo ordinato.

`t.interrupt()` imposta il **flag di interruzione** di `t`. L’effetto dipende dallo stato in cui `t` si trova:

| Stato di `t` | Effetto di `t.interrupt()` |
| --- | --- |
| `NEW` | Nessuno: il thread non è ancora vivo |
| `RUNNABLE` | Viene solo impostato il flag; il thread lo deve controllare con `Thread.currentThread().isInterrupted()` |
| `WAITING`, `TIMED_WAITING` (`sleep`, `join`, `wait`) | Il thread torna subito in `RUNNABLE` e riceve una `InterruptedException` (il flag viene azzerato) |
| `BLOCKED` | Nessun effetto immediato: viene impostato il flag, ma il thread aspetta comunque il lock |
| `TERMINATED` | Nessuno |

Lo schema tipico di un thread che si lascia fermare:

```java
Thread lavoratore = new Thread(() -> {
    try {
        while (!Thread.currentThread().isInterrupted()) {   // RUNNABLE: controlla il flag
            lavora();
            Thread.sleep(100);                              // TIMED_WAITING: interrompibile
        }
    } catch (InterruptedException e) {
        Thread.currentThread().interrupt();  // ripristina il flag (l'eccezione lo azzera)
    }
    pulisci();                               // chiusura ordinata: file, connessioni...
});                                          // fine di run(): TERMINATED
lavoratore.start();
// ...
lavoratore.interrupt();                      // "per favore, fermati"
lavoratore.join();                           // aspetta che sia davvero TERMINATED
```

**Mai ignorare `InterruptedException`** con un `catch` vuoto: il thread perderebbe la richiesta di fermarsi. Le scelte corrette sono terminare, rilanciare l’eccezione oppure ripristinare il flag con `interrupt()`.

> 💻 **Esempio 02** – [`02-sleep_e_interrupt.java`](esempi/02-sleep_e_interrupt.java): un thread che dorme, uno che calcola e uno che alterna lavoro e pause, tutti fermati con `interrupt()`.

<details>
<summary>Output possibile dell’esempio 02</summary>

```
dormiglione: dormo 10 secondi...
main: invio interrupt() a tutti
dormiglione: svegliato da un interrupt, chiudo
calcolatore: interrotto dopo 1152178301 giri, chiudo
lavoratore: prodotti 10 pezzi, flag = true
main: tutti terminati
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

## 1.8 `TERMINATED`: la fine di `run()`

Un thread arriva in `TERMINATED` quando `run()` finisce, in uno di due modi:

- **normalmente**, con l’ultima istruzione o un `return`;
- **per un’eccezione** non catturata.

`TERMINATED` è definitivo:

- `isAlive()` restituisce `false` e chi era in `join()` si risveglia;
- il thread **non può ripartire**: un nuovo `start()` lancia `IllegalThreadStateException`. Per ripetere il lavoro si crea un nuovo `Thread` (lo stesso `Runnable` si può riusare);
- l’**oggetto** `Thread` invece esiste ancora: si possono leggere i suoi campi, per esempio i risultati.

**Eccezioni.** Un’eccezione non catturata in `run()` porta in `TERMINATED` **solo quel thread**: stampa lo stack trace e il resto del programma continua, senza che il `main` se ne accorga. Per non perdere gli errori:

- cattura le eccezioni dentro `run()` e salva l’errore in un campo da controllare dopo `join()`;
- oppure registra, mentre il thread è ancora in `NEW`, un gestore con `setUncaughtExceptionHandler((thread, eccezione) -> ...)`.

> 💻 **Esempio 07** – [`07-eccezioni_nei_thread.java`](esempi/07-eccezioni_nei_thread.java)

<details>
<summary>Output possibile dell’esempio 07</summary>

```
difettoso: divido per zero...
sano: lavoro 1
GESTORE: il thread difettoso è morto per java.lang.ArithmeticException: / by zero
sano: lavoro 2
sano: lavoro 3
main: continuo tranquillamente, lo stato di 'difettoso' è TERMINATED
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

**La fine del programma.** La JVM termina quando tutti i thread non daemon sono in `TERMINATED`, non quando finisce il `main`: se il `main` termina mentre altri thread normali lavorano ancora, il programma resta in esecuzione (§ 1.2).

## 1.9 I virtual thread (Java 21)

I thread visti finora sono **platform thread**: ognuno corrisponde a un thread del sistema operativo, con uno stack riservato e un costo di creazione non trascurabile. Se ne possono avere migliaia, non milioni.

Da Java 21 esistono anche i **virtual thread**, gestiti dalla JVM: molti virtual thread vengono eseguiti a turno su pochi thread del sistema operativo. Il loro ciclo di vita è **lo stesso**: gli stessi sei stati, le stesse transizioni, gli stessi metodi. Cambia che cosa succede dietro le quinte quando un virtual thread entra in uno stato di attesa (`sleep`, attesa di rete o di disco): la JVM lo “parcheggia” e usa il thread del sistema operativo per eseguire un altro virtual thread `RUNNABLE`.

```java
Thread v = Thread.ofVirtual().start(() -> System.out.println("ciao"));   // NEW → RUNNABLE
Thread p = Thread.ofPlatform().name("classico").start(compito);
Thread u = Thread.ofVirtual().unstarted(compito);   // resta in NEW fino a u.start()
Thread.startVirtualThread(compito);                 // forma breve
```

| | Platform thread | Virtual thread |
| --- | --- | --- |
| Gestito da | Sistema operativo | JVM |
| Costo di creazione e memoria | Alti | Molto bassi |
| Quanti | Migliaia | Milioni |
| Daemon | A scelta | Sempre daemon |
| Ideale per | Calcolo intensivo | Compiti che aspettano molto (rete, disco) |

Le regole di sincronizzazione del [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md) valgono identiche per entrambi.

> 💻 **Esempio 06** – [`06-virtual_thread.java`](esempi/06-virtual_thread.java): 2.000 platform thread e 100.000 virtual thread che dormono un secondo.

<details>
<summary>Output possibile dell’esempio 06</summary>

```
2.000 platform thread che dormono 1 s: 1268 ms
100.000 virtual thread che dormono 1 s: 1773 ms
Sono virtuale-1, virtuale? true
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

## 1.10 Riepilogo: i metodi di `Thread` e il ciclo di vita

| Metodo | Effetto | Stato |
| --- | --- | --- |
| `new Thread(...)` | Crea l’oggetto thread | → `NEW` |
| `setName()`, `setPriority()`, `setUncaughtExceptionHandler()` | Configurano il thread | di solito in `NEW` |
| `setDaemon(true)` | Thread di servizio | **solo** in `NEW` |
| `start()` | Avvia il thread (una sola volta) | `NEW` → `RUNNABLE` |
| `run()` | Codice del thread; non chiamarlo direttamente | quando finisce: → `TERMINATED` |
| `Thread.sleep(ms)` | Sospende il thread corrente | `RUNNABLE` → `TIMED_WAITING` → `RUNNABLE` |
| `join()`, `join(ms)` | Attende la fine di un altro thread | il chiamante va in `WAITING` / `TIMED_WAITING` |
| `interrupt()` | Chiede al thread di fermarsi | da un’attesa → `RUNNABLE` con `InterruptedException` |
| `isInterrupted()` | Legge il flag di interruzione | – |
| `isAlive()` | Il thread è avviato e non terminato? | `false` in `NEW` e `TERMINATED` |
| `getState()` | Stato corrente (`Thread.State`) | – |
| `Thread.currentThread()` | Il thread che sta eseguendo | – |
| `getName()`, `getPriority()`, `isDaemon()` | Leggono la configurazione | – |
| `Thread.ofVirtual()`, `Thread.ofPlatform()` | Costruttori di virtual e platform thread (Java 21) | `unstarted()` → `NEW`, `start()` → `RUNNABLE` |

Metodi da **non** usare: `stop()`, `suspend()`, `resume()` (deprecati perché forzano le transizioni dall’esterno, lasciando gli oggetti in stato incoerente o causando blocchi).

---

## Best practice

- Configura il thread (nome, daemon, gestore delle eccezioni) mentre è ancora in `NEW`, prima di `start()`.
- Dai un nome a ogni thread.
- Prima di leggere i risultati di un thread, aspettalo con `join()`.
- Ferma i thread con `interrupt()` e gestisci sempre `InterruptedException`.
- Non affidarti alle priorità per ottenere un ordine di esecuzione.

## Errori frequenti

- Dimenticare `join()` e leggere un risultato non ancora calcolato.
- Chiamare `join()` subito dopo ogni `start()` dentro lo stesso ciclo: i thread vengono eseguiti uno alla volta.

  ```java
  for (Thread t : lista) { t.start(); t.join(); }   // SBAGLIATO: sequenziale
  for (Thread t : lista) t.start();                 // GIUSTO: prima avvia tutti...
  for (Thread t : lista) t.join();                  // ...poi aspetta tutti
  ```
- `catch (InterruptedException e) { }` vuoto: la richiesta di interruzione va persa.
- Pensare che `t.sleep(1000)` addormenti `t`: addormenta il thread corrente.
- Chiamare `setDaemon(true)` dopo `start()`: lancia `IllegalThreadStateException`, perché si può fare solo in `NEW`.
- Pensare che un thread `TERMINATED` si possa riavviare con un nuovo `start()`: bisogna creare un nuovo `Thread`.

---

## Esercizi

Gli esercizi di questo modulo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 01 | [Conto alla rovescia](esercizi/01-base.md#esercizio-01--conto-alla-rovescia) | ★ base |
| 02 | [Trova l’errore](esercizi/01-base.md#esercizio-02--trova-lerrore) | ★ base |
| 03 | [Corsa di thread](esercizi/02-intermedio.md#esercizio-03--corsa-di-thread) | ★★ intermedio |
| 04 | [Somma parallela e speedup](esercizi/02-intermedio.md#esercizio-04--somma-parallela-e-speedup) | ★★ intermedio |
| 05 | [Cronometro interrompibile](esercizi/02-intermedio.md#esercizio-05--cronometro-interrompibile) | ★★ intermedio |
| 06 | [Thread monitor](esercizi/02-intermedio.md#esercizio-06--thread-monitor) | ★★ intermedio |
| 07 | [Ricerca parallela con interruzione](esercizi/03-avanzato.md#esercizio-07--ricerca-parallela-con-interruzione) | ★★★ avanzato |
| 08 | [Platform e virtual thread a confronto](esercizi/03-avanzato.md#esercizio-08--platform-e-virtual-thread-a-confronto) | ★★★ avanzato |

---

## Domande di verifica

1. Quali sono i sei stati del ciclo di vita di un thread? Da quale stato non si esce mai?
2. Che cosa si può fare su un thread in `NEW` che non si può più fare dopo `start()`?
3. In quale stato si trova un thread che esegue `Thread.sleep(500)`? E uno che esegue `t.join()`? E uno che aspetta di entrare in un blocco `synchronized` occupato?
4. Un thread è `RUNNABLE`: vuol dire che sta usando la CPU?
5. A che cosa serve `join()`? Perché è necessario prima di leggere i risultati di un thread?
6. Perché `stop()` è deprecato? Come si porta correttamente un thread in `TERMINATED`? Che effetto ha `interrupt()` su un thread in `TIMED_WAITING`?
7. Che differenza c’è tra un thread daemon e uno normale? Quando termina la JVM?
8. Che cosa succede al programma se un thread lancia un’eccezione non catturata?
9. Il ciclo di vita di un virtual thread è diverso da quello di un platform thread? Quando conviene usarli?

<details>
<summary>Risposte</summary>

1. `NEW`, `RUNNABLE`, `BLOCKED`, `WAITING`, `TIMED_WAITING`, `TERMINATED`. Da `TERMINATED` non si esce: un thread terminato non può essere riavviato.
2. Chiamare `start()` (una sola volta) e `setDaemon()`; è anche il momento giusto per impostare nome, priorità e gestore delle eccezioni, prima che il thread cominci a lavorare.
3. `TIMED_WAITING` per `sleep(500)`; `WAITING` per `join()` senza timeout; `BLOCKED` per l’attesa di un `synchronized` occupato.
4. Non necessariamente: `RUNNABLE` comprende sia il thread in esecuzione sia quello pronto che aspetta la CPU. Java non distingue i due casi: lo decide lo scheduler.
5. `join()` mette il chiamante in `WAITING` fino a quando il thread non è `TERMINATED`. Senza `join()` si potrebbe leggere un risultato non ancora calcolato; inoltre `join()` garantisce che le scritture del thread siano visibili a chi ha atteso.
6. `stop()` termina il thread in un punto qualsiasi, lasciando oggetti a metà aggiornamento e rilasciando i lock in stato incoerente. Si usa `interrupt()`: il thread controlla il flag o gestisce `InterruptedException` e arriva alla fine di `run()` in modo ordinato. Un thread in `TIMED_WAITING` torna subito in `RUNNABLE` e riceve una `InterruptedException`.
7. La JVM non aspetta i thread daemon: termina quando tutti i thread non daemon sono `TERMINATED`, e i daemon ancora attivi vengono chiusi.
8. Termina (va in `TERMINATED`) solo il thread che ha lanciato l’eccezione; il resto del programma continua. L’errore va raccolto con un `UncaughtExceptionHandler` o gestito dentro `run()`.
9. No: stati, transizioni e metodi sono gli stessi; cambia solo il costo, perché quando un virtual thread aspetta la JVM libera il thread del sistema operativo. Convengono quando ci sono moltissimi compiti che passano gran parte del tempo ad aspettare (rete, disco), per esempio un server con migliaia di connessioni. Per il calcolo intensivo non danno vantaggi.

</details>

---

## Conclusione del modulo

Ora conosci il ciclo di vita di un thread, dalla creazione in `NEW` alla fine in `TERMINATED`, e sai con quali metodi farlo passare da uno stato all’altro: avviarlo, metterlo in attesa, aspettarlo e fermarlo in modo pulito. Hai visto anche che i thread condividono la memoria: nel [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md) impareremo a proteggere i dati condivisi con `synchronized` e a far collaborare i thread con `wait()` e `notify()`.

---

[← Modulo 8 – I thread in Java: le basi](../C.01-java_thread/README.md) · [Indice](README.md) · [Modulo 10 – Comunicazione e sincronizzazione di base →](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md)
