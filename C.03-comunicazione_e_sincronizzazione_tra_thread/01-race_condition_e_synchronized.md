# Capitolo 1 – Race condition e `synchronized`

*Quando più thread modificano gli stessi dati, anche un’istruzione innocua come `contatore++` può dare risultati sbagliati. Il capitolo spiega che cos’è una race condition, come proteggere le sezioni critiche con `synchronized` e il lock intrinseco degli oggetti, e come progettare classi thread-safe.*

> [← Modulo 9 – Il ciclo di vita dei thread](../C.02-ciclo_di_vita_dei_thread/README.md) · [Indice](README.md) · [Comunicazione tra thread →](02-comunicazione_tra_thread.md)

## Obiettivi

- Spiegare perché `contatore++` non è sicuro quando più thread lo eseguono.
- Riconoscere una **race condition** e una **sezione critica**, compreso lo schema *controlla-poi-agisci*.
- Proteggere i dati condivisi con metodi e blocchi `synchronized`.
- Capire che cos’è il **lock intrinseco** (monitor) di un oggetto, quale lock usa ciascuna forma di `synchronized` e che cosa significa rientranza.
- Progettare classi thread-safe: incapsulamento, invarianti, immutabilità.

---

## 1.1 Il problema: un contatore che perde colpi

Due thread incrementano un milione di volte ciascuno lo stesso contatore:

```java
static int contatore = 0;

Runnable incrementa = () -> {
    for (int i = 0; i < 1_000_000; i++) contatore++;
};
// avvio due thread con questo Runnable e li attendo con join()
System.out.println(contatore);       // atteso 2.000.000
```

Il risultato è quasi sempre **minore** di 2.000.000 e cambia a ogni esecuzione.

> 💻 **Esempio 01** – [`01-race_condition.java`](esempi/01-race_condition.java): ripete l’esperimento 5 volte e mostra quanti incrementi vanno persi.

## 1.2 Perché succede: lettura, modifica, scrittura

`contatore++` sembra un’unica istruzione, ma la CPU la esegue in **tre passi**:

1. **legge** il valore dalla memoria in un registro;
2. **somma** 1 nel registro;
3. **scrive** il nuovo valore in memoria.

Il sistema operativo può sospendere un thread tra un passo e l’altro, e su più core i due thread lavorano davvero nello stesso istante. Ecco una sequenza possibile:

| Passo | Thread A | Thread B | `contatore` in memoria |
| --- | --- | --- | --- |
| 1 | legge 41 |  | 41 |
| 2 |  | legge 41 | 41 |
| 3 | calcola 42 |  | 41 |
| 4 |  | calcola 42 | 41 |
| 5 | scrive 42 |  | 42 |
| 6 |  | scrive 42 | **42** (doveva essere 43) |

Due incrementi, un solo effetto: un aggiornamento è andato **perso** (*lost update*).

> **Race condition** (corsa critica): situazione in cui il risultato di un programma dipende dall’ordine, imprevedibile, in cui i thread accedono a un dato condiviso. Si verifica quando almeno un thread **scrive** un dato che altri thread leggono o scrivono, senza sincronizzazione.

Le race condition sono subdole perché **non sono deterministiche**: un programma può funzionare per mesi e poi sbagliare su una macchina più veloce o con più core.

## 1.3 Controlla-poi-agisci

Una seconda forma di race condition non riguarda una singola istruzione, ma una **decisione** basata su un dato che nel frattempo può cambiare:

```java
if (posti > 0) {         // 1) controlla
    stampaBiglietto();   //    ...intanto un'altra cassa vende l'ultimo posto
    posti--;             // 2) agisci su un'informazione ormai vecchia
}
```

Quattro casse vendono contemporaneamente: due casse vedono `posti == 1`, entrambe superano il controllo ed entrambe vendono. Risultato: posti negativi (*overbooking*). Lo stesso schema compare in “se il file non esiste, crealo”, “se il saldo basta, preleva”, “se la chiave non è nella mappa, inseriscila”.

> 💻 **Esempio 02** – [`02-biglietteria.java`](esempi/02-biglietteria.java): quattro casse vendono 12–13 biglietti per 10 posti. Una pausa allarga di proposito la finestra pericolosa per rendere l’errore visibile a ogni esecuzione.

## 1.4 Sezione critica e mutua esclusione

> **Sezione critica**: porzione di codice che accede a dati condivisi e che, per funzionare correttamente, deve essere eseguita da **un solo thread alla volta**.

> **Mutua esclusione**: garanzia che, quando un thread è dentro una sezione critica, nessun altro thread possa entrare in una sezione critica che protegge gli stessi dati.

Nel contatore la sezione critica è `contatore++`; nella biglietteria è l’intero blocco controllo + decremento. È lo stesso concetto del mutex di FreeRTOS visto nel [modulo A.06](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md): in Java lo strumento di base si chiama `synchronized`.

## 1.5 Il lock intrinseco e i metodi `synchronized`

Ogni oggetto Java possiede un **lock intrinseco** (detto anche *monitor lock*). Un solo thread alla volta può possederlo.

Un metodo dichiarato `synchronized`:

1. all’ingresso **acquisisce** il lock dell’oggetto su cui è chiamato (`this`); se è già posseduto da un altro thread, il chiamante resta in attesa (stato `BLOCKED`);
2. esegue il corpo del metodo;
3. all’uscita **rilascia** il lock, anche se esce con un’eccezione.

```java
class ContatoreSicuro {
    private int valore = 0;                  // private: accessibile solo dai metodi sotto

    public synchronized void incrementa() {
        valore++;                            // un thread alla volta
    }

    public synchronized int valore() {
        return valore;
    }
}
```

Due thread **non** possono eseguire contemporaneamente metodi `synchronized` sullo **stesso oggetto**. Possono invece farlo su oggetti diversi, perché ogni oggetto ha il proprio lock.

> 💻 **Esempio 03** – [`03-metodi_synchronized.java`](esempi/03-metodi_synchronized.java): quattro thread, 4 milioni di incrementi, risultato sempre esatto.

**Perché sincronizzare anche la lettura?** `synchronized` non garantisce solo la mutua esclusione ma anche la **visibilità**: quando un thread rilascia un lock, le sue scritture diventano visibili al prossimo thread che acquisisce lo **stesso** lock. Un metodo di lettura non sincronizzato potrebbe leggere un valore vecchio, rimasto nella cache di un core. Il tema è approfondito nel [modulo 11](../C.04-sincronizzazione_avanzata_in_java/README.md) (Java Memory Model).

## 1.6 Blocchi `synchronized`

Con un blocco si sceglie **quale** lock usare e si protegge solo il codice necessario:

```java
synchronized (oggettoLock) {
    // sezione critica: un thread alla volta per lo stesso oggettoLock
}
```

Un metodo `synchronized` equivale a un blocco `synchronized (this)` che racchiude tutto il corpo del metodo.

I blocchi servono a:

- **ridurre la sezione critica**: il codice che non tocca dati condivisi (calcoli locali, stampe, attese) resta fuori, così gli altri thread aspettano meno;
- **usare lock privati**: un oggetto `private final Object lock = new Object()` non è raggiungibile da codice esterno, che quindi non può prenderlo per errore;
- **usare lock diversi per dati indipendenti**: due contatori che non hanno relazioni tra loro possono avere due lock distinti, e i thread che aggiornano l’uno non ostacolano quelli che aggiornano l’altro.

```java
class Statistiche {
    private final Object lockVisite = new Object();
    private final Object lockDownload = new Object();
    private long visite, download;
    private String ultimoFile;

    void nuovaVisita() {
        synchronized (lockVisite) { visite++; }
    }

    void nuovoDownload(String file) {
        synchronized (lockDownload) {        // download e ultimoFile cambiano insieme:
            download++;                      // stesso lock per entrambi
            ultimoFile = file;
        }
    }
}
```

> 💻 **Esempio 04** – [`04-blocchi_synchronized.java`](esempi/04-blocchi_synchronized.java)

Regola d’oro: **ogni dato condiviso modificabile deve essere protetto sempre dallo stesso lock**, in *tutti* i punti in cui viene letto o scritto. Basta un solo accesso non protetto per riaprire la race condition.

## 1.7 Quale lock sto usando?

| Forma | Lock usato |
| --- | --- |
| `synchronized void metodo()` | L’oggetto `this` |
| `static synchronized void metodo()` | L’oggetto `Classe.class` (uno solo per tutta la classe) |
| `synchronized (x) { ... }` | L’oggetto `x` |

Errore classico: proteggere un campo **`static`** con un metodo `synchronized` **di istanza**. Se ogni thread usa un oggetto diverso, ogni thread prende un lock diverso e non c’è alcuna mutua esclusione:

```java
class Sportello {
    static int clienti = 0;                         // condiviso da tutti gli sportelli
    synchronized void servi() { clienti++; }        // SBAGLIATO: lock = this
    static synchronized void serviOk() { clienti++; }   // GIUSTO: lock = Sportello.class
}
```

> 💻 **Esempio 06** – [`06-static_synchronized.java`](esempi/06-static_synchronized.java)

Altri lock sbagliati da evitare:

- `synchronized (new Object())`: ogni thread crea un lock nuovo, quindi nessuno aspetta nessuno;
- lock su un campo che viene **riassegnato** (`lock = new Object()`): thread diversi possono trovare oggetti diversi;
- lock su `String` letterali o su `Integer`: sono oggetti condivisi dalla JVM e possono essere usati, a tua insaputa, anche da altro codice.

## 1.8 Rientranza

I lock intrinseci sono **rientranti**: un thread che possiede già il lock di un oggetto può entrare in altri metodi `synchronized` dello stesso oggetto senza bloccarsi da solo. La JVM tiene un contatore: il lock viene rilasciato quando il thread esce dall’ultimo blocco.

```java
synchronized void aggiungi(String nome) { nomi.add(nome); }

synchronized void aggiungiTutti(String... elenco) {
    for (String n : elenco) aggiungi(n);     // rientra nel lock che possiede già
}
```

Senza rientranza, `aggiungiTutti` resterebbe bloccata per sempre ad aspettare un lock che possiede lei stessa. `Thread.holdsLock(obj)` dice se il thread corrente possiede il lock di `obj`.

> 💻 **Esempio 05** – [`05-rientranza.java`](esempi/05-rientranza.java)

## 1.9 Progettare una classe thread-safe

Una classe è **thread-safe** se funziona correttamente anche quando i suoi metodi vengono chiamati contemporaneamente da più thread, senza che chi la usa debba aggiungere sincronizzazione. Le regole pratiche:

1. **Incapsula lo stato**: campi `private`, modificabili solo dai metodi della classe. Se un campo è pubblico, chiunque può modificarlo senza lock.
2. **Individua gli invarianti**: le condizioni che legano i campi (per esempio “saldo ≥ 0”, “minimo ≤ massimo”, “conteggio e somma aggiornati insieme”). I campi che compaiono nello stesso invariante vanno protetti dallo **stesso lock** e aggiornati nella **stessa** sezione critica.
3. **Rendi atomiche le operazioni composte**: il controllo e l’azione di un *controlla-poi-agisci* devono stare nello stesso blocco `synchronized`.
4. **Sezioni critiche brevi**: dentro il lock solo ciò che tocca lo stato condiviso; stampe, calcoli lunghi, attese di I/O fuori.
5. **Non far uscire riferimenti** a oggetti interni modificabili (restituisci copie o oggetti immutabili).

```java
class Conto {
    private long saldo;

    synchronized void versa(long importo) { saldo += importo; }

    /** Controllo e prelievo nella stessa sezione critica. */
    synchronized boolean preleva(long importo) {
        if (saldo < importo) return false;
        saldo -= importo;
        return true;
    }

    synchronized long saldo() { return saldo; }
}
```

> 💻 **Esempio 07** – [`07-conto_bancario.java`](esempi/07-conto_bancario.java): cinque titolari fanno 500.000 operazioni sullo stesso conto; alla fine il saldo coincide con quello atteso e non è mai sceso sotto zero.

**Attenzione alle classi della libreria standard.** `ArrayList`, `HashMap`, `StringBuilder` e la maggior parte delle collezioni **non** sono thread-safe: usate da più thread perdono elementi o lanciano eccezioni. Si proteggono con `synchronized`, con `Collections.synchronizedList(...)` oppure si usano le collezioni concorrenti del [modulo 12](../C.05-java_util_concurrent/README.md).

## 1.10 Immutabilità: niente da sincronizzare

Il modo più semplice per evitare le race condition è **non avere dati modificabili condivisi**. Un oggetto **immutabile** non cambia dopo la costruzione, quindi può essere letto da quanti thread si vuole senza alcun lock. Per “modificarlo” se ne crea uno nuovo, come fa `String`.

```java
final class Posizione {                      // final: niente sottoclassi modificabili
    private final int x, y;                  // campi private final
    Posizione(int x, int y) { this.x = x; this.y = y; }
    Posizione sposta(int dx, int dy) { return new Posizione(x + dx, y + dy); }   // nuovo oggetto
}

record Punto3D(int x, int y, int z) { }      // i record sono immutabili per costruzione
```

> 💻 **Esempio 08** – [`08-oggetto_immutabile.java`](esempi/08-oggetto_immutabile.java)

Strategie per avere dati thread-safe, dalla più semplice:

1. **non condividere**: variabili locali, una cella dell’array per thread (come nella somma parallela del [modulo 9](../C.02-ciclo_di_vita_dei_thread/esempi/01-join.java));
2. **condividere solo dati immutabili**;
3. **condividere dati modificabili protetti da un lock** (`synchronized`).

## 1.11 Il costo della sincronizzazione

- **Prestazioni**: acquisire un lock costa poco se è libero, molto di più se è conteso; i thread in attesa non lavorano.
- **Perdita di parallelismo**: dentro una sezione critica lavora un thread alla volta. Se il programma passa quasi tutto il tempo in sezioni critiche, più thread non servono.
- **Deadlock**: se un thread tiene un lock e ne aspetta un altro tenuto da un secondo thread, che a sua volta aspetta il primo, entrambi restano bloccati per sempre. È il primo argomento del [modulo 11](../C.04-sincronizzazione_avanzata_in_java/README.md).

Per questo si sincronizza **tutto ciò che serve, ma solo ciò che serve**, con sezioni critiche brevi.

---

## Best practice

- Prima di scrivere codice concorrente elenca i dati condivisi e, per ciascuno, il lock che lo protegge. Scrivilo in un commento.
- Incapsula lo stato condiviso in una classe con campi `private` e metodi `synchronized`.
- Proteggi letture **e** scritture con lo stesso lock.
- Usa oggetti lock `private final`.
- Tieni le sezioni critiche brevi e senza attese (niente `sleep`, I/O lento o chiamate a codice sconosciuto dentro il lock).
- Preferisci, quando possibile, dati locali o immutabili.

## Errori frequenti

- Pensare che un’istruzione su una riga (`x++`, `x += 5`, `lista.add(e)`) sia atomica.
- Sincronizzare le scritture ma non le letture.
- Proteggere lo stesso dato con lock diversi in punti diversi del codice.
- Usare un metodo `synchronized` di istanza per proteggere un campo `static`.
- Mettere il controllo e l’azione in due metodi `synchronized` separati: ciascuno è atomico, ma la sequenza no.

  ```java
  if (conto.saldo() >= 100) conto.preleva(100);   // SBAGLIATO: tra le due chiamate il saldo può cambiare
  conto.prelevaSePossibile(100);                  // GIUSTO: un solo metodo synchronized
  ```
- Credere che un test superato dimostri l’assenza di race condition.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 01 | [Misurare la race condition](esercizi/01-base.md#esercizio-01--misurare-la-race-condition) | ★ base |
| 02 | [Contapersone del museo](esercizi/01-base.md#esercizio-02--contapersone-del-museo) | ★ base |
| 03 | [Biglietteria corretta](esercizi/01-base.md#esercizio-03--biglietteria-corretta) | ★ base |
| 04 | [Trova l’errore: lock sbagliati](esercizi/02-intermedio.md#esercizio-04--trova-lerrore-lock-sbagliati) | ★★ intermedio |
| 05 | [Statistiche dei sensori](esercizi/02-intermedio.md#esercizio-05--statistiche-dei-sensori) | ★★ intermedio |
| 06 | [Lista condivisa](esercizi/02-intermedio.md#esercizio-06--lista-condivisa) | ★★ intermedio |
| 07 | [Trasferimenti tra conti](esercizi/03-avanzato.md#esercizio-07--trasferimenti-tra-conti) | ★★★ avanzato |
| 08 | [Granularità dei lock](esercizi/03-avanzato.md#esercizio-08--granularità-dei-lock) | ★★★ avanzato |

---

## Domande di verifica

1. Perché `contatore++` eseguito da due thread può perdere incrementi?
2. Che cos’è una sezione critica? Che cosa garantisce la mutua esclusione?
3. Quale lock acquisisce un metodo `synchronized`? E un metodo `static synchronized`?
4. Due thread chiamano lo stesso metodo `synchronized` su due oggetti diversi: si escludono a vicenda?
5. Perché anche i metodi che leggono un dato condiviso dovrebbero essere `synchronized`?
6. Che cosa significa che i lock intrinseci sono rientranti?
7. Che cos’è lo schema *controlla-poi-agisci* e come si rende sicuro?
8. Perché gli oggetti immutabili non hanno bisogno di sincronizzazione?

<details>
<summary>Risposte</summary>

1. Perché `++` è composto da lettura, somma e scrittura: se i passi dei due thread si intrecciano, entrambi leggono lo stesso valore e uno dei due incrementi viene sovrascritto.
2. È una porzione di codice che accede a dati condivisi e deve essere eseguita da un thread alla volta. La mutua esclusione garantisce che, se un thread è nella sezione critica, nessun altro entri in una sezione critica protetta dallo stesso lock.
3. Il metodo di istanza acquisisce il lock di `this`; il metodo statico quello dell’oggetto `Classe.class`.
4. No: ogni oggetto ha il proprio lock, quindi i due thread possono eseguire il metodo contemporaneamente.
5. Per la visibilità: solo acquisendo lo stesso lock usato da chi scrive si ha la garanzia di vedere il valore aggiornato e non una copia vecchia; inoltre la lettura di più campi correlati deve essere coerente.
6. Un thread che possiede già un lock può acquisirlo di nuovo (per esempio chiamando un altro metodo `synchronized` dello stesso oggetto) senza bloccarsi.
7. È una sequenza “controlla una condizione, poi agisci di conseguenza” (es. `if (posti > 0) posti--`). Diventa sicura mettendo controllo e azione nella stessa sezione critica, cioè nello stesso metodo o blocco `synchronized`.
8. Perché il loro stato non cambia mai dopo la costruzione: non esistono scritture concorrenti, quindi non possono esserci race condition.

</details>

---

[← Modulo 9 – Il ciclo di vita dei thread](../C.02-ciclo_di_vita_dei_thread/README.md) · [Indice](README.md) · [Comunicazione tra thread →](02-comunicazione_tra_thread.md)
