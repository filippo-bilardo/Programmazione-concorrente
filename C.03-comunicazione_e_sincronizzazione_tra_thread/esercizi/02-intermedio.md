# Modulo 10 – Esercizi di livello intermedio ★★

> [← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)

Esercizi in cui bisogna riconoscere gli errori di sincronizzazione e progettare piccole classi monitor. Ognuno richiede da 40 a 90 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 04 | [Trova l’errore: lock sbagliati](#esercizio-04--trova-lerrore-lock-sbagliati) | 1 | Teoria |
| 05 | [Statistiche dei sensori](#esercizio-05--statistiche-dei-sensori) | 1 | Codice |
| 06 | [Lista condivisa](#esercizio-06--lista-condivisa) | 1 | Codice |
| 11 | [Trova l’errore: `wait` e `notify`](#esercizio-11--trova-lerrore-wait-e-notify) | 2 | Teoria |
| 12 | [Produttore-consumatore verificato](#esercizio-12--produttore-consumatore-verificato) | 2 | Codice |
| 13 | [Semaforo fatto a mano](#esercizio-13--semaforo-fatto-a-mano) | 2 | Codice |
| 14 | [Barriera fatta a mano](#esercizio-14--barriera-fatta-a-mano) | 2 | Codice |


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 04 – Trova l’errore: lock sbagliati

**Capitolo 1** · Teoria · *Concetti: quale lock si usa, visibilità, incapsulamento, operazioni composte*

Ciascuna classe cerca di essere thread-safe, ma contiene un errore. Per ogni frammento:

1. descrivi uno **scenario concreto** (due thread, una sequenza di operazioni) in cui il risultato è sbagliato;
2. spiega la **causa**;
3. scrivi la **correzione**.

```java
// A
class Contatore {
    private int n;
    public void incrementa() { synchronized (new Object()) { n++; } }
}

// B
class Contatore {
    private int n;
    public synchronized void incrementa() { n++; }
    public int valore() { return n; }
}

// C
class Registro {
    public List<String> voci = new ArrayList<>();
    public synchronized void aggiungi(String v) { voci.add(v); }
}

// D
class Magazzino {
    private int pezzi = 10;
    public synchronized int pezzi() { return pezzi; }
    public synchronized void togli(int n) { pezzi -= n; }
}
// uso da parte di più thread:
if (m.pezzi() >= 3) m.togli(3);

// E
class Coda {
    private Object lock = new Object();
    private List<Integer> dati = new ArrayList<>();
    public void svuota()       { synchronized (lock) { dati.clear(); lock = new Object(); } }
    public void aggiungi(int x) { synchronized (lock) { dati.add(x); } }
}
```

<details>
<summary>Suggerimenti</summary>

- Chiediti sempre: *i due thread prendono lo **stesso** lock?*
- Un dato protetto in scrittura ma non in lettura è davvero protetto?
- Un campo `public` può essere modificato da chiunque, senza lock.
- Due metodi `synchronized` chiamati uno dopo l’altro **non** formano un’operazione atomica.

</details>

---

## Esercizio 05 – Statistiche dei sensori

**Capitolo 1** · Codice · *Concetti: più campi legati da un invariante, stesso lock, lettura coerente*

Cinque sensori di temperatura (thread) registrano ciascuno 2.000 misure casuali tra 15,0 °C e 35,0 °C, una ogni millisecondo circa. Le misure finiscono in un oggetto `StatTemperature` che tiene:

- numero di misure;
- somma delle temperature (per calcolare la media);
- minimo e massimo.

Un sesto thread, il **display**, ogni 200 ms stampa un riepilogo (misure, media, minimo, massimo). Il riepilogo deve essere **coerente**: tutti i valori devono riferirsi allo stesso istante (non deve mai succedere, per esempio, che la media sia calcolata con una somma aggiornata e un conteggio vecchio).

```java
record Riepilogo(long misure, double media, double min, double max) { }

class StatTemperature {
    private long misure = 0;
    private double somma = 0;
    private double min = Double.POSITIVE_INFINITY;
    private double max = Double.NEGATIVE_INFINITY;

    void registra(double t) {
        // aggiorna i quattro campi
    }

    /** Restituisce una "fotografia" immutabile dello stato attuale. */
    Riepilogo riepilogo() {
        // ...
    }
}
```

Output possibile:

```
misure=  1830  media=25,03  min=15,01  max=34,99
misure=  4105  media=24,98  min=15,00  max=35,00
...
FINALE: misure=10000  media=25,01  min=15,00  max=35,00
```

Alla fine verifica che le misure siano esattamente 10.000.

**Domande**:

1. Perché `riepilogo()` restituisce un `record` invece di avere quattro getter separati?
2. Il display può stampare il riepilogo *dentro* il metodo `synchronized`? Conviene?
3. Il display è un ciclo infinito: come lo fermi quando i sensori hanno finito?

---

## Esercizio 06 – Lista condivisa

**Capitolo 1** · Codice · *Concetti: collezioni non thread-safe, `synchronizedList`, operazioni composte*

Le collezioni di `java.util` (`ArrayList`, `HashMap`…) **non** sono thread-safe.

**Parte 1.** Quattro thread aggiungono 50.000 numeri ciascuno alla stessa `ArrayList`. Stampa la dimensione finale (attesa: 200.000). Esegui più volte: che cosa succede? Annota anche le eccezioni (`ArrayIndexOutOfBoundsException`) che compaiono.

**Parte 2.** Correggi in due modi diversi e verifica che la dimensione sia sempre 200.000:

```java
// modo 1: lock esplicito sulla lista
synchronized (lista) { lista.add(k); }

// modo 2: lista sincronizzata
List<Integer> lista = Collections.synchronizedList(new ArrayList<>());
```

**Parte 3 – aggiungi se manca.** Quattro thread aggiungono a una lista della spesa sincronizzata gli stessi 5 prodotti (`pane`, `latte`, `uova`, `mele`, `pasta`), ma **ogni prodotto deve comparire una sola volta**:

```java
List<String> spesa = Collections.synchronizedList(new ArrayList<>());

// SBAGLIATO: perché?
if (!spesa.contains(prodotto)) spesa.add(prodotto);
```

Mostra che la versione sbagliata a volte produce duplicati, poi correggila.

**Domande**:

1. Se `synchronizedList` rende thread-safe ogni metodo, perché la parte 3 sbaglia?
2. Su quale oggetto va fatto il blocco `synchronized` per rendere atomico “controlla e aggiungi”? Perché proprio quello?

---

## Esercizio 11 – Trova l’errore: `wait` e `notify`

**Capitolo 2** · Teoria · *Concetti: le tre regole d’oro di `wait`/`notify`*

Per ciascun frammento spiega **che cosa succede** a tempo di esecuzione (eccezione, blocco per sempre, dato perso…), indica quale regola è violata e scrivi la **versione corretta**.

```java
// A – un consumatore aspetta che ci sia un dato
public void preleva() throws InterruptedException {
    while (vuoto) wait();
    vuoto = true;
}

// B – una casella che contiene un solo valore
public synchronized void deposita(int x) {
    valore = x;
    pronto = true;
    notify();
}
public synchronized int ricevi() throws InterruptedException {
    if (!pronto) wait();
    pronto = false;
    return valore;
}

// C – i thread aspettano il via
private final Object lock = new Object();
private boolean via = false;
public void attendi() throws InterruptedException {
    synchronized (lock) { while (!via) lock.wait(); }
}
public synchronized void daiIlVia() {
    via = true;
    notifyAll();
}

// D – un consumatore aspetta che arrivino dati
public synchronized void aspettaDati() throws InterruptedException {
    while (dati.isEmpty()) {
        Thread.sleep(100);
    }
}
```

Promemoria delle regole:

1. `wait()`/`notify()` solo possedendo il lock **dello stesso oggetto**.
2. La condizione si controlla sempre in un `while`.
3. Dopo ogni cambiamento dello stato si chiama `notifyAll()`.

---

## Esercizio 12 – Produttore-consumatore verificato

**Capitolo 2** · Codice · *Concetti: buffer limitato, verifica della correttezza, terminazione*

Scrivi una classe `CodaLimitata` di interi con capacità 10 (con un buffer circolare, come nel codice sotto, oppure con una `ArrayDeque` come nell’esempio 11) e i metodi `put(int)` (bloccante se piena) e `take()` (bloccante se vuota), come il buffer dell’[esempio 11](../esempi/11-produttore_consumatore.java).

```java
class CodaLimitata {
    private final int[] buffer;
    private int testa = 0, coda = 0, quanti = 0;     // buffer circolare

    CodaLimitata(int capacita) { buffer = new int[capacita]; }

    synchronized void put(int x) throws InterruptedException {
        // aspetta finché è piena, inserisci in buffer[coda], avanza coda, notifica
    }
    synchronized int take() throws InterruptedException {
        // aspetta finché è vuota, preleva buffer[testa], avanza testa, notifica
    }
}
```

Poi organizza il test:

- **tre produttori**: ciascuno inserisce i numeri da 1 a 10.000;
- **tre consumatori**: prelevano numeri e tengono in variabili locali quanti ne hanno presi e la loro somma;
- quando i produttori hanno finito, il `main` inserisce **una pillola avvelenata** (per esempio `-1`) per ogni consumatore.

Alla fine il programma verifica e stampa:

```
Prodotti: 30000 numeri, somma 150015000
Consumati: 30000 numeri, somma 150015000
✔ Nessun numero perso o duplicato
```

**Domande**:

1. Calcola a mano la somma attesa (suggerimento: 1 + 2 + … + n = n(n+1)/2).
2. Perché la verifica di quantità **e** somma è più affidabile della sola quantità?
3. Perché la pillola va inserita dopo il `join()` dei produttori e non prima?

---

## Esercizio 13 – Semaforo fatto a mano

**Capitolo 2** · Codice · *Concetti: semaforo contatore, monitor*

Un **semaforo contatore** gestisce N permessi: `acquire()` prende un permesso (aspettando se non ce ne sono), `release()` lo restituisce. È lo stesso strumento dei semafori di FreeRTOS e di `java.util.concurrent.Semaphore`, che userai nel [modulo 11](../../C.04-sincronizzazione_avanzata_in_java/04-semafori.md).

1. Realizza la classe:

   ```java
   class SemaforoContatore {
       private int permessi;

       SemaforoContatore(int permessi) { this.permessi = permessi; }

       synchronized void acquire() throws InterruptedException {
           // aspetta finché non ci sono permessi, poi prendine uno
       }
       synchronized void release() {
           // restituisci un permesso e sveglia chi aspetta
       }
   }
   ```

2. Usala per simulare un laboratorio con **3 PC** e **10 studenti**: ogni studente (thread) entra, lavora per un tempo casuale tra 200 e 600 ms ed esce.
3. Tieni un contatore protetto delle presenze e del **massimo** di studenti contemporanei, che non deve mai superare 3.

Output possibile:

```
Studente 1 entra   (dentro: 1)
Studente 4 entra   (dentro: 2)
Studente 7 entra   (dentro: 3)
Studente 4 esce
Studente 2 entra   (dentro: 3)
...
Massimo contemporaneo: 3 ✔
```

**Domande**:

1. Che cosa succede se uno studente chiama `release()` senza aver chiamato `acquire()`? Come potresti impedirlo?
2. Usa `try`/`finally` per garantire il `release()` anche se il lavoro lancia un’eccezione. Perché è importante?
3. Un semaforo con un solo permesso a che cosa equivale?

---

## Esercizio 14 – Barriera fatta a mano

**Capitolo 2** · Codice · *Concetti: barriera, riutilizzo, numero di generazione*

Quattro thread eseguono un calcolo in **tre fasi**. Nessun thread può iniziare la fase successiva finché **tutti** non hanno finito quella corrente (come i giocatori che aspettano tutti prima del turno successivo).

```
fase 1:  T1 ███████|          T2 ███|            T3 █████|      T4 ██|
                   ↓ tutti arrivati: si riparte
fase 2:  T1 ██|      T2 ██████|  ...
```

1. Realizza una classe `Barriera` con un metodo `attendi()`: chi arriva aspetta; l’ultimo che arriva sveglia tutti.
2. La barriera deve essere **riutilizzabile** per le tre fasi.

```java
class Barriera {
    private final int partecipanti;
    private int arrivati = 0;
    private int generazione = 0;      // aumenta ogni volta che la barriera si apre

    Barriera(int partecipanti) { this.partecipanti = partecipanti; }

    synchronized void attendi() throws InterruptedException {
        int miaGenerazione = generazione;
        arrivati++;
        if (arrivati == partecipanti) {
            // sono l'ultimo: azzera arrivati, passa alla generazione successiva, sveglia tutti
        } else {
            // aspetta finché la generazione non cambia
        }
    }
}
```

Output possibile:

```
T3 ha finito la fase 1
T1 ha finito la fase 1
T4 ha finito la fase 1
T2 ha finito la fase 1
--- tutti hanno finito la fase 1 ---
T2 ha finito la fase 2
...
```

Nessuna riga “fase 2” deve comparire prima che tutti abbiano finito la fase 1.

**Domande**:

1. Perché non basta aspettare con `while (arrivati < partecipanti) wait();`? Che cosa succede quando l’ultimo thread azzera `arrivati` per la fase successiva?
2. A che cosa serve il numero di generazione?

---

[← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)
