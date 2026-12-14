# Modulo 9 – Esercizi di livello avanzato ★★★

> [← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)

Esercizi che richiedono di progettare la soluzione, fare misure e interpretarle. Ognuno richiede da una a due ore. Consegna anche una breve relazione con i risultati e le risposte alle domande.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 07 | [Ricerca parallela con interruzione](#esercizio-07--ricerca-parallela-con-interruzione) | 1 | Codice |
| 08 | [Platform e virtual thread a confronto](#esercizio-08--platform-e-virtual-thread-a-confronto) | 1 | Codice e misure |


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 07 – Ricerca parallela con interruzione

**Capitolo 1** · Codice · *Concetti: divisione del lavoro, interruzione cooperativa, comunicazione di un risultato*

Un array di **80 milioni** di interi contiene numeri casuali tra 0 e 1000, tranne una posizione casuale in cui è nascosto il valore **−7**. Quattro thread *cercatori* esaminano ciascuno un quarto dell’array.

Requisiti:

1. Il cercatore che trova −7 comunica la posizione al `main`.
2. Appena la posizione è nota, il `main` **interrompe** gli altri cercatori, che devono fermarsi subito invece di finire la loro parte.
3. I cercatori controllano `Thread.currentThread().isInterrupted()` ogni 10.000 elementi (controllarlo a ogni elemento rallenterebbe la ricerca).
4. Il `main` attende tutti i thread e stampa: posizione trovata, chi l’ha trovata, tempo impiegato e quanti elementi ha esaminato ciascun cercatore.

Il problema nuovo è **comunicare il risultato** e **far attendere il `main`** finché un cercatore trova il valore *oppure* tutti finiscono senza trovarlo. Con gli strumenti di questo modulo puoi farlo con `join()` su tutti, ma allora il `main` non può interrompere gli altri appena il primo trova. Serve un oggetto condiviso, protetto da `synchronized`, su cui il `main` attende con `wait()` (argomenti del [modulo 10](../../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md)):

```java
static final Object lock = new Object();
static int posizione = -1;          // protetti da lock
static String trovatoDa = null;
static int finiti = 0;

// nel cercatore, quando trova il valore:
synchronized (lock) {
    if (posizione == -1) { posizione = i; trovatoDa = Thread.currentThread().getName(); }
    lock.notifyAll();
}
// nel cercatore, alla fine (trovato o no):
synchronized (lock) { finiti++; lock.notifyAll(); }

// nel main:
synchronized (lock) {
    while (posizione == -1 && finiti < 4) lock.wait();
}
// ...ora interrompi gli altri cercatori
```

Output possibile:

```
Trovato -7 in posizione 52.418.330 da cercatore-2 in 21 ms
cercatore-0 ha esaminato  1.590.000 elementi (interrotto)
cercatore-1 ha esaminato  1.600.000 elementi (interrotto)
cercatore-2 ha esaminato  2.418.331 elementi
cercatore-3 ha esaminato  1.580.000 elementi (interrotto)
```

**Domande**:

1. Confronta il tempo con quello di una ricerca sequenziale nello stesso array. Lo speedup dipende dalla posizione del valore?
2. Che cosa succederebbe se il valore −7 comparisse due volte, in parti diverse? La tua soluzione lo gestisce?
3. Perché l’interruzione è *cooperativa*? Che cosa succede se un cercatore non controlla mai il flag?

---

## Esercizio 08 – Platform e virtual thread a confronto

**Capitolo 1** · Codice e misure · *Concetti: virtual thread (Java 21), compiti che attendono*

I **virtual thread** sono thread leggeri gestiti dalla JVM: se ne possono creare centinaia di migliaia. Convengono quando i compiti passano gran parte del tempo ad **aspettare** (rete, disco, `sleep`).

1. Scrivi un metodo `misura(boolean virtuali, int quanti)` che avvia `quanti` thread, ciascuno dei quali esegue `Thread.sleep(100)`, li attende tutti e restituisce il tempo totale in millisecondi.
2. Usa le API di Java 21:

   ```java
   Thread t = virtuali
           ? Thread.ofVirtual().start(compito)
           : Thread.ofPlatform().start(compito);
   ```

3. Misura e completa la tabella:

   | Compiti | Platform thread (ms) | Virtual thread (ms) |
   | --- | --- | --- |
   | 1.000 | | |
   | 10.000 | | |
   | 200.000 | *non provare* | |

4. Ripeti con un compito di **calcolo** (per esempio un ciclo che somma 10 milioni di numeri) invece di `sleep`, con 100 compiti. I virtual thread sono ancora più veloci?

Output possibile (10.000 compiti):

```
Platform thread: 1450 ms
Virtual thread:   160 ms
```

**Domande**:

1. Il tempo minimo teorico è 100 ms. Perché con i platform thread è molto più alto?
2. Perché con 200.000 platform thread il programma rischierebbe di esaurire la memoria o fallire?
3. Perché per il calcolo intensivo i virtual thread non danno vantaggi?

Serve un JDK 21 o successivo.

---

[← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)
