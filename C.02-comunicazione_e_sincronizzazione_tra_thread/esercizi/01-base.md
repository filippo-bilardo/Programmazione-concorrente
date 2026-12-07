# Modulo 9 – Esercizi di livello base ★

> [Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)

Esercizi per vedere con i propri occhi una race condition, correggerla con `synchronized` e far attendere un thread con `wait()`/`notifyAll()`. Ognuno richiede da 20 a 45 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 01 | [Misurare la race condition](#esercizio-01--misurare-la-race-condition) | 1 | Sperimentazione |
| 02 | [Contapersone del museo](#esercizio-02--contapersone-del-museo) | 1 | Codice |
| 03 | [Biglietteria corretta](#esercizio-03--biglietteria-corretta) | 1 | Codice |
| 09 | [Pronti, partenza, via!](#esercizio-09--pronti-partenza-via) | 2 | Codice |
| 10 | [Ping, pong, pang](#esercizio-10--ping-pong-pang) | 2 | Codice |

**Come consegnare**: per gli esercizi di codice un file `NN-nome_esercizio.java` che si esegue con `java NN-nome_esercizio.java` (vedi [come eseguire gli esempi](../../C.01-i_thread_java/README.md#come-compilare-ed-eseguire-gli-esempi)). Esegui ogni programma **più volte**: un programma concorrente sbagliato può funzionare “per caso”.


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 01 – Misurare la race condition

**Capitolo 1** · Sperimentazione · *Concetti: race condition, lost update, non determinismo*

Parti dall’[esempio 01](../esempi/01-race_condition.java) e modificalo in modo che il numero di thread e il numero di incrementi si leggano dalla riga di comando:

```java
int nThread    = args.length > 0 ? Integer.parseInt(args[0]) : 2;
int incrementi = args.length > 1 ? Integer.parseInt(args[1]) : 1_000_000;
```

```bash
java 01-race_condition.java 4 100000
```

1. Esegui il programma per ogni combinazione della tabella, **tre volte** ciascuna, e annota gli incrementi persi (valore atteso − valore ottenuto).

   | Incrementi per thread | 2 thread | 4 thread | 8 thread |
   | --- | --- | --- | --- |
   | 1.000 | | | |
   | 100.000 | | | |
   | 1.000.000 | | | |

2. Rispondi alle domande:
   1. In quali casi non si perde nessun incremento? Significa che in quei casi il programma è corretto?
   2. Come cambiano le perdite all’aumentare dei thread e degli incrementi? Prova a spiegarlo.
   3. Le tre esecuzioni con gli stessi parametri danno lo stesso risultato? Perché?

<details>
<summary>Suggerimento</summary>

Avviare un thread richiede decine di microsecondi: in quel tempo un ciclo di 1.000 incrementi è già finito. Se i thread non lavorano *contemporaneamente*, l’errore non si manifesta… ma c’è.

</details>

---

## Esercizio 02 – Contapersone del museo

**Capitolo 1** · Codice · *Concetti: race condition, metodi `synchronized`, invarianti*

Un museo ha quattro tornelli. Ogni tornello è un thread che fa entrare e poi uscire **100.000 visitatori** (per ogni visitatore: un ingresso e un’uscita). Alla chiusura il museo deve risultare **vuoto**.

**Parte 1 – la versione sbagliata.** Usa un contatore `static int presenti` incrementato e decrementato direttamente dai tornelli. Esegui più volte: quante persone risultano “rimaste dentro”? Possono essere anche negative?

**Parte 2 – la versione corretta.** Scrivi una classe `Museo` thread-safe che, oltre al numero di presenti, tiene il **massimo di presenze contemporanee** registrato durante la giornata.

```java
class Museo {
    private int presenti = 0;
    private int massimo = 0;

    void entra() {
        // incrementa i presenti e aggiorna il massimo
    }
    void esce() {
        // decrementa i presenti
    }
    int presenti() { return presenti; }
    int massimo()  { return massimo; }
}
```

Il `main` crea il museo, avvia i quattro tornelli, li attende e stampa presenti e massimo.

Output atteso:

```
Versione non sincronizzata: presenti alla chiusura = 137    (cambia a ogni esecuzione)
Versione sincronizzata:     presenti alla chiusura = 0, massimo contemporaneo = 4
```

**Domande**:

1. Quali metodi devono essere `synchronized`? Anche quelli che leggono soltanto? Perché?
2. `presenti` e `massimo` devono essere protetti dallo stesso lock? Perché?
3. Il massimo contemporaneo può essere più di 4? Perché?

---

## Esercizio 03 – Biglietteria corretta

**Capitolo 1** · Codice · *Concetti: controlla-poi-agisci, sezione critica, lavoro lento fuori dal lock*

L’[esempio 02](../esempi/02-biglietteria.java) vende più biglietti dei posti disponibili, perché il controllo `posti > 0` e il decremento `posti--` non sono atomici.

1. Scrivi una classe `Biglietteria` con 10 posti e un metodo `vendi(String cassa)` che vende un biglietto **solo se** c’è un posto libero. Il controllo e il decremento devono stare nella **stessa** sezione critica.
2. Quattro casse (thread) provano a vendere 5 biglietti ciascuna, con una pausa casuale tra i tentativi.
3. Alla fine stampa i biglietti venduti (devono essere esattamente 10) e i posti rimasti (0).
4. **Bonus**: la stampa del biglietto è lenta (simulala con `Thread.sleep(50)`). Fai in modo che avvenga **fuori** dalla sezione critica, così le altre casse non restano bloccate durante la stampa.

```java
void vendi(String cassa) {
    int numero;                       // numero del biglietto venduto, 0 = esaurito
    synchronized (this) {
        // controlla e agisci: se c'è posto, assegna il numero e decrementa
    }
    if (numero > 0) {
        stampaBiglietto(cassa, numero);   // lento: fuori dal lock
    } else {
        System.out.println(cassa + ": esaurito");
    }
}
```

Output possibile:

```
cassa-2 → biglietto n. 1
cassa-1 → biglietto n. 2
...
cassa-4 → biglietto n. 10
cassa-3: esaurito
...
Venduti: 10, posti rimasti: 0
```

**Domande**:

1. Perché non basterebbe rendere `synchronized` separatamente un metodo `postiLiberi()` e un metodo `decrementa()`?
2. Perché è utile spostare la stampa fuori dal blocco `synchronized`? Che cosa rischieresti spostando fuori anche il controllo?

---

## Esercizio 09 – Pronti, partenza, via!

**Capitolo 2** · Codice · *Concetti: monitor con due condizioni, `wait()` in un `while`, `notifyAll()`*

Cinque corridori si riscaldano per un tempo casuale (300–1500 ms), poi si mettono sulla linea di partenza e **aspettano il via**. Lo starter (il `main`) **aspetta che tutti siano pronti**, poi dà il via: i corridori partono tutti insieme e stampano l’istante di partenza.

Ci sono quindi due attese sullo stesso monitor:

| Chi aspetta | Che cosa aspetta | Chi lo sveglia |
| --- | --- | --- |
| Lo starter | che i pronti siano 5 | l’ultimo corridore che si mette in posizione |
| I corridori | che sia stato dato il via | lo starter |

```java
class LineaDiPartenza {
    private final int partecipanti;
    private int pronti = 0;
    private boolean via = false;

    LineaDiPartenza(int partecipanti) { this.partecipanti = partecipanti; }

    /** Chiamato da ogni corridore: si dichiara pronto e aspetta il via. */
    synchronized void prontoEAttendiIlVia() throws InterruptedException {
        // incrementa pronti, sveglia chi aspetta, poi aspetta finché via è false
    }

    /** Chiamato dallo starter: aspetta tutti i corridori, poi dà il via. */
    synchronized void attendiTuttiEDaiIlVia() throws InterruptedException {
        // aspetta finché pronti < partecipanti, poi via = true e sveglia tutti
    }
}
```

Output possibile:

```
Bea è pronta
Ugo è pronto
...
Starter: tutti pronti. VIA!
Ugo parte a +0 ms
Bea parte a +1 ms
...
```

Gli istanti di partenza devono differire di pochi millisecondi.

**Domande**:

1. Perché qui serve `notifyAll()` e non basta `notify()`?
2. Che cosa succede se lo starter chiama `attendiTuttiEDaiIlVia()` quando i corridori sono già tutti pronti? E se la chiama prima che qualcuno sia pronto?

---

## Esercizio 10 – Ping, pong, pang

**Capitolo 2** · Codice · *Concetti: turni a rotazione, `notify()` e `notifyAll()`*

Estendi l’[esempio 12](../esempi/12-ping_pong.java) a **tre** thread che stampano a rotazione `ping`, `pong`, `pang`, 10 volte ciascuno:

```
ping
pong
pang
ping
pong
pang
...
```

Usa una classe `Rotazione` con una variabile `turno` (0, 1 o 2): ogni thread aspetta che sia il suo turno, esegue la propria azione e passa il turno al successivo con `turno = (turno + 1) % 3`.

```java
class Rotazione {
    private final int giocatori;
    private int turno = 0;

    Rotazione(int giocatori) { this.giocatori = giocatori; }

    synchronized void esegui(int mioTurno, Runnable azione) throws InterruptedException {
        // aspetta il proprio turno, esegui l'azione, passa il turno e notifica
    }
}
```

L’ordine deve essere corretto anche se i thread vengono avviati in ordine inverso (prima `pang`, poi `pong`, poi `ping`).

**Domande**:

1. Sostituisci `notifyAll()` con `notify()` ed esegui più volte. A volte il programma si blocca: spiega perché, descrivendo una sequenza di eventi che porta al blocco.
2. Con due soli giocatori (l’esempio 12) `notify()` funziona. Che cosa cambia con tre?
3. Generalizza la classe a N giocatori: che cosa devi modificare?

---

[Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)
