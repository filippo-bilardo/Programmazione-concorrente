# Capitolo 2 – I problemi classici della concorrenza

*Un programma concorrente può sbagliare i risultati, ma anche bloccarsi o non avanzare mai. Il capitolo analizza i problemi di vitalità (deadlock, livelock, starvation, inversione di priorità), spiega come prevenirli e diagnosticarli e li applica ai problemi classici: filosofi a cena, lettori-scrittori e barbiere addormentato.*

> [← Visibilità e Java Memory Model](01-java_memory_model.md) · [Indice](README.md) · [Lock espliciti e variabili atomiche →](03-lock_e_variabili_atomiche.md)

## Obiettivi

- Distinguere i problemi di **sicurezza** (risultati sbagliati) da quelli di **vitalità** (*liveness*: il programma non avanza).
- Riconoscere deadlock, livelock, starvation e inversione di priorità.
- Enunciare le quattro **condizioni di Coffman** e prevenire il deadlock rompendone una.
- Diagnosticare un deadlock con un *thread dump*.
- Risolvere i problemi classici: filosofi a cena, lettori-scrittori, barbiere addormentato.

---

## 2.1 Sicurezza e vitalità

Nei moduli 8 e 9 ci siamo occupati soprattutto della **sicurezza** (*safety*): “non succede mai niente di male”. Niente incrementi persi, niente biglietti venduti due volte, niente letture incoerenti. La soluzione è stata aggiungere sincronizzazione.

Ma la sincronizzazione introduce un nuovo rischio, la **vitalità** (*liveness*): “prima o poi succede qualcosa di buono”. Un thread che aspetta un lock o una condizione deve, prima o poi, poter proseguire. I problemi di vitalità sono quattro:

| Problema | Che cosa succede | Stato dei thread |
| --- | --- | --- |
| **Deadlock** | Ogni thread di un gruppo aspetta una risorsa tenuta da un altro thread del gruppo: nessuno prosegue | Bloccati (`BLOCKED`/`WAITING`) per sempre |
| **Livelock** | I thread reagiscono continuamente l’uno all’altro senza mai fare progressi | Attivi (`RUNNABLE`), ma inutili |
| **Starvation** | Un thread non ottiene mai (o quasi mai) la risorsa, perché altri la ottengono sempre prima | Gli altri avanzano, lui no |
| **Inversione di priorità** | Un thread ad alta priorità aspetta un lock tenuto da uno a bassa priorità, che a sua volta non viene eseguito | Il thread importante aspetta un tempo imprevedibile |

Gli stessi problemi si presentano nei sistemi embedded con FreeRTOS ([modulo A.07](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md)), nei database e nei sistemi operativi.

## 2.2 Il deadlock

Anna deve stampare un documento scansionato: prende la **stampante**, poi vuole lo **scanner**. Bruno deve scansionare e poi stampare: prende lo **scanner**, poi vuole la **stampante**. Se succede tutto contemporaneamente, ognuno tiene la risorsa che l’altro aspetta.

```java
// Anna                                   // Bruno
synchronized (stampante) {                synchronized (scanner) {
    synchronized (scanner) { ... }            synchronized (stampante) { ... }
}                                         }
```

```
   Anna ──possiede──> stampante
     ▲                    │
  aspetta             aspetta
     │                    ▼
 scanner <──possiede── Bruno          ← ciclo nel grafo di attesa = deadlock
```

Con `synchronized` un deadlock è **definitivo**: i thread restano `BLOCKED` per sempre, non si possono interrompere e la JVM non lo risolve da sola. Il programma non termina, oppure smette di rispondere.

> 💻 **Esempio 09** – [`09-deadlock.java`](esempi/09-deadlock.java): il deadlock si verifica a ogni esecuzione e il programma lo diagnostica da solo.

## 2.3 Le quattro condizioni di Coffman

Nel 1971 Coffman, Elphick e Shoshani hanno dimostrato che un deadlock è possibile **solo se** valgono **tutte e quattro** queste condizioni:

| # | Condizione | Significato | Come romperla |
| --- | --- | --- | --- |
| 1 | **Mutua esclusione** | La risorsa può essere usata da un solo thread alla volta | Usare risorse condivisibili (dati immutabili, lettori multipli) |
| 2 | **Possesso e attesa** (*hold and wait*) | Un thread tiene una risorsa mentre ne aspetta un’altra | Prendere tutte le risorse insieme, oppure rilasciare ciò che si ha se l’altra non è disponibile (`tryLock`, capitolo 3) |
| 3 | **Nessuna prelazione** (*no preemption*) | Una risorsa non può essere tolta a chi la possiede | Attese con timeout o interrompibili (`tryLock`, `lockInterruptibly`) |
| 4 | **Attesa circolare** | Esiste un ciclo di thread, ognuno in attesa del successivo | Imporre un **ordine globale** alle risorse |

Basta impedire **una** delle quattro condizioni per rendere il deadlock impossibile. In pratica la tecnica più usata è rompere l’attesa circolare con un ordine dei lock.

## 2.4 Prevenire il deadlock

**1. Ordine globale dei lock.** Tutti i thread prendono i lock nello stesso ordine, per esempio per numero di conto crescente. Un ciclo di attese non può formarsi, perché nessuno può aspettare un lock “più piccolo” di uno che possiede già.

```java
static void trasferisci(Conto da, Conto a, long importo) {
    Conto primo   = da.numero < a.numero ? da : a;
    Conto secondo = da.numero < a.numero ? a : da;
    synchronized (primo) {
        synchronized (secondo) {
            // sposta il denaro
        }
    }
}
```

> 💻 **Esempio 10** – [`10-ordine_dei_lock.java`](esempi/10-ordine_dei_lock.java): una banca con un lock per conto, 800.000 trasferimenti e nessun deadlock.

Se gli oggetti non hanno un identificatore naturale, si può usare `System.identityHashCode(oggetto)`, con un lock di spareggio per il raro caso di valori uguali.

**2. Un solo lock.** Se un’operazione richiede più risorse, la si protegge con un unico lock che le comprende tutte (come la banca del modulo 9). È semplice e sicuro, ma riduce il parallelismo.

**3. Tentativi con timeout.** Con `tryLock(tempo)` (capitolo 3) un thread che non ottiene il secondo lock rilascia il primo e riprova più tardi: si rompono le condizioni 2 e 3.

**4. Chiamate aperte.** Non chiamare metodi di altri oggetti (in particolare *listener* e codice sconosciuto) mentre si tiene un lock: non si sa quali lock prenderanno. Si copia ciò che serve dentro il blocco `synchronized` e si chiama il codice esterno **fuori**.

**5. Sezioni critiche brevi e annidamento minimo.** Ogni blocco `synchronized` dentro un altro è un possibile anello di un ciclo.

## 2.5 Diagnosticare un deadlock

Un programma bloccato si analizza con un **thread dump**, cioè un’istantanea di tutti i thread con il loro stato, lo stack delle chiamate e i lock posseduti e attesi.

| Strumento | Come si usa |
| --- | --- |
| `jstack <PID>` | Da terminale (il PID si trova con `jps`). Se c’è un deadlock, in fondo compare `Found one Java-level deadlock` con il ciclo |
| `Ctrl+\` (Linux/macOS) o `Ctrl+Break` (Windows) | Nel terminale in cui gira il programma: stampa il thread dump senza fermarlo |
| `jconsole`, VisualVM | Scheda *Threads* → pulsante *Detect Deadlock* |
| `ThreadMXBean.findDeadlockedThreads()` | Dal programma stesso, per un controllo automatico (esempio 09) |

Esempio di output di `jstack`:

```
Found one Java-level deadlock:
=============================
"Anna":
  waiting to lock monitor 0x00007f... (object 0x000000071..., a Deadlock$2),
  which is held by "Bruno"
"Bruno":
  waiting to lock monitor 0x00007f... (object 0x000000071..., a Deadlock$1),
  which is held by "Anna"
```

Per questo è importante **dare un nome ai thread**: un dump con `Thread-0` e `Thread-1` è molto più difficile da leggere.

## 2.6 I filosofi a cena

È il problema proposto da Dijkstra nel 1965 per illustrare il deadlock. Cinque filosofi siedono a un tavolo rotondo e alternano due attività, pensare e mangiare. Tra ogni coppia di filosofi c’è una forchetta, cinque in tutto. Per mangiare servono **due** forchette, quella a sinistra e quella a destra.

```
            F0
       P0        P1
    F4              F1
       P4        P2
         F3  P3  F2
```

Se ogni filosofo prende prima la forchetta di sinistra e poi quella di destra, e tutti prendono la sinistra nello stesso momento, ognuno aspetta la destra, che è la sinistra del vicino: **attesa circolare**.

Soluzioni:

| Soluzione | Condizione di Coffman rotta | Idea |
| --- | --- | --- |
| **Ordine delle risorse** | Attesa circolare | Ognuno prende prima la forchetta con il numero minore: l’ultimo filosofo prende prima la destra |
| **Cameriere** | Attesa circolare | Al massimo N−1 filosofi possono sedersi insieme (un [semaforo](04-semafori.md) con N−1 permessi): almeno uno trova entrambe le forchette |
| **Tutte o nessuna** | Possesso e attesa | Il filosofo prende le due forchette in un’unica operazione atomica, oppure con `tryLock` rilascia la prima se la seconda è occupata |

> 💻 **Esempio 11** – [`11-filosofi_a_cena.java`](esempi/11-filosofi_a_cena.java): la versione ingenua si blocca con 0 pasti; con l’ordine delle risorse tutti mangiano.

## 2.7 Il livelock

Due persone si incontrano in un corridoio stretto. Entrambe, gentilmente, si spostano dalla stessa parte, poi entrambe dall’altra, e così via. Nessuna è bloccata, ma nessuna passa: è un **livelock**.

Nei programmi il livelock nasce quando i thread **reagiscono** a un conflitto in modo simmetrico e simultaneo. Per esempio due thread che, non trovando libero il secondo lock, rilasciano il primo e riprovano **dopo lo stesso tempo**. La soluzione è rompere la simmetria con un’**attesa casuale** (*backoff casuale*), come fanno Ethernet e Wi-Fi dopo una collisione.

> 💻 **Esempio 12** – [`12-livelock.java`](esempi/12-livelock.java): con reazioni identiche dopo 10 tentativi sono ancora uno di fronte all’altro; con reazioni casuali passano in pochi tentativi.

## 2.8 Starvation ed equità

Un thread è in **starvation** (“muore di fame”) quando altri thread ottengono continuamente la risorsa al posto suo. Cause tipiche:

- **lock non equi**: il lock di `synchronized` non serve i thread in ordine di arrivo. Chi lo ha appena rilasciato spesso lo riprende prima che i thread in attesa si sveglino;
- **priorità**: thread ad alta priorità che non lasciano mai spazio agli altri;
- **politiche sbilanciate**: nei lettori-scrittori, un flusso continuo di lettori può impedire per sempre l’accesso agli scrittori (§ 2.10);
- **sezioni critiche lunghe** tenute da un thread che rientra subito.

> 💻 **Esempio 13** – [`13-starvation.java`](esempi/13-starvation.java): quattro thread competono per lo stesso lock; il numero di ingressi può essere molto diverso da thread a thread.

Un algoritmo è **equo** (*fair*) se ogni thread che aspetta prima o poi ottiene la risorsa. L’equità ha un costo: servire i thread in ordine richiede più cambi di contesto. Nel capitolo 3 vedremo il lock equo `new ReentrantLock(true)`.

## 2.9 L’inversione di priorità

Tre thread con priorità diverse: **Alta**, **Media**, **Bassa**.

1. Bassa prende un lock.
2. Alta si sveglia e vuole lo stesso lock: aspetta Bassa.
3. Media si sveglia, non ha bisogno del lock e, avendo priorità maggiore di Bassa, le toglie la CPU.
4. Bassa non avanza, quindi non rilascia il lock, quindi Alta aspetta… per colpa di Media, che ha priorità **minore** di Alta.

È successo davvero, nel 1997, alla sonda **Mars Pathfinder**: un task ad alta priorità restava bloccato e il sistema si riavviava continuamente. La soluzione è l’**ereditarietà della priorità** (*priority inheritance*). Mentre Bassa tiene un lock atteso da Alta, Bassa eredita temporaneamente la priorità di Alta. I mutex di FreeRTOS la applicano automaticamente ([modulo A.07](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md)).

In Java le priorità dei thread sono solo un suggerimento al sistema operativo (modulo 8), quindi il problema è meno visibile, ma il principio resta. Un thread importante non dovrebbe dipendere da un lock tenuto a lungo da un thread poco importante.

## 2.10 Lettori-scrittori

Un dato condiviso (un documento, una cache, un listino) viene **letto** molto spesso e **modificato** di rado.

- Più **lettori** possono accedere contemporaneamente: non modificano nulla.
- Uno **scrittore** deve essere da solo: nessun altro scrittore e nessun lettore.

Un semplice `synchronized` è corretto ma spreca parallelismo, perché mette in fila anche i lettori. Il monitor dei lettori-scrittori tiene il conto dei lettori attivi e dello scrittore:

```java
synchronized void inizioLettura() throws InterruptedException {
    while (scrittoreAttivo || scrittoriInAttesa > 0) wait();   // priorità agli scrittori
    lettoriAttivi++;
}
synchronized void fineLettura() {
    if (--lettoriAttivi == 0) notifyAll();
}
synchronized void inizioScrittura() throws InterruptedException {
    scrittoriInAttesa++;
    try { while (scrittoreAttivo || lettoriAttivi > 0) wait(); }
    finally { scrittoriInAttesa--; }
    scrittoreAttivo = true;
}
synchronized void fineScrittura() {
    scrittoreAttivo = false;
    notifyAll();
}
```

| Politica | Vantaggio | Rischio |
| --- | --- | --- |
| Priorità ai lettori (i lettori entrano sempre se non scrive nessuno) | Massimo parallelismo di lettura | Starvation degli scrittori |
| Priorità agli scrittori (i nuovi lettori aspettano se uno scrittore è in attesa) | Gli aggiornamenti non restano indietro | Starvation dei lettori se le scritture sono frequenti |
| Ordine di arrivo (equa) | Nessuna starvation | Meno parallelismo |

> 💻 **Esempio 14** – [`14-lettori_scrittori.java`](esempi/14-lettori_scrittori.java): fino a 5 lettori contemporanei, scrittori sempre da soli.

Java offre una soluzione pronta, `ReentrantReadWriteLock` (capitolo 3).

## 2.11 Il barbiere addormentato

Un altro problema di Dijkstra. Un negozio ha un barbiere, una poltrona e una sala d’attesa con N sedie.

- Se non ci sono clienti, il barbiere **dorme**.
- Un cliente che arriva sveglia il barbiere. Se il barbiere è occupato, si siede in sala d’attesa. Se le sedie sono tutte occupate, **se ne va**.
- Finito un taglio, il barbiere serve il prossimo cliente in attesa, se c’è.

Il problema mette insieme un buffer limitato (le sedie) e due attese che si incrociano: il barbiere aspetta i clienti, i clienti aspettano il barbiere. Il caso “negozio pieno” non va gestito con un’attesa ma con una **rinuncia**. Una soluzione sbagliata può lasciare il barbiere a dormire con clienti in sala, oppure un cliente in attesa per sempre.

> 💻 **Esempio 15** – [`15-barbiere_addormentato.java`](esempi/15-barbiere_addormentato.java): 12 clienti, 3 sedie; il programma conta i clienti serviti e quelli andati via.

È il modello di molti sistemi reali: un server con un numero limitato di connessioni in coda, uno sportello, un call center.

---

## Best practice

- Quando un’operazione richiede più lock, stabilisci un **ordine globale** e documentalo.
- Evita di chiamare codice esterno (*listener*, metodi astratti, *callback*) mentre tieni un lock.
- Dai un nome a ogni thread: rende leggibili i thread dump.
- Se un programma si blocca, prima di modificare il codice fai un **thread dump** e trova il ciclo.
- Dopo un conflitto, riprova dopo un’attesa **casuale**, non fissa.
- Scegli consapevolmente la politica di equità (lettori/scrittori, lock equi) in base a quale starvation è accettabile.

## Errori frequenti

- Pensare che il deadlock sia impossibile perché “i thread prendono i lock per pochissimo tempo”: basta un’esecuzione sfortunata.
- Prendere due lock in ordine diverso in due metodi diversi della stessa classe (per esempio `trasferisci(a, b)` e `trasferisci(b, a)`).
- Aggiungere `Thread.sleep()` per “evitare” un deadlock: lo rende solo più raro.
- Risolvere un deadlock con un timeout fisso e uguale per tutti: si ottiene un livelock.
- Confondere livelock e deadlock: nel livelock la CPU lavora al 100%, nel deadlock è ferma.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 06 | [Un deadlock a tre](esercizi/01-base.md#esercizio-06--un-deadlock-a-tre) | ★ base |
| 07 | [Le condizioni di Coffman](esercizi/01-base.md#esercizio-07--le-condizioni-di-coffman) | ★ base |
| 08 | [Filosofi a cena: cameriere e tutte o nessuna](esercizi/02-intermedio.md#esercizio-08--filosofi-a-cena-cameriere-e-tutte-o-nessuna) | ★★ intermedio |
| 09 | [Lettori-scrittori: misurare la starvation](esercizi/02-intermedio.md#esercizio-09--lettori-scrittori-misurare-la-starvation) | ★★ intermedio |
| 10 | [Un negozio con più barbieri](esercizi/03-avanzato.md#esercizio-10--un-negozio-con-più-barbieri) | ★★★ avanzato |
| 11 | [L’incrocio a quattro quadranti](esercizi/03-avanzato.md#esercizio-11--lincrocio-a-quattro-quadranti) | ★★★ avanzato |

---

## Domande di verifica

1. Che differenza c’è tra un problema di sicurezza e uno di vitalità? Fai un esempio di ciascuno.
2. Elenca le quattro condizioni di Coffman. Quale si rompe imponendo un ordine ai lock?
3. Perché nei filosofi a cena la soluzione “l’ultimo filosofo prende prima la destra” evita il deadlock?
4. Come si riconosce un deadlock in un programma Java in esecuzione?
5. Che differenza c’è tra deadlock e livelock? Come si evita il livelock?
6. Che cos’è la starvation? Indica due cause.
7. Descrivi l’inversione di priorità e la sua soluzione.
8. Nei lettori-scrittori, perché la priorità ai lettori può causare starvation? Di chi?

<details>
<summary>Risposte</summary>

1. Sicurezza: “non succede niente di male” (per esempio un incremento perso per una race condition). Vitalità: “prima o poi succede qualcosa di buono” (per esempio un thread che non ottiene mai il lock per un deadlock).
2. Mutua esclusione, possesso e attesa, nessuna prelazione, attesa circolare. L’ordine dei lock rompe l’attesa circolare.
3. Perché con quella scelta tutti prendono le forchette in ordine crescente: non può più formarsi un ciclo in cui ciascuno tiene la sinistra e aspetta la destra. Almeno un filosofo trova entrambe le forchette.
4. Con un thread dump (`jstack <PID>`, `Ctrl+\`, jconsole o VisualVM) che segnala “Found one Java-level deadlock”, oppure dal programma con `ThreadMXBean.findDeadlockedThreads()`. I thread coinvolti sono `BLOCKED` e la CPU è ferma.
5. Nel deadlock i thread sono bloccati e non consumano CPU; nel livelock sono attivi e consumano CPU ma non fanno progressi. Si evita rompendo la simmetria, per esempio con attese casuali prima di riprovare.
6. Un thread che non ottiene mai la risorsa perché altri la ottengono sempre prima. Cause: lock non equi, priorità, politiche sbilanciate (per esempio priorità ai lettori), sezioni critiche lunghe con rientro immediato.
7. Un thread ad alta priorità aspetta un lock tenuto da uno a bassa priorità, che non viene eseguito perché un thread a priorità media gli toglie la CPU. Soluzione: ereditarietà della priorità, cioè il thread che tiene il lock eredita temporaneamente la priorità di chi lo aspetta.
8. Perché se arrivano lettori in continuazione ce n’è sempre almeno uno attivo, e il contatore dei lettori non torna mai a zero: gli scrittori aspettano per sempre.

</details>

---

[← Visibilità e Java Memory Model](01-java_memory_model.md) · [Indice](README.md) · [Lock espliciti e variabili atomiche →](03-lock_e_variabili_atomiche.md)
