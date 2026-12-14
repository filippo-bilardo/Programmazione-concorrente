# Capitolo 3 – Collezioni concorrenti

*Le collezioni di tutti i giorni, `ArrayList` e `HashMap`, si rompono se più thread le modificano insieme. Il package `java.util.concurrent` offre collezioni progettate per essere usate da molti thread: `ConcurrentHashMap` con le sue operazioni atomiche, `CopyOnWriteArrayList` per le liste lette spesso e modificate di rado, e le `BlockingQueue`, che risolvono il produttore-consumatore in poche righe. Il capitolo spiega come funzionano e come scegliere quella giusta.*

> [← Programmazione asincrona e parallela](02-completable_future_e_fork_join.md) · [Indice](README.md) · [Sincronizzatori →](04-sincronizzatori.md)

## Obiettivi

- Spiegare perché `ArrayList` e `HashMap` non sono thread-safe e quali errori producono.
- Conoscere i limiti delle collezioni sincronizzate (`Collections.synchronizedXxx`).
- Usare `ConcurrentHashMap` e le sue operazioni atomiche (`merge`, `compute`, `computeIfAbsent`, `putIfAbsent`).
- Usare `CopyOnWriteArrayList` e sapere quando conviene.
- Risolvere il produttore-consumatore con una `BlockingQueue` e fermare i consumatori con la “pillola avvelenata”.
- Scegliere la collezione concorrente adatta a un problema.

---

## 3.1 Le collezioni normali non sono thread-safe

Le collezioni del package `java.util` (`ArrayList`, `HashMap`, `HashSet`, `LinkedList`…) **non** sono sincronizzate: sono pensate per un solo thread, e sono veloci proprio per questo. Se più thread le modificano insieme:

- le modifiche si **perdono**, come per il contatore del [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/01-race_condition_e_synchronized.md): `add()` legge la dimensione, scrive l’elemento e incrementa la dimensione, e due thread possono scrivere nella stessa posizione;
- la struttura interna si **rompe**: `ArrayIndexOutOfBoundsException` durante il ridimensionamento dell’array, oppure (nelle vecchie versioni di `HashMap`) cicli infiniti;
- un thread che **scorre** la collezione mentre un altro la modifica riceve una `ConcurrentModificationException` (gli iteratori sono *fail-fast*).

Anche se ogni singolo metodo fosse sicuro, resterebbero le **operazioni composte**, come il controlla-poi-agisci:

```java
Integer v = mappa.get(parola);                    // due operazioni separate:
mappa.put(parola, v == null ? 1 : v + 1);         // tra le due un altro thread può scrivere
```

> 💻 **Esempio 11** – [`11-collezioni_non_thread_safe.java`](esempi/11-collezioni_non_thread_safe.java): quattro thread su un `ArrayList` e su una `HashMap` condivisi, poi le stesse operazioni con una lista sincronizzata.

## 3.2 Le collezioni sincronizzate

La soluzione storica sono i “wrapper” della classe `Collections`, che avvolgono una collezione e rendono `synchronized` ogni suo metodo (con un unico lock: la collezione stessa):

```java
List<Integer> lista = Collections.synchronizedList(new ArrayList<>());
Map<String, Integer> mappa = Collections.synchronizedMap(new HashMap<>());
```

Funzionano, ma hanno tre limiti:

- **un solo lock** per tutta la collezione: i thread fanno la fila anche per leggere, e con molti thread le prestazioni crollano;
- le **operazioni composte** restano non atomiche: il `get` + `put` del paragrafo precedente è sbagliato anche su una mappa sincronizzata;
- l’**iterazione** è fatta di tante chiamate separate (`hasNext()`, `next()`), quindi va protetta a mano per tutta la sua durata:

  ```java
  synchronized (lista) {                       // il lock usato dal wrapper è la lista stessa
      for (int x : lista) somma += x;
  }
  ```

Le collezioni di `java.util.concurrent` superano questi limiti: usano lock più fini o algoritmi senza lock, offrono operazioni composte atomiche e iteratori che non lanciano mai `ConcurrentModificationException`.

## 3.3 `ConcurrentHashMap`

`ConcurrentHashMap<K, V>` è la mappa thread-safe da usare in quasi tutti i casi:

- le **letture** non prendono lock e non si bloccano mai;
- le **scritture** bloccano solo il piccolo pezzo della tabella che modificano, quindi thread che scrivono chiavi diverse lavorano in parallelo;
- gli **iteratori** sono *debolmente consistenti*: non lanciano eccezioni e riflettono lo stato della mappa in un certo momento durante l’iterazione;
- **non** ammette chiavi o valori `null` (un `get()` che restituisce `null` significa sempre “chiave assente”).

Per aggiornare un valore non si usa `get()` + `put()`, ma uno dei metodi **atomici** della mappa:

| Metodo | Effetto atomico |
| --- | --- |
| `putIfAbsent(k, v)` | Inserisce `v` solo se `k` non c’è; restituisce il valore precedente |
| `computeIfAbsent(k, f)` | Se `k` non c’è, calcola `f(k)` e lo inserisce; restituisce il valore (vecchio o nuovo) |
| `computeIfPresent(k, f)` | Se `k` c’è, lo sostituisce con `f(k, vecchio)` (se `f` restituisce `null`, lo rimuove) |
| `compute(k, f)` | Sostituisce il valore con `f(k, vecchio)`, dove `vecchio` può essere `null` |
| `merge(k, v, f)` | Se `k` non c’è inserisce `v`, altrimenti lo sostituisce con `f(vecchio, v)` |
| `replace(k, atteso, nuovo)` | Come un Compare-And-Swap: sostituisce solo se il valore è ancora `atteso` |
| `remove(k, atteso)` | Rimuove solo se il valore è ancora `atteso` |

Il conteggio delle parole diventa una sola riga, corretta anche con molti thread:

```java
ConcurrentHashMap<String, Integer> conteggi = new ConcurrentHashMap<>();
conteggi.merge(parola, 1, Integer::sum);           // 1 la prima volta, poi vecchio + 1

// Una lista per chiave, creata una sola volta anche se due thread arrivano insieme
indice.computeIfAbsent(iniziale, k -> new CopyOnWriteArrayList<>()).add(parola);
```

Le funzioni passate a `compute`, `merge` e simili vengono eseguite **mentre il pezzo della mappa è bloccato**: devono essere brevi e non devono modificare la mappa stessa.

Per un **insieme** thread-safe si usa `ConcurrentHashMap.newKeySet()`, che restituisce un `Set<K>` basato su una `ConcurrentHashMap`.

> 💻 **Esempio 12** – [`12-concurrent_hash_map.java`](esempi/12-concurrent_hash_map.java): quattro thread contano le parole di un testo con `get` + `put` (conteggi persi), con `merge` e con `compute` (conteggi esatti).

## 3.4 `CopyOnWriteArrayList`

`CopyOnWriteArrayList` (e il corrispondente `CopyOnWriteArraySet`) segue una strategia opposta: **ogni modifica crea una copia** dell’array interno, e poi sostituisce il riferimento in un colpo solo. Le letture e le iterazioni non prendono alcun lock e lavorano su una **istantanea** (*snapshot*): chi sta scorrendo la lista non vede le modifiche fatte nel frattempo, ma non riceve mai eccezioni.

| | `CopyOnWriteArrayList` |
| --- | --- |
| Lettura, iterazione | Velocissime, senza lock |
| `add`, `set`, `remove` | Costose: copiano tutto l’array |
| Iteratore | Istantanea al momento della creazione; non supporta `remove()` |
| Quando usarla | Liste **lette molto spesso e modificate di rado** e piccole |

L’esempio tipico è la lista degli **ascoltatori** (*listener*) di un evento: si scorre a ogni evento, ma un ascoltatore si aggiunge o si toglie raramente. Per una lista modificata spesso, invece, ogni `add` copierebbe tutto l’array: meglio una coda concorrente o una lista sincronizzata.

> 💻 **Esempio 13** – [`13-copy_on_write.java`](esempi/13-copy_on_write.java): un sensore che avvisa i suoi ascoltatori mentre un altro thread ne aggiunge di nuovi, con `ArrayList` e con `CopyOnWriteArrayList`.

## 3.5 Le `BlockingQueue` e il produttore-consumatore

Una `BlockingQueue<E>` è una coda thread-safe con operazioni che **aspettano**: `put()` aspetta se la coda è piena, `take()` aspetta se è vuota. È esattamente il buffer limitato che abbiamo costruito a mano nel [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/02-comunicazione_tra_thread.md#26-il-problema-produttore-consumatore) con `wait()`/`notifyAll()`, e nel modulo 11 con le [`Condition`](../C.04-sincronizzazione_avanzata_in_java/03-lock_e_variabili_atomiche.md#36-condition-più-code-di-attesa-sullo-stesso-lock) e con i [semafori](../C.04-sincronizzazione_avanzata_in_java/04-semafori.md#46-produttore-consumatore-con-tre-semafori). Ed è l’equivalente delle code di FreeRTOS (`xQueueSend` / `xQueueReceive`, [modulo A.06](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)).

Ogni operazione esiste in quattro versioni, che differiscono per che cosa fanno quando la coda è piena (inserimento) o vuota (estrazione):

| | Lancia un’eccezione | Restituisce un valore speciale | **Aspetta** | Aspetta al massimo |
| --- | --- | --- | --- | --- |
| Inserire | `add(e)` | `offer(e)` → `false` | `put(e)` | `offer(e, t, unità)` |
| Estrarre | `remove()` | `poll()` → `null` | `take()` | `poll(t, unità)` |
| Leggere senza estrarre | `element()` | `peek()` → `null` | – | – |

Il produttore-consumatore diventa:

```java
BlockingQueue<Ordine> coda = new ArrayBlockingQueue<>(5);   // al massimo 5 ordini in attesa

// produttore
coda.put(nuovoOrdine);                 // aspetta se la coda è piena

// consumatore
Ordine o = coda.take();                // aspetta se la coda è vuota
elabora(o);
```

Niente `synchronized`, niente `while` con `wait()`, niente `notifyAll()`: la coda fa tutto da sola.

**Come si fermano i consumatori?** Un consumatore bloccato in `take()` aspetterebbe per sempre. Le soluzioni:

- la **pillola avvelenata** (*poison pill*): quando i produttori hanno finito, si mette in coda un valore speciale, uno per ogni consumatore; chi lo estrae esce dal ciclo;
- l’**interruzione**: `take()` risponde a `interrupt()` lanciando `InterruptedException` (per esempio con `shutdownNow()` di un executor);
- il **timeout**: `poll(t, unità)` restituisce `null` se non arriva nulla entro il tempo indicato.

```java
static final Ordine PILLOLA = new Ordine("FINE");

while (true) {
    Ordine o = coda.take();
    if (o == PILLOLA) break;           // confronto con ==: proprio quell’oggetto
    elabora(o);
}
```

Le principali implementazioni:

| Classe | Caratteristiche |
| --- | --- |
| `ArrayBlockingQueue` | Capacità **fissa**, decisa alla creazione; un array circolare |
| `LinkedBlockingQueue` | Capacità facoltativa (predefinita: praticamente illimitata); lock separati per testa e coda |
| `PriorityBlockingQueue` | Estrae per **priorità** (un `Comparator`), non per ordine di arrivo; illimitata |
| `DelayQueue` | Un elemento si può estrarre solo dopo che è scaduto il suo ritardo |
| `SynchronousQueue` | Capacità **zero**: ogni `put` aspetta un `take` (consegna “di mano in mano”) |
| `LinkedBlockingDeque` | Coda a doppio ingresso: inserimento ed estrazione da entrambe le estremità |

Una coda **limitata** (come `ArrayBlockingQueue`) ha un vantaggio importante: se i consumatori sono più lenti dei produttori, la coda si riempie e i produttori **rallentano**, invece di accumulare dati fino a esaurire la memoria.

> 💻 **Esempio 14** – [`14-blocking_queue.java`](esempi/14-blocking_queue.java): due produttori, tre consumatori, una `ArrayBlockingQueue` di 5 posti e la pillola avvelenata per terminare.

## 3.6 Altre strutture concorrenti

| Classe | Che cos’è |
| --- | --- |
| `ConcurrentLinkedQueue`, `ConcurrentLinkedDeque` | Code **non bloccanti** e senza lock (basate sul Compare-And-Swap del [modulo 11](../C.04-sincronizzazione_avanzata_in_java/03-lock_e_variabili_atomiche.md#310-compare-and-swap-e-algoritmi-lock-free)): `poll()` restituisce `null` se la coda è vuota, non aspetta mai |
| `ConcurrentSkipListMap`, `ConcurrentSkipListSet` | Mappa e insieme **ordinati** e thread-safe: le versioni concorrenti di `TreeMap` e `TreeSet` |
| `PriorityBlockingQueue` | Coda bloccante con priorità (vedi la tabella del § 3.5) |

> 💻 **Esempio 15** – [`15-altre_strutture.java`](esempi/15-altre_strutture.java): un pronto soccorso con `PriorityBlockingQueue`, la classifica di una gara con `ConcurrentSkipListMap` e un log con `ConcurrentLinkedQueue`.

## 3.7 Quale collezione scegliere?

| Esigenza | Collezione |
| --- | --- |
| Mappa condivisa letta e scritta da molti thread | `ConcurrentHashMap` |
| Contatori per chiave, indici, cache | `ConcurrentHashMap` con `merge` / `computeIfAbsent` |
| Insieme condiviso | `ConcurrentHashMap.newKeySet()` |
| Mappa o insieme **ordinati** | `ConcurrentSkipListMap` / `ConcurrentSkipListSet` |
| Lista letta spesso e modificata di rado (ascoltatori, configurazione) | `CopyOnWriteArrayList` |
| Passare dati da produttori a consumatori | `BlockingQueue`: `ArrayBlockingQueue` (limitata) o `LinkedBlockingQueue` |
| Elaborare prima gli elementi più urgenti | `PriorityBlockingQueue` |
| Coda in cui nessuno deve mai aspettare | `ConcurrentLinkedQueue` |
| Collezione usata da un solo thread | Le collezioni normali: sono le più veloci |

---

## Best practice

- Non condividere tra thread collezioni normali: usa una collezione concorrente, oppure confina la collezione in un solo thread.
- Con `ConcurrentHashMap` usa i metodi atomici (`merge`, `compute`, `computeIfAbsent`, `putIfAbsent`) al posto di `get` + `put`.
- Tieni brevi le funzioni passate a `compute` e `merge`, e non modificare la mappa al loro interno.
- Per il produttore-consumatore usa una `BlockingQueue` limitata, così i produttori rallentano quando i consumatori non tengono il passo.
- Prevedi sempre come fermare i consumatori (pillola avvelenata, interruzione o timeout).
- Usa `CopyOnWriteArrayList` solo per liste piccole e modificate di rado.

## Errori frequenti

- Fare `get` + `put` (o `containsKey` + `put`) su una `ConcurrentHashMap`: ogni singola operazione è sicura, la coppia no.
- Credere che `Collections.synchronizedList` renda sicura anche l’iterazione.
- Usare `size()` o `isEmpty()` di una collezione concorrente per decidere che cosa fare subito dopo: il valore può essere già cambiato.
- Inserire `null` in una `ConcurrentHashMap` o in una `BlockingQueue`: `NullPointerException`.
- Usare `add()` o `remove()` di una `BlockingQueue` al posto di `put()` e `take()`: invece di aspettare lanciano un’eccezione.
- Dimenticare la pillola avvelenata, o metterne una sola con più consumatori: alcuni consumatori restano bloccati in `take()` e il programma non termina.
- Usare `CopyOnWriteArrayList` per una lista che riceve migliaia di `add`: ogni inserimento copia tutto l’array.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 06 | [Conteggio delle parole](esercizi/01-base.md#esercizio-06--conteggio-delle-parole) | ★ base |
| 07 | [La pizzeria con la `BlockingQueue`](esercizi/02-intermedio.md#esercizio-07--la-pizzeria-con-la-blockingqueue) | ★★ intermedio |
| 08 | [Trova l’errore: collezioni concorrenti](esercizi/02-intermedio.md#esercizio-08--trova-lerrore-collezioni-concorrenti) | ★★ intermedio |

---

## Domande di verifica

1. Quali errori possono verificarsi se più thread usano insieme un `ArrayList`?
2. Quali sono i limiti di `Collections.synchronizedMap`?
3. Perché `if (!m.containsKey(k)) m.put(k, v);` è sbagliato anche con una `ConcurrentHashMap`? Come si corregge?
4. Che cosa fanno `merge(k, 1, Integer::sum)` e `computeIfAbsent(k, f)`?
5. Come funziona `CopyOnWriteArrayList`? Quando conviene e quando no?
6. Che differenza c’è tra `offer`, `put` e `add` in una `BlockingQueue`?
7. Che cos’è la pillola avvelenata? Quante ne servono con tre consumatori?
8. Perché una coda limitata è spesso meglio di una illimitata?

<details>
<summary>Risposte</summary>

1. Elementi persi (due thread scrivono nella stessa posizione), dimensione sbagliata, eccezioni come `ArrayIndexOutOfBoundsException` durante il ridimensionamento, e `ConcurrentModificationException` se un thread itera mentre un altro modifica.
2. Un solo lock per tutta la mappa (i thread fanno la fila anche per leggere), operazioni composte non atomiche, iterazione da proteggere a mano con `synchronized (mappa)`.
3. È un controlla-poi-agisci: tra `containsKey` e `put` un altro thread può inserire la stessa chiave, e il suo valore viene sovrascritto. Si corregge con `m.putIfAbsent(k, v)` (o `computeIfAbsent`).
4. `merge(k, 1, Integer::sum)` inserisce 1 se `k` manca, altrimenti somma 1 al valore: è un contatore atomico per chiave. `computeIfAbsent(k, f)` calcola e inserisce il valore solo se `k` manca, e restituisce il valore associato a `k`.
5. Ogni modifica copia l’array interno; letture e iterazioni lavorano senza lock su un’istantanea. Conviene per liste piccole, lette spesso e modificate di rado; non conviene se le modifiche sono frequenti.
6. Con la coda piena `add` lancia un’eccezione, `offer` restituisce `false`, `put` aspetta che si liberi un posto.
7. È un valore speciale messo in coda per dire “non arriverà altro”: il consumatore che lo estrae termina. Con tre consumatori servono tre pillole, una per ciascuno.
8. Perché se i consumatori sono più lenti dei produttori la coda si riempie e `put` fa aspettare i produttori (contropressione); con una coda illimitata i dati si accumulano in memoria finché il programma esaurisce la memoria.

</details>

---

[← Programmazione asincrona e parallela](02-completable_future_e_fork_join.md) · [Indice](README.md) · [Sincronizzatori →](04-sincronizzatori.md)
