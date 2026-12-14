# Modulo 9 – Esercizi di livello base ★

> [Elenco degli esercizi](README.md) · [Intermedio ★★ →](02-intermedio.md)

Esercizi per prendere confidenza con il ciclo di vita di un thread: metterlo in pausa, aspettarne la fine e riconoscere gli errori più comuni. Ognuno richiede da 15 a 40 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 01 | [Conto alla rovescia](#esercizio-01--conto-alla-rovescia) | 1 | Codice |
| 02 | [Trova l’errore](#esercizio-02--trova-lerrore) | 1 | Teoria |

**Come consegnare**: per gli esercizi di codice un file `NN-nome_esercizio.java` che si esegue con `java NN-nome_esercizio.java` (vedi [come eseguire gli esempi](../../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi)); per quelli di teoria un breve testo con le risposte motivate.


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 01 – Conto alla rovescia

**Capitolo 1** · Codice · *Concetti: `sleep()`, `join()`*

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

## Esercizio 02 – Trova l’errore

**Capitolo 1** · Teoria · *Concetti: `start()` e `run()`, `join()`, lambda e variabili locali, `InterruptedException`*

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
