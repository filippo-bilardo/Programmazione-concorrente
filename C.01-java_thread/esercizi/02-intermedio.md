# Modulo 8 – Esercizi di livello intermedio ★★

> [← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)

Esercizi che combinano più concetti: dividere un lavoro tra thread e raccoglierne i risultati, fermare un thread dall’esterno, osservare gli stati. Ognuno richiede da 30 a 60 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 04 | [Condiviso o privato?](#esercizio-04--condiviso-o-privato) | 1 | Teoria |
| 05 | [Thread del sistema operativo](#esercizio-05--thread-del-sistema-operativo) | 1 | Osservazione |
| 11 | [Corsa di thread](#esercizio-11--corsa-di-thread) | 3 | Codice |
| 12 | [Somma parallela e speedup](#esercizio-12--somma-parallela-e-speedup) | 3 | Codice |
| 13 | [Cronometro interrompibile](#esercizio-13--cronometro-interrompibile) | 3 | Codice |
| 14 | [Thread monitor](#esercizio-14--thread-monitor) | 3 | Codice |


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 04 – Condiviso o privato?

**Capitolo 1** · Teoria · *Concetti: heap e stack, variabili condivise e private*

Ogni thread ha il proprio **stack** (variabili locali e parametri), mentre lo **heap** (oggetti, array, campi `static`) è condiviso da tutti i thread del processo. Leggi il programma:

```java
class Contatori {
    static int totale = 0;
    static int[] conteggi = new int[4];

    public static void main(String[] args) throws InterruptedException {
        Thread[] t = new Thread[4];
        for (int i = 0; i < 4; i++) {
            final int id = i;
            t[i] = new Thread(() -> {
                int parziale = 0;
                for (int k = 0; k < 1000; k++) parziale++;
                conteggi[id] = parziale;
                totale += parziale;
            });
            t[i].start();
        }
        for (Thread x : t) x.join();
        System.out.println(totale);
    }
}
```

1. Completa la tabella:

   | Variabile | Dove si trova (stack/heap)? | Condivisa tra i thread? | Scritta da più thread? | Serve sincronizzazione? |
   | --- | --- | --- | --- | --- |
   | `totale` | | | | |
   | `conteggi` | | | | |
   | `i` | | | | |
   | `parziale` | | | | |
   | `id` | | | | |

2. Il programma dovrebbe stampare 4000. È sempre così? Che cosa potrebbe andare storto?
3. Proponi una modifica che dia sempre il risultato corretto **senza** usare `synchronized`.

<details>
<summary>Suggerimento</summary>

Scrivere in celle **diverse** dello stesso array non crea conflitti; scrivere tutti nella **stessa** variabile sì. Il `main` può fare qualcosa *dopo* i `join()`…

</details>

---

## Esercizio 05 – Thread del sistema operativo

**Capitolo 1** · Osservazione · *Concetti: thread Java e thread del kernel, thread di servizio della JVM*

1. Copia l’[esempio 02](../esempi/02-thread_della_jvm.java) e aggiungi alla fine del `main`:

   ```java
   System.out.println("PID: " + ProcessHandle.current().pid());
   Thread.sleep(60_000);    // un minuto per osservare il processo
   ```

2. Esegui il programma e, mentre dorme, osserva i suoi thread dal sistema operativo:

   | Sistema | Comando o strumento |
   | --- | --- |
   | Linux | `ps -T -p <PID>` oppure `top -H -p <PID>` |
   | Windows | Process Explorer → proprietà del processo → scheda *Threads* |
   | Qualsiasi | `jconsole` o VisualVM, scheda *Threads* |

3. Rispondi alle domande:
   1. Quanti thread vede il sistema operativo? Quanti ne ha stampati Java?
   2. Riconosci dei nomi? Cerca a che cosa servono `C2 CompilerThread`, `GC Thread` e `VM Thread`.
   3. Che cosa ne deduci sul legame tra un thread Java e un thread del sistema operativo?

---

## Esercizio 11 – Corsa di thread

**Capitolo 3** · Codice · *Concetti: estendere `Thread`, risultati nei campi, `join()`*

Cinque corridori (Ada, Bob, Cleo, Dino, Eva) gareggiano sui 100 metri. Ogni corridore è un thread che:

- a ogni passo avanza di un numero casuale di metri tra 1 e 10;
- tra un passo e l’altro aspetta un tempo casuale tra 10 e 40 ms;
- al traguardo memorizza in un **proprio campo** l’istante di arrivo (`System.nanoTime()`).

Il `main` avvia i corridori, li attende tutti con `join()` e **solo dopo** stampa la classifica, ordinata per istante di arrivo, con il distacco dal vincitore in millisecondi.

Codice di partenza:

```java
class Corridore extends Thread {
    long arrivo;                          // scritto dal corridore, letto dal main dopo join()

    Corridore(String nome) { super(nome); }

    @Override
    public void run() {
        int metri = 0;
        while (metri < 100) {
            // avanza e fai una pausa
        }
        arrivo = System.nanoTime();
        System.out.println(getName() + " è arrivato!");
    }
}
```

Per ordinare i corridori: `Arrays.sort(corridori, Comparator.comparingLong(c -> c.arrivo));`

Output possibile:

```
Cleo è arrivato!
Ada è arrivato!
...
Classifica:
1. Cleo
2. Ada   +18 ms
3. Eva   +41 ms
...
```

**Domande**:

1. Perché è corretto leggere `arrivo` nel `main` senza sincronizzazione? (Rileggi che cosa garantisce `join()`.)
2. Cosa succederebbe se il `main` stampasse la classifica senza aspettare tutti i corridori?

---

## Esercizio 12 – Somma parallela e speedup

**Capitolo 3** · Codice · *Concetti: divisione del lavoro, raccolta dei risultati, speedup*

Riempi un array di **100 milioni** di interi casuali tra 0 e 9 e calcolane la somma usando 1, 2, 4 e 8 thread. Ogni thread somma una fetta dell’array e scrive il risultato nella **propria cella** di un array `parziali`; il `main`, dopo i `join()`, somma i parziali.

```java
static long somma(int[] dati, int nThread) throws InterruptedException {
    long[] parziali = new long[nThread];
    Thread[] t = new Thread[nThread];
    int fetta = dati.length / nThread;
    for (int k = 0; k < nThread; k++) {
        final int id = k;
        final int da = k * fetta;
        final int a = (k == nThread - 1) ? dati.length : da + fetta;   // l'ultimo prende il resto
        t[k] = new Thread(() -> {
            // somma dati[da..a-1] in una variabile locale, poi scrivila in parziali[id]
        });
        t[k].start();
    }
    // attendi i thread e restituisci la somma dei parziali
}
```

1. Verifica che il risultato sia uguale per ogni numero di thread.
2. Misura i tempi (ripeti ogni misura qualche volta e tieni la migliore: la prima è più lenta perché la JVM “si scalda”).
3. Calcola lo **speedup** = tempo con 1 thread / tempo con N thread e riporta i dati in una tabella:

   | Thread | Tempo (ms) | Speedup |
   | --- | --- | --- |
   | 1 | | 1,0 |
   | 2 | | |
   | 4 | | |
   | 8 | | |

**Domande**:

1. Quanti core ha il tuo computer (`Runtime.getRuntime().availableProcessors()`)? Lo speedup supera mai quel numero?
2. Perché lo speedup è minore del numero di thread? Indica almeno due motivi.
3. Perché ogni thread accumula la somma in una variabile **locale** e scrive in `parziali` una volta sola?

---

## Esercizio 13 – Cronometro interrompibile

**Capitolo 3** · Codice · *Concetti: `interrupt()`, `InterruptedException`, terminazione pulita*

Realizza un cronometro da terminale:

1. un thread `cronometro` stampa ogni decimo di secondo il tempo trascorso (`0.1 s`, `0.2 s`, …) sulla stessa riga, usando `\r` per tornare a inizio riga;
2. il `main` aspetta che l’utente prema INVIO (`new Scanner(System.in).nextLine()`), poi **interrompe** il cronometro;
3. il cronometro, quando viene interrotto, stampa `Tempo finale: X.X s` e termina;
4. il `main` attende la fine del cronometro e stampa `Fine`.

```java
Thread cronometro = new Thread(() -> {
    long inizio = System.currentTimeMillis();
    try {
        while (true) {
            double secondi = (System.currentTimeMillis() - inizio) / 1000.0;
            System.out.printf("\r%.1f s", secondi);
            Thread.sleep(100);
        }
    } catch (InterruptedException e) {
        // il thread è stato interrotto: stampa il tempo finale ed esci
    }
});
```

Output atteso:

```
Premi INVIO per fermare il cronometro
3.7 s
Tempo finale: 3.7 s
Fine
```

**Domande**:

1. In quale punto del codice il cronometro “si accorge” dell’interruzione?
2. Perché non si usa il metodo `stop()` di `Thread`?
3. Se il ciclo non contenesse `sleep()` (un calcolo continuo), come dovrebbe accorgersi dell’interruzione?

---

## Esercizio 14 – Thread monitor

**Capitolo 3** · Codice · *Concetti: stati di un thread, thread daemon*

Quattro thread lavoratori alternano **calcolo** e **pausa**, ciascuno per tre volte:

- calcolo: un ciclo che dura circa 200 ms (ad esempio somma di numeri finché `System.currentTimeMillis()` non supera il tempo previsto);
- pausa: `Thread.sleep()` di durata casuale tra 100 e 400 ms.

Un quinto thread, il **monitor**, ogni 250 ms stampa una riga con lo stato di ciascun lavoratore. Il monitor è un ciclo infinito: rendilo **daemon** così il programma termina quando finiscono i lavoratori.

```java
Thread monitor = new Thread(() -> {
    while (true) {
        StringBuilder riga = new StringBuilder();
        for (Thread l : lavoratori) riga.append(String.format("%-14s", l.getState()));
        System.out.println(riga);
        try { Thread.sleep(250); } catch (InterruptedException e) { return; }
    }
});
monitor.setDaemon(true);   // prima di start()!
```

Output possibile:

```
RUNNABLE      TIMED_WAITING RUNNABLE      RUNNABLE
TIMED_WAITING RUNNABLE      TIMED_WAITING RUNNABLE
...
TERMINATED    TERMINATED    TIMED_WAITING TERMINATED
```

**Domande**:

1. Quali stati compaiono? Ci sono stati che non vedi mai? Perché?
2. Che cosa succede se togli `setDaemon(true)`?
3. Che cosa succede se chiami `setDaemon(true)` dopo `start()`?

---

[← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)
