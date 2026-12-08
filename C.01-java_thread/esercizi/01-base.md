# Modulo 8 – Esercizi di livello base ★

> [Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)

Esercizi per prendere confidenza con i thread: crearli, avviarli, attenderli e osservare che l’ordine di esecuzione non è prevedibile. Ognuno richiede da 15 a 40 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 01 | [Processo o thread?](#esercizio-01--processo-o-thread) | 1 | Teoria |
| 02 | [Cinque download](#esercizio-02--cinque-download) | 1 | Codice |
| 03 | [Elenco dei thread](#esercizio-03--elenco-dei-thread) | 1 | Codice |
| 07 | [Saluti](#esercizio-07--saluti) | 2 | Codice |
| 08 | [Un sensore è già un dispositivo](#esercizio-08--un-sensore-è-già-un-dispositivo) | 2 | Codice |
| 09 | [Conto alla rovescia](#esercizio-09--conto-alla-rovescia) | 3 | Codice |
| 10 | [Trova l’errore](#esercizio-10--trova-lerrore) | 3 | Teoria |

**Come consegnare**: per gli esercizi di codice un file `NN-nome_esercizio.java` che si esegue con `java NN-nome_esercizio.java` (vedi [come eseguire gli esempi](../README.md#come-compilare-ed-eseguire-gli-esempi)); per quelli di teoria un breve testo con le risposte motivate.


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 01 – Processo o thread?

**Capitolo 1** · Teoria · *Concetti: memoria condivisa, isolamento, costo di creazione*

Un programma che deve fare più cose insieme può usare **più processi** (ognuno con la propria memoria, isolati tra loro) oppure **più thread** dello stesso processo (memoria condivisa, comunicazione semplice, creazione meno costosa). Per ciascuno dei casi seguenti scegli la soluzione più adatta e **motiva** la scelta con almeno uno dei criteri della tabella.

| Caso | Situazione |
| --- | --- |
| a | Un browser con molte schede aperte, alcune su siti sconosciuti |
| b | Un editor di testo che salva automaticamente il documento ogni minuto mentre l’utente scrive |
| c | Un server web che risponde contemporaneamente a centinaia di client |
| d | Un compilatore che, finita la compilazione, deve lanciare il linker (un altro programma) |
| e | Un videogioco che calcola fisica, audio e grafica 60 volte al secondo |

| Criterio | Fa preferire i processi se… | Fa preferire i thread se… |
| --- | --- | --- |
| Isolamento | un errore in un’attività non deve bloccare le altre | le attività sono parti dello stesso programma |
| Dati | le attività non condividono dati | le attività lavorano sugli stessi dati in memoria |
| Costo | le attività sono poche e durano a lungo | le attività sono molte o si scambiano dati spesso |
| Programma | bisogna eseguire un programma diverso | si esegue codice dello stesso programma |

**Da consegnare**: una tabella con caso, scelta (processi/thread) e motivazione.

---

## Esercizio 02 – Cinque download

**Capitolo 1** · Codice · *Concetti: esecuzione sequenziale e concorrente, misura del tempo*

Riprendi l’[esempio 01](../esempi/01-sequenziale_vs_concorrente.java). Questa volta i file da scaricare sono cinque:

| File | Durata simulata |
| --- | --- |
| `foto.jpg` | 800 ms |
| `video.mp4` | 1200 ms |
| `testo.pdf` | 500 ms |
| `musica.mp3` | 2000 ms |
| `archivio.zip` | 1500 ms |

1. **Prima di scrivere il codice** prevedi, su carta, il tempo totale della versione sequenziale e di quella concorrente.
2. Scrivi il programma: prima scarica i cinque file uno dopo l’altro, poi con un thread per file.
3. Misura i due tempi con `System.currentTimeMillis()` e confrontali con le tue previsioni.

Codice di partenza:

```java
class CinqueDownload {

    /** Simula il download di un file che dura ms millisecondi. */
    static void scarica(String file, int ms) {
        System.out.println("Inizio " + file);
        try {
            Thread.sleep(ms);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
        System.out.println("Fine   " + file);
    }

    public static void main(String[] args) throws InterruptedException {
        String[] file = {"foto.jpg", "video.mp4", "testo.pdf", "musica.mp3", "archivio.zip"};
        int[] durata  = {800, 1200, 500, 2000, 1500};

        // 1) versione sequenziale: misura il tempo
        // 2) versione concorrente: crea un thread per file, avviali tutti,
        //    poi attendili tutti con join() e misura il tempo
    }
}
```

Output atteso (i tempi possono variare di qualche millisecondo):

```
Sequenziale: 6000 ms circa
Concorrente: 2000 ms circa
```

<details>
<summary>Suggerimenti</summary>

- Il tempo sequenziale è la **somma** delle durate, quello concorrente è la durata **più lunga**.
- Avvia *tutti* i thread in un primo ciclo e chiama `join()` in un secondo ciclo: se fai `start()` e `join()` nello stesso ciclo i download tornano sequenziali.
- Per usare `i` dentro una lambda copiala in una variabile `final`: `final int k = i;`.

</details>

**Domanda**: perché la versione concorrente è più veloce anche se il computer avesse un solo core?

---

## Esercizio 03 – Elenco dei thread

**Capitolo 1** · Codice · *Concetti: nomi dei thread, stati, thread daemon, thread della JVM*

Anche il più semplice programma Java contiene più thread. Scrivi un programma che:

1. crea tre thread chiamati `pigro-1`, `pigro-2` e `pigro-3`, ciascuno dei quali dorme 2 secondi;
2. li avvia e attende 100 ms, così sono sicuramente partiti;
3. stampa **tutti** i thread della JVM con nome, stato e flag daemon;
4. attende la fine dei tre thread.

Per ottenere l’elenco dei thread si usa `Thread.getAllStackTraces()`, che restituisce una mappa le cui chiavi sono i thread vivi:

```java
for (Thread t : Thread.getAllStackTraces().keySet()) {
    System.out.printf("%-25s %-15s daemon=%b%n",
            t.getName(), t.getState(), t.isDaemon());
}
```

Per dare un nome a un thread usa il costruttore `new Thread(compito, "pigro-1")` oppure `t.setName(...)`.

Output atteso (l’elenco e l’ordine dipendono dalla JVM):

```
main                      RUNNABLE        daemon=false
pigro-1                   TIMED_WAITING   daemon=false
pigro-2                   TIMED_WAITING   daemon=false
pigro-3                   TIMED_WAITING   daemon=false
Reference Handler         RUNNABLE        daemon=true
Finalizer                 WAITING         daemon=true
Signal Dispatcher         RUNNABLE        daemon=true
...
```

**Domande**:

1. In che stato sono i tre thread pigri? Perché?
2. Quali thread non hai creato tu? Sono daemon o no? Cerca in rete a che cosa serve uno di essi.

---

## Esercizio 07 – Saluti

**Capitolo 2** · Codice · *Concetti: `Runnable` e lambda, non determinismo*

Tre amici, Anna, Bruno e Carla, si salutano ciascuno nel proprio thread.

1. Scrivi **un solo** compito (`Runnable` o lambda) che stampa 5 volte `Ciao da <nome> (n)`, con `n` da 1 a 5, aspettando tra una stampa e l’altra un tempo casuale tra 50 e 300 ms.
2. Il nome si ricava con `Thread.currentThread().getName()`: crea i tre thread passando lo stesso compito e un nome diverso.
3. Il `main` attende i tre thread e stampa `Tutti salutati`.
4. Esegui il programma almeno tre volte e confronta gli output.

```java
Runnable saluta = () -> {
    String nome = Thread.currentThread().getName();
    for (int n = 1; n <= 5; n++) {
        System.out.println("Ciao da " + nome + " (" + n + ")");
        // pausa casuale tra 50 e 300 ms:
        // Thread.sleep(ThreadLocalRandom.current().nextInt(50, 301));
    }
};
Thread anna = new Thread(saluta, "Anna");
// ...
```

Output possibile (cambia a ogni esecuzione):

```
Ciao da Anna (1)
Ciao da Carla (1)
Ciao da Bruno (1)
Ciao da Carla (2)
...
Tutti salutati
```

**Domande**:

1. L’ordine delle righe è uguale in tutte le esecuzioni? Chi decide quale thread stampa per primo?
2. Le righe dello *stesso* thread sono sempre in ordine da 1 a 5? Perché?
3. Che cosa cambia se togli la pausa casuale?

---

## Esercizio 08 – Un sensore è già un dispositivo

**Capitolo 2** · Codice · *Concetti: `extends Thread` contro `implements Runnable`, ereditarietà singola*

In un programma di domotica tutti gli apparecchi derivano dalla classe `Dispositivo`, che **non** puoi modificare: è usata da molte altre parti del programma.

```java
class Dispositivo {
    private final String nome;
    private boolean acceso = false;

    Dispositivo(String nome) { this.nome = nome; }

    String getNome()  { return nome; }
    void accendi()    { acceso = true;  log("acceso"); }
    void spegni()     { acceso = false; log("spento"); }
    boolean isAcceso() { return acceso; }

    void log(String messaggio) {
        System.out.println("[" + nome + "] " + messaggio);
    }
}
```

Devi scrivere la classe `Sensore`: è un `Dispositivo` (ha un nome, si accende, scrive nel log) e, una volta acceso, legge la temperatura **in un thread separato**, così che più sensori misurino contemporaneamente.

1. Prova prima la strada più diretta: dichiara `class Sensore extends Dispositivo, Thread`. Compila e annota il messaggio di errore di `javac`.
2. Prova poi `class Sensore extends Thread`: compila? Che cosa hai perso (prova a chiamare `accendi()` o `log()`)?
3. Ora scrivi la versione corretta: `class Sensore extends Dispositivo implements Runnable`. Il metodo `run()`:
   - se il sensore non è acceso, scrive nel log `non posso misurare: sono spento` e termina;
   - altrimenti esegue 5 misure, una ogni 300 ms, con un valore casuale tra 18,0 e 25,0 °C, e le scrive con `log()` insieme al nome del thread che sta eseguendo.
4. Nel `main` crea due sensori, `cucina` e `salotto`, accendili e avvia ciascuno in un thread con un nome (`t-cucina`, `t-salotto`). Attendi la fine dei due thread con `join()` e poi spegni i sensori.
5. Metti i due sensori e una `Lampada extends Dispositivo` (senza thread) in una `List<Dispositivo>` e spegnili tutti con un ciclo: deve funzionare senza cast.

```java
class Sensore extends Dispositivo implements Runnable {
    Sensore(String nome) { super(nome); }

    @Override
    public void run() {
        // controlla isAcceso(), poi 5 misure con log(...)
        // il nome del thread: Thread.currentThread().getName()
    }
}

// nel main:
Sensore cucina = new Sensore("cucina");
cucina.accendi();
Thread t1 = new Thread(cucina, "t-cucina");
// ...
```

Output possibile (l’ordine delle misure cambia a ogni esecuzione):

```
[cucina] acceso
[salotto] acceso
[cucina] 21,4 °C (letta da t-cucina)
[salotto] 19,8 °C (letta da t-salotto)
[salotto] 20,1 °C (letta da t-salotto)
[cucina] 21,6 °C (letta da t-cucina)
...
[cucina] spento
[salotto] spento
[lampada] spento
```

**Domande**:

1. Perché `extends Dispositivo, Thread` non compila? Quale regola di Java lo impedisce?
2. Un compagno propone di risolvere facendo estendere `Thread` alla classe `Dispositivo`. Perché è una cattiva idea? (Pensa alla `Lampada` e alle altre classi che derivano da `Dispositivo`.)
3. Nel log compaiono due nomi: quello del dispositivo (`getNome()`) e quello del thread (`Thread.currentThread().getName()`). Perché sono due cose diverse? Perché dentro `Sensore` non puoi scrivere semplicemente `getName()`?
4. Che cosa succede se avvii **due** thread con lo **stesso** oggetto `cucina`? Con `extends Thread` avresti potuto farlo?

---

## Esercizio 09 – Conto alla rovescia

**Capitolo 3** · Codice · *Concetti: `sleep()`, `join()`*

Un thread `conta` stampa i numeri da 10 a 0, uno al secondo. Il `main` deve stampare `Decollo!` **solo dopo** che il conteggio è finito.

```java
Thread conta = new Thread(() -> {
    for (int i = 10; i >= 0; i--) {
        System.out.println(i);
        // attendi un secondo
    }
}, "conto-alla-rovescia");

conta.start();
// ??? che cosa serve qui?
System.out.println("Decollo!");
```

1. Completa il programma.
2. Poi prova a togliere l’istruzione che hai aggiunto al posto di `???` ed esegui di nuovo.

Output atteso:

```
10
9
...
0
Decollo!
```

**Domande**:

1. Che cosa stampa il programma senza `join()`? Perché?
2. Mentre aspetta in `join()`, il `main` consuma CPU? In quale stato si trova?

**Variante**: fai stampare al `main` `Ultimi controlli...` *mentre* il conto alla rovescia procede, e `Decollo!` solo alla fine.

---

## Esercizio 10 – Trova l’errore

**Capitolo 3** · Teoria · *Concetti: `start()` e `run()`, `join()`, lambda e variabili locali, `InterruptedException`*

Ciascuno dei quattro frammenti contiene un errore tipico. Per ognuno:

1. spiega **che cosa succede** quando il codice viene compilato o eseguito;
2. spiega **perché** è sbagliato;
3. scrivi la **versione corretta**.

```java
// A – il calcolo dovrebbe avvenire in un altro thread
Thread t = new Thread(() -> calcola());
t.run();

// B – si vuole stampare il risultato del calcolo
Thread t = new Thread(() -> risultato = calcola());
t.start();
System.out.println(risultato);

// C – quattro thread, ognuno lavora sulla parte i
for (int i = 0; i < 4; i++) {
    Thread t = new Thread(() -> lavora(i));
    t.start();
}

// D – una pausa di un secondo
try {
    Thread.sleep(1000);
} catch (InterruptedException e) {
}
```

<details>
<summary>Suggerimenti</summary>

- A: in quale thread viene eseguito `calcola()`? Prova a stampare `Thread.currentThread().getName()` dentro `calcola()`.
- B: quando viene eseguita la `println`, il calcolo è finito?
- C: prova a compilare il frammento: che errore dà `javac`?
- D: che cosa voleva comunicare chi ha chiamato `interrupt()`?

</details>

---

[Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)
