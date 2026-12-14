# Modulo 10 – Esercizi di livello avanzato ★★★

> [← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)

Esercizi che richiedono di progettare la sincronizzazione di un intero sistema, fare misure e ragionare sull’equità. Ognuno richiede da una a due ore; il progetto finale è pensato per un lavoro di gruppo di più giorni.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 07 | [Trasferimenti tra conti](#esercizio-07--trasferimenti-tra-conti) | 1 | Codice |
| 08 | [Granularità dei lock](#esercizio-08--granularità-dei-lock) | 1 | Codice e misure |
| 15 | [Pipeline a tre stadi](#esercizio-15--pipeline-a-tre-stadi) | 2 | Codice |
| 16 | [Ponte a senso unico alternato](#esercizio-16--ponte-a-senso-unico-alternato) | 2 | Codice |
| – | [Progetto di fine modulo: la pizzeria](#progetto-di-fine-modulo-la-pizzeria) | 1–2 | Progetto |


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 07 – Trasferimenti tra conti

**Capitolo 1** · Codice · *Concetti: invariante su più oggetti, operazione atomica su più dati*

Una banca ha **10 conti** da 1.000 € ciascuno: il totale è sempre 10.000 €, perché i soldi si spostano da un conto all’altro ma non si creano né si distruggono. Questo è l’**invariante** da proteggere.

- **Quattro cassieri** (thread) eseguono 100.000 trasferimenti ciascuno: conto di partenza, conto di arrivo e importo (1–100 €) casuali. Un trasferimento avviene solo se il conto di partenza ha abbastanza soldi.
- **Un revisore** (thread) ogni 10 ms calcola il totale di tutti i conti e segnala un errore se è diverso da 10.000 €.

```java
class Banca {
    private final long[] saldi;

    Banca(int conti, long saldoIniziale) {
        saldi = new long[conti];
        Arrays.fill(saldi, saldoIniziale);
    }

    /** Sposta importo da un conto all'altro, se possibile. */
    boolean trasferisci(int da, int a, long importo) {
        // ...
    }

    /** Totale di tutti i conti, letto in modo coerente. */
    long totale() {
        // ...
    }
}
```

1. Scrivi prima una versione **senza** sincronizzazione e mostra che il revisore vede totali sbagliati e che alla fine il totale può essere diverso da 10.000.
2. Correggi: il revisore non deve **mai** vedere un totale sbagliato, nemmeno durante i trasferimenti.

Output atteso della versione corretta:

```
Revisore: 412 controlli, 0 errori
Totale finale: 10000 € ✔
Trasferimenti eseguiti: 391.227, rifiutati per saldo insufficiente: 8.773
```

**Domande**:

1. Perché non basta rendere thread-safe ogni singolo conto (un oggetto `Conto` con metodi `synchronized`)? Descrivi che cosa potrebbe vedere il revisore.
2. Un solo lock per tutta la banca è semplice ma limita il parallelismo. Se usassi un lock per conto, in che ordine dovresti prenderli in `trasferisci()` per evitare che due cassieri si blocchino a vicenda? (È il **deadlock**, argomento del modulo 11.)

---

## Esercizio 08 – Granularità dei lock

**Capitolo 1** · Codice e misure · *Concetti: contesa sui lock, lock separati per dati indipendenti*

Una classe gestisce due contatori **indipendenti**, `a` e `b`. Due thread incrementano solo `a`, altri due solo `b`, 20 milioni di volte ciascuno. Confronta due versioni della stessa interfaccia:

```java
interface DueContatori {
    void incA();
    void incB();
    long somma();
}

// Versione 1: un solo lock (this) per entrambi i contatori
class UnLock implements DueContatori {
    private long a, b;
    public synchronized void incA() { a++; }
    public synchronized void incB() { b++; }
    public synchronized long somma() { return a + b; }
}

// Versione 2: un lock per contatore
class DueLock implements DueContatori {
    private final Object la = new Object(), lb = new Object();
    private long a, b;
    // completa: incA usa la, incB usa lb, somma li prende entrambi
}
```

1. Scrivi un metodo `static double misura(DueContatori c)` che esegue il test e restituisce il tempo in millisecondi.
2. Esegui ogni misura 5 volte e riporta la media in una tabella. Verifica che `somma()` sia sempre 80 milioni.

| Versione | Tempo medio (ms) |
| --- | --- |
| Un solo lock | |
| Due lock | |

**Domande**:

1. Quale versione è più veloce? Di quanto? Spiega perché.
2. Quando **non** si possono usare lock separati? (Pensa a due campi legati da un invariante, come nell’esercizio 05.)
3. In `somma()` della versione 2 i due lock vengono presi uno dentro l’altro. Perché è importante prenderli sempre nello stesso ordine?

---

## Esercizio 15 – Pipeline a tre stadi

**Capitolo 2** · Codice · *Concetti: catena di produttori-consumatori, terminazione a cascata*

Una **pipeline** è una catena di stadi: ogni stadio riceve dati dal precedente, li elabora e li passa al successivo, come in una catena di montaggio. Gli stadi lavorano **contemporaneamente** su dati diversi.

```
[generatore] ──canale 1──> [quadratore] ──canale 2──> [stampante]
   1, 2, 3…                   1, 4, 9…                 stampa e somma
```

1. Realizza una classe `Canale`, buffer limitato di capacità 3 con i metodi `invia(long)` e `ricevi()`.
2. Realizza i tre stadi come thread:
   - **generatore**: invia i numeri da 1 a 10, aspettando 30 ms prima di ciascuno (simula una lettura lenta);
   - **quadratore**: riceve un numero, aspetta 50 ms (calcolo lento) e invia il quadrato;
   - **stampante**: riceve i quadrati, li stampa e ne calcola la somma.
3. Per terminare, il generatore invia un valore speciale `FINE = -1`; ogni stadio lo **inoltra** al successivo e poi termina.

```java
static final long FINE = -1;

Thread quadratore = new Thread(() -> {
    try {
        while (true) {
            long x = c1.ricevi();
            if (x == FINE) { c2.invia(FINE); break; }   // inoltra la fine e termina
            Thread.sleep(50);
            c2.invia(x * x);
        }
    } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
});
```

4. Misura il tempo totale e confrontalo con una versione sequenziale (stesse pause, un solo thread).

Output atteso:

```
1
4
9
...
100
Somma dei quadrati: 385
Pipeline: 520 ms circa — Sequenziale: 800 ms circa
```

**Domande**:

1. Perché la pipeline impiega circa 0,5 s e non 0,8 s (10 × (30 + 50) ms)? Disegna un diagramma temporale dei tre stadi.
2. Che cosa succede se il quadratore è molto più lento del generatore? A che cosa serve la capacità limitata dei canali?
3. Come aggiungeresti un secondo quadratore in parallelo? Come cambia la terminazione?

---

## Esercizio 16 – Ponte a senso unico alternato

**Capitolo 2** · Codice · *Concetti: condizioni composte, equità, starvation*

Su un ponte stretto le auto possono passare **in più di una alla volta**, ma solo **nella stessa direzione**: non devono mai esserci sul ponte auto in direzioni opposte.

1. Realizza un monitor `Ponte`:

   ```java
   class Ponte {
       private int sulPonte = 0;       // auto attualmente sul ponte
       private int direzione = -1;     // direzione corrente (0 = nord, 1 = sud), -1 = ponte vuoto

       synchronized void entra(int dir, String nome) throws InterruptedException {
           // aspetta finché il ponte è occupato da auto nell'altra direzione
       }
       synchronized void esci(int dir, String nome) {
           // se il ponte si svuota, sveglia chi aspetta
       }
   }
   ```

2. Simula 20 auto (10 per direzione) che arrivano in momenti casuali e attraversano in 200–400 ms.
3. Verifica con un controllo nel codice che non ci siano mai auto in direzioni opposte sul ponte.

**Il problema dell’equità.** Con la versione semplice, se dal nord arrivano auto in continuazione, il ponte non si svuota mai e le auto da sud aspettano per sempre: è la **starvation**.

4. Modifica il monitor in modo che, quando ci sono auto in attesa dall’altra parte, al massimo **3 auto di fila** possano entrare nella stessa direzione; poi il ponte passa all’altra direzione. Ti servono nuovi campi, per esempio:

   ```java
   private final int[] inAttesa = new int[2];   // auto in attesa per direzione
   private int diFila = 0;                       // auto entrate di fila nella direzione corrente
   private static final int MAX_DI_FILA = 3;
   ```

Output possibile:

```
Nord-3 entra (sul ponte: 1, direzione nord)
Nord-7 entra (sul ponte: 2, direzione nord)
Nord-1 entra (sul ponte: 3, direzione nord)
Nord-3 esce
...
Sud-2 entra (sul ponte: 1, direzione sud)
...
Nessuna collisione ✔
```

**Domande**:

1. Descrivi una sequenza di arrivi che, nella versione semplice, causa starvation.
2. La tua soluzione è ancora corretta se da una delle due parti non arriva nessuno? (Le auto non devono aspettare inutilmente.)
3. Questo problema assomiglia al problema dei **lettori-scrittori** del modulo 11: in che cosa?

---

## Progetto di fine modulo: la pizzeria

Il progetto mette insieme tutti gli argomenti del modulo. È pensato per essere svolto in gruppo e valutato.

### Specifica

Una pizzeria riceve ordini dai clienti e li prepara con più pizzaioli e un forno di capienza limitata.

1. **Clienti** (10 thread): ogni cliente arriva in un momento casuale, ordina da 1 a 3 pizze e **aspetta** che il suo ordine sia completo; poi stampa il tempo di attesa e se ne va.
2. **Banco ordini**: un buffer limitato (capacità 5) in cui i clienti depositano gli ordini. Se è pieno, il cliente aspetta.
3. **Pizzaioli** (3 thread): prelevano un ordine dal banco, preparano ogni pizza (200–400 ms), poi la infornano.
4. **Forno**: contiene al massimo 4 pizze contemporaneamente; una pizza cuoce 500 ms. Se il forno è pieno, il pizzaiolo aspetta.
5. Quando tutte le pizze di un ordine sono cotte, il **cliente** che lo aspetta viene svegliato.
6. A fine giornata (tutti i clienti serviti) i pizzaioli terminano in modo ordinato e il programma stampa: pizze sfornate, tempo medio di attesa dei clienti, massimo di pizze contemporanee nel forno (deve essere ≤ 4).

```
[Cliente] ──ordine──> [Banco ordini: max 5] ──> [Pizzaiolo] ──pizza──> [Forno: max 4]
    ▲                                                                       │
    └────────────────── ordine completo: il cliente viene svegliato <──────┘
```

### Classi suggerite

| Classe | Ruolo | Strumenti |
| --- | --- | --- |
| `Ordine` | Numero di pizze, pizze pronte, metodo per attenderne il completamento | monitor: `synchronized`, `wait()`, `notifyAll()` |
| `BancoOrdini` | Buffer limitato di ordini | monitor produttore-consumatore |
| `Forno` | Posti liberi, `inforna()` / `sforna()` | monitor come il parcheggio (esempio 14) |
| `Cliente`, `Pizzaiolo` | Thread | `Runnable`, `join()`, terminazione con pillola avvelenata o `interrupt()` |
| `Statistiche` | Contatori condivisi | metodi `synchronized` |

Un possibile punto di partenza per la classe `Ordine`:

```java
class Ordine {
    private final int numero;
    private final int pizze;
    private int pronte = 0;

    Ordine(int numero, int pizze) { this.numero = numero; this.pizze = pizze; }

    /** Chiamato dal pizzaiolo quando una pizza dell'ordine è cotta. */
    synchronized void pizzaPronta() {
        // ...
    }

    /** Chiamato dal cliente: aspetta che tutte le pizze siano pronte. */
    synchronized void attendiCompletamento() throws InterruptedException {
        // ...
    }
}
```

### Fasi consigliate

1. Disegna il diagramma dei thread e delle risorse condivise; per ogni dato condiviso indica il lock che lo protegge.
2. Realizza e prova `BancoOrdini` con un solo cliente e un solo pizzaiolo.
3. Aggiungi `Forno` e verifica il limite di 4 pizze con un contatore del massimo.
4. Aggiungi l’attesa del cliente sul proprio `Ordine`.
5. Aggiungi la terminazione ordinata e le statistiche.
6. Esegui il programma almeno 20 volte: deve terminare sempre, con statistiche coerenti.

### Estensioni

- Un **cameriere** (thread) che porta le pizze cotte ai clienti, invece di svegliarli direttamente.
- Clienti con **pazienza limitata**: se l’attesa supera un certo tempo se ne vanno (`wait(ms)`).
- Confronto dei tempi di attesa con 2, 3 e 5 pizzaioli e con forni di capienza diversa.

### Criteri di valutazione

| Criterio | Peso |
| --- | --- |
| Correttezza: nessuna race condition, il programma termina sempre | 35% |
| Uso corretto di `synchronized`, `wait()` in `while`, `notifyAll()` | 25% |
| Progettazione delle classi monitor e incapsulamento | 20% |
| Leggibilità, nomi, commenti e log | 10% |
| Relazione con diagramma e analisi dei risultati | 10% |

---

[← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)
