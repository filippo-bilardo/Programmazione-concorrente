# Capitolo 1 – Visibilità e Java Memory Model

*Un thread può non vedere un valore scritto da un altro, anche quando non c’è alcuna race condition. Il capitolo spiega perché (registri, cache, riordino delle istruzioni) e presenta le regole del Java Memory Model: la relazione happens-before, `volatile`, la pubblicazione sicura degli oggetti e il singleton thread-safe.*

> [← Modulo 10 – Comunicazione e sincronizzazione di base](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md) · [Indice](README.md) · [I problemi classici della concorrenza →](02-problemi_classici.md)

## Obiettivi

- Capire perché un thread può **non vedere** un valore scritto da un altro thread, anche senza race condition.
- Conoscere le regole del **Java Memory Model** e la relazione **happens-before**.
- Usare correttamente `volatile`, sapendo che cosa garantisce e che cosa **non** garantisce.
- Pubblicare in modo sicuro un oggetto condiviso: campi `final`, immutabilità, niente fuga di `this`.
- Scrivere un singleton thread-safe e riconoscere il *false sharing*.

---

## 1.1 Il problema: un thread che non vede

Nel modulo 10 abbiamo visto un primo tipo di errore: due thread che **scrivono** lo stesso dato e perdono aggiornamenti. Qui c’è un errore diverso e più sorprendente. Un thread **scrive** un dato, un altro lo **legge**, e il secondo non vede **mai** il nuovo valore.

```java
static boolean fermati = false;              // NON volatile

// thread lavoratore
while (!fermati) {
    giri++;
}

// main, mezzo secondo dopo
fermati = true;                              // il lavoratore spesso non si ferma MAI
```

> 💻 **Esempio 01** – [`01-visibilita_senza_volatile.java`](esempi/01-visibilita_senza_volatile.java): dopo 3 secondi il lavoratore gira ancora, in stato `RUNNABLE`.

Non c’è nessuna race condition nel senso del modulo 10: c’è un solo scrittore. Eppure il programma è sbagliato, e il motivo non è nel codice Java ma in **come viene eseguito**.

## 1.2 Perché succede: registri, cache e compilatore

Tra il codice che scriviamo e la memoria ci sono tre livelli che, per andare più veloci, **non** mostrano subito le scritture agli altri thread:

```
     Core 0                         Core 1
  ┌───────────┐                  ┌───────────┐
  │ registri  │  thread main     │ registri  │  thread lavoratore
  │ store buf.│                  │ store buf.│
  │ cache L1  │                  │ cache L1  │
  └─────┬─────┘                  └─────┬─────┘
        └──────────┬───────────────────┘
             cache L2/L3 e RAM (memoria condivisa)
```

| Livello | Che cosa fa per ottimizzare | Effetto sugli altri thread |
| --- | --- | --- |
| **Compilatore JIT** | Vede che nel ciclo nessuno modifica `fermati`, lo legge **una volta** e lo tiene in un registro: `if (!fermati) while (true) giri++;` | Il ciclo non rilegge mai la variabile |
| **Processore** | Esegue le istruzioni fuori ordine e mette le scritture in un *store buffer* prima di mandarle in cache | Una scrittura può arrivare in ritardo o in un ordine diverso |
| **Cache** | Ogni core ha la propria copia dei dati | Due core possono vedere per un attimo valori diversi |

Queste ottimizzazioni sono **legali**. Ogni thread, preso da solo, si comporta come se le istruzioni fossero eseguite in ordine, ma un altro thread può osservare qualcosa di diverso. Per i programmi a un solo thread il risultato è identico e molto più veloce. Per i programmi concorrenti serve un **contratto** che dica quando una scrittura è garantita visibile.

## 1.3 Il Java Memory Model e la relazione happens-before

Il **Java Memory Model** (JMM, specifica del linguaggio, capitolo 17) è quel contratto. Non descrive le cache o i registri di una CPU specifica: definisce in astratto **quali valori una lettura può vedere**. Il concetto centrale è la relazione **happens-before** (“avviene prima”).

> Se l’azione A **happens-before** l’azione B, allora tutto ciò che A ha scritto è **visibile** a B, e B non può “vedere” A come avvenuta dopo.

Se tra una scrittura e una lettura di thread diversi **non** c’è una catena happens-before, la lettura può restituire il nuovo valore, un valore vecchio, oppure (per `long`/`double` non volatile) un valore mescolato. Il programma ha una **data race**.

Le regole principali:

| Regola | A happens-before B se… |
| --- | --- |
| **Ordine del programma** | A viene prima di B nello stesso thread |
| **Lock** | A è il rilascio (`unlock`, uscita da `synchronized`) di un lock e B è una successiva acquisizione **dello stesso** lock |
| **Volatile** | A è una scrittura di una variabile `volatile` e B è una lettura successiva **della stessa** variabile |
| **Avvio di un thread** | A è `t.start()` e B è un’azione del thread `t` |
| **Fine di un thread** | A è un’azione del thread `t` e B è il ritorno da `t.join()` (o `t.isAlive()` che restituisce `false`) |
| **Interruzione** | A è `t.interrupt()` e B è il momento in cui `t` si accorge dell’interruzione |
| **Costruttore e campi final** | I campi `final` assegnati nel costruttore sono visibili a chiunque veda il riferimento all’oggetto (se `this` non è fuggito, § 1.6) |
| **Transitività** | A happens-before B e B happens-before C ⇒ A happens-before C |

È grazie a queste regole che i programmi dei moduli 8–10 erano corretti. Il `main` legge i risultati dopo `join()` (regola della fine di un thread), oppure dopo aver preso lo stesso lock usato da chi scriveva (regola del lock).

**Pubblicare dati con un flag volatile.** Per la transitività basta **una** variabile volatile per pubblicare molti dati normali:

```java
// produttore                              // consumatore
testo = "messaggio";      // (1)           while (!pronto) { }      // (3) lettura volatile
numero = 42;              // (1)           usa(testo, numero);      // (4) vede i valori di (1)
pronto = true;            // (2) scrittura volatile
```

(1) → (2) per l’ordine del programma, (2) → (3) per la regola volatile, (3) → (4) per l’ordine del programma: quindi (1) happens-before (4).

> 💻 **Esempio 04** – [`04-happens_before.java`](esempi/04-happens_before.java): 10.000 pubblicazioni, nessun dato incoerente.

## 1.4 `volatile`: visibilità sì, atomicità no

Una variabile dichiarata `volatile`:

- viene **sempre** letta e scritta in memoria condivisa (il JIT non può tenerla in un registro né eliminare le letture);
- ogni scrittura è visibile alle letture successive degli altri thread;
- non può essere riordinata con le letture e scritture che la precedono o la seguono (vale la regola happens-before del § 1.3);
- le letture e scritture di `long` e `double` volatile sono atomiche.

Basta aggiungere `volatile` al flag dell’esempio 01 per far fermare il lavoratore in pochi millisecondi.

> 💻 **Esempio 02** – [`02-flag_volatile.java`](esempi/02-flag_volatile.java)

Ma `volatile` **non** rende atomiche le operazioni composte. `contatore++` su un `volatile int` resta lettura + somma + scrittura, e due thread perdono incrementi esattamente come nel modulo 10.

> 💻 **Esempio 03** – [`03-volatile_non_atomico.java`](esempi/03-volatile_non_atomico.java): `volatile` perde incrementi, `synchronized` e `AtomicInteger` no.

| | Visibilità | Atomicità di operazioni composte | Può bloccare il thread |
| --- | --- | --- | --- |
| `volatile` | ✔ | ✘ | No |
| `synchronized` / `Lock` | ✔ | ✔ | Sì |
| Variabili atomiche (`AtomicInteger`…) | ✔ | ✔ (per le operazioni offerte) | No |

**Quando basta `volatile`:**

- un **flag** scritto da un thread e letto da altri (`fermati`, `pronto`, `inizializzato`);
- un riferimento a un **oggetto immutabile** che viene sostituito per intero (§ 1.6);
- una variabile scritta da **un solo thread** e letta da molti (per esempio l’ultima temperatura misurata).

In tutti gli altri casi, cioè quando il nuovo valore dipende da quello vecchio o quando più variabili cambiano insieme, serve un lock o una variabile atomica.

## 1.5 Il riordino delle istruzioni

Il JMM permette anche di **riordinare** istruzioni indipendenti. Consideriamo due thread, con `x` e `y` inizialmente 0:

```
Thread 1:   x = 1;   r1 = y;
Thread 2:   y = 1;   r2 = x;
```

Qualunque intreccio “sequenziale” delle quattro istruzioni dà almeno un 1: (r1, r2) può essere (0, 1), (1, 0) o (1, 1). Eppure **(0, 0)** è possibile. Ogni processore può eseguire la lettura prima che la propria scrittura sia uscita dallo *store buffer*, perché riguardano variabili diverse.

> 💻 **Esempio 05** – [`05-riordino.java`](esempi/05-riordino.java): con variabili normali (0, 0) compare qualche volta su centinaia di migliaia di prove; con `volatile` mai. La frequenza dipende molto dal processore.

La lezione non è “ricordarsi tutti i riordini possibili”, che è impossibile. La lezione è che **senza sincronizzazione non si può ragionare sull’ordine in cui un altro thread vede le nostre scritture**. Con `synchronized`, `volatile` e le classi di `java.util.concurrent` invece valgono le garanzie happens-before.

## 1.6 Pubblicazione sicura e immutabilità

**Pubblicare** un oggetto significa renderlo raggiungibile da altri thread: assegnarlo a un campo condiviso, passarlo a un thread, inserirlo in una collezione condivisa. Una pubblicazione **non sicura** può far vedere a un altro thread il riferimento all’oggetto **prima** dei valori dei suoi campi, cioè un oggetto “mezzo costruito”.

Modi sicuri di pubblicare un oggetto:

1. inizializzarlo in un campo `static` con un inizializzatore statico (la JVM lo garantisce);
2. salvare il riferimento in un campo `volatile` o in un `AtomicReference`;
3. salvarlo in un campo `final` di un oggetto costruito correttamente;
4. salvarlo in un campo protetto da un lock (lettura e scrittura sotto lo stesso lock);
5. passarlo a un thread prima di `start()`, o inserirlo in una collezione concorrente o in una `BlockingQueue` (modulo 12).

**Gli oggetti immutabili sono speciali.** Se tutti i campi sono `final` e il costruttore non lascia fuggire `this`, il JMM garantisce che chiunque veda il riferimento vede anche i campi inizializzati, **anche** se la pubblicazione non è sicura. È il motivo per cui `String`, `Integer` e i `record` si possono condividere liberamente.

**La fuga di `this`.** Un oggetto non è costruito correttamente se il costruttore rende `this` visibile ad altri thread prima di terminare: avvia un thread che lo usa, lo registra come *listener*, lo salva in un campo statico. Neppure i campi `final` sono al sicuro in questo caso.

```java
SensoreSbagliato(String nome) {
    new Thread(() -> System.out.println(descrivi())).start();   // this fugge!
    this.nome = nome;                                           // troppo tardi
}
```

La soluzione è costruire prima e pubblicare dopo, per esempio con un metodo *factory*:

```java
static SensoreCorretto crea(String nome) {
    SensoreCorretto s = new SensoreCorretto(nome);   // costruito completamente
    new Thread(() -> usa(s)).start();                // poi pubblicato
    return s;
}
```

> 💻 **Esempio 06** – [`06-pubblicazione_sicura.java`](esempi/06-pubblicazione_sicura.java): con la fuga di `this` il thread vede `nome = null, soglia = 0`.

**Schema “oggetto immutabile + riferimento volatile”.** Per uno stato composto da più campi che cambia di rado (una configurazione, una posizione, un listino), si crea ogni volta un **nuovo** oggetto immutabile e si sostituisce il riferimento:

```java
record Configurazione(String host, int porta) { }
static volatile Configurazione attuale = new Configurazione("localhost", 80);

// scrittore:  attuale = new Configurazione("server", 8080);   // sostituzione in blocco
// lettori:    Configurazione c = attuale;  usa(c.host(), c.porta());  // sempre coerente
```

I lettori non prendono alcun lock e non vedono mai un host nuovo con una porta vecchia.

## 1.7 Il singleton e il double-checked locking

Un **singleton** è una classe con una sola istanza, spesso creata la prima volta che serve (*inizializzazione pigra*). La versione ingenua contiene un controlla-poi-agisci:

```java
static Singleton getIstanza() {
    if (istanza == null) istanza = new Singleton();   // due thread possono crearne due
    return istanza;
}
```

| Versione | Corretta? | Note |
| --- | --- | --- |
| Pigra senza sincronizzazione | ✘ | Più istanze; inoltre la pubblicazione non è sicura |
| Metodo `static synchronized` | ✔ | Semplice; ogni chiamata prende il lock, anche dopo la creazione |
| **Double-checked locking** con campo `volatile` | ✔ | Lock solo la prima volta. **Senza `volatile` è sbagliato**: un thread può vedere il riferimento prima dei campi |
| **Classe holder** (inizializzazione su richiesta) | ✔ | Nessun lock: la JVM inizializza la classe interna una sola volta, al primo uso. È la soluzione consigliata |
| `enum` con un solo valore | ✔ | Anche resistente alla serializzazione |

```java
class Singleton {
    private Singleton() { }
    private static class Holder {
        static final Singleton ISTANZA = new Singleton();   // creato al primo accesso a Holder
    }
    static Singleton getIstanza() { return Holder.ISTANZA; }
}
```

> 💻 **Esempio 07** – [`07-singleton.java`](esempi/07-singleton.java): con 8 thread la versione ingenua crea 8 istanze, le altre una.

## 1.8 `long` e `double`: scritture spezzate

Il JMM garantisce che la lettura o la scrittura di una variabile sia **atomica** (mai “mezza vecchia e mezza nuova”) per tutti i tipi, tranne `long` e `double` **non volatile**. Questi sono a 64 bit e su alcune piattaforme a 32 bit possono essere scritti in due metà (*word tearing*). Un altro thread potrebbe leggere i 32 bit alti nuovi e i 32 bassi vecchi. Sulle JVM a 64 bit attuali non succede in pratica, ma la regola resta: un `long` o `double` condiviso va dichiarato `volatile` o protetto da un lock.

## 1.9 False sharing

Il *false sharing* è un problema di **prestazioni**, non di correttezza. La cache non trasferisce singoli byte ma **linee** da 64 byte (di solito). Se due thread scrivono variabili **diverse** che stanno nella **stessa linea**, ogni scrittura di un core invalida la copia dell’altro, e la linea “rimbalza” tra i core anche se i thread non condividono alcun dato.

```
linea di cache (64 byte):  [ contatoreA | contatoreB | ... ]
                               ↑ core 0      ↑ core 1    → la linea passa di continuo da un core all'altro
```

Rimedi: distanziare in memoria i dati scritti da thread diversi (per esempio celle lontane di un array, o campi di riempimento), oppure far accumulare a ogni thread i propri risultati in variabili **locali** e scriverli una volta sola alla fine, come nella somma parallela del modulo 9.

> 💻 **Esempio 08** – [`08-false_sharing.java`](esempi/08-false_sharing.java): due thread aggiornano due celle vicine o lontane dello stesso array. La differenza va da circa 1,5 volte a più di 5 volte, a seconda del processore.

---

## Best practice

- Ogni variabile condivisa e modificabile deve avere una **politica di sincronizzazione** chiara: protetta da un lock, `volatile`, atomica oppure immutabile. Scrivila in un commento.
- Usa `volatile` per flag e per riferimenti a oggetti immutabili; per tutto il resto usa lock o classi atomiche.
- Preferisci gli **oggetti immutabili** (`final`, `record`): si condividono senza sincronizzazione.
- Non avviare thread e non registrare `this` nel costruttore: usa un metodo *factory*.
- Per un singleton pigro usa la classe *holder* o un `enum`.
- Non cercare di “indovinare” il comportamento della CPU: affidati alle regole happens-before.

## Errori frequenti

- Pensare che una variabile scritta da un thread sia “prima o poi” visibile agli altri anche senza sincronizzazione.
- Usare `volatile` per un contatore o per un controlla-poi-agisci (`if (!inizializzato) { ...; inizializzato = true; }`).
- Rendere `volatile` il riferimento a un oggetto **modificabile** e credere che anche le modifiche ai suoi campi diventino sicure.
- Scrivere il double-checked locking senza `volatile`.
- Credere che un programma con data race sia corretto perché “sul mio computer funziona”: su un’altra CPU, con un’altra JVM o dopo l’ottimizzazione del JIT il comportamento può cambiare.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 01 | [Flag di arresto](esercizi/01-base.md#esercizio-01--flag-di-arresto) | ★ base |
| 02 | [Vero o falso sul Java Memory Model](esercizi/01-base.md#esercizio-02--vero-o-falso-sul-java-memory-model) | ★ base |
| 03 | [Configurazione ricaricabile](esercizi/02-intermedio.md#esercizio-03--configurazione-ricaricabile) | ★★ intermedio |
| 04 | [Trova l’errore: visibilità](esercizi/02-intermedio.md#esercizio-04--trova-lerrore-visibilità) | ★★ intermedio |
| 05 | [False sharing: misure](esercizi/03-avanzato.md#esercizio-05--false-sharing-misure) | ★★★ avanzato |

---

## Domande di verifica

1. Perché un thread può non vedere mai un valore scritto da un altro thread? Indica due cause.
2. Che cosa significa che l’azione A *happens-before* l’azione B? Indica tre regole che la stabiliscono.
3. Che cosa garantisce `volatile`? Perché non basta per un contatore?
4. Perché un flag `volatile` può “pubblicare” anche variabili normali scritte prima di esso?
5. Che cos’è la fuga di `this`? Perché è pericolosa anche con campi `final`?
6. Perché il double-checked locking richiede `volatile`? Quale alternativa non usa lock?
7. Perché gli oggetti immutabili si possono condividere senza sincronizzazione?
8. Che cos’è il *false sharing*? È un problema di correttezza o di prestazioni?

<details>
<summary>Risposte</summary>

1. Perché il compilatore JIT può tenere il valore in un registro e non rileggerlo, e perché processore e cache possono ritardare o riordinare le scritture. Senza una relazione happens-before il JMM non garantisce la visibilità.
2. Che tutte le scritture fatte da A sono visibili a B. Regole: ordine del programma nello stesso thread; rilascio e successiva acquisizione dello stesso lock; scrittura e successiva lettura della stessa variabile volatile; `start()`; `join()`; transitività.
3. Visibilità immediata delle scritture, niente riordini attorno alla variabile, atomicità di lettura e scrittura singole (anche per `long`/`double`). Non rende atomico `contatore++`, che è lettura + somma + scrittura.
4. Per la transitività: le scritture normali precedono la scrittura volatile nell’ordine del programma; la scrittura volatile happens-before la lettura che vede il nuovo valore; quindi chi legge il flag vede anche le scritture precedenti.
5. Rendere `this` raggiungibile da altri thread prima che il costruttore finisca. L’altro thread può vedere i campi con i valori predefiniti (`null`, 0), anche se sono `final`, perché la garanzia sui campi `final` vale solo per oggetti costruiti correttamente.
6. Perché senza `volatile` un thread può vedere il riferimento non nullo prima che i campi dell’oggetto siano visibili, e usare un oggetto mezzo costruito. L’alternativa senza lock è la classe *holder* (oppure un `enum`).
7. Perché il loro stato non cambia dopo la costruzione e il JMM garantisce la visibilità dei campi `final` di un oggetto costruito correttamente: non ci sono scritture concorrenti da sincronizzare.
8. È il rallentamento che si ha quando thread diversi scrivono variabili diverse che stanno nella stessa linea di cache. È un problema di prestazioni, non di correttezza.

</details>

---

[← Modulo 10 – Comunicazione e sincronizzazione di base](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md) · [Indice](README.md) · [I problemi classici della concorrenza →](02-problemi_classici.md)
