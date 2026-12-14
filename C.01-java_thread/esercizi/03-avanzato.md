# Modulo 8 – Esercizi di livello avanzato ★★★

> [← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)

Esercizi che richiedono di progettare la soluzione, fare misure e interpretarle. Ognuno richiede da una a due ore. Consegna anche una breve relazione con i risultati e le risposte alle domande.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 06 | [Quanto costa un thread?](#esercizio-06--quanto-costa-un-thread) | 1 | Codice e misure |


> 🔒 Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

---

## Esercizio 06 – Quanto costa un thread?

**Capitolo 1** · Codice e misure · *Concetti: costo di creazione di un thread, quando conviene usare i thread*

Creare un thread non è gratis: il sistema operativo deve allocare lo stack e le strutture del kernel. Misura quanto costa.

1. Scrivi un metodo `compito()` che fa pochissimo lavoro (per esempio incrementa un contatore).
2. Misura il tempo per eseguirlo **10.000 volte** in due modi:
   - **A**: chiamando direttamente il metodo;
   - **B**: per ogni esecuzione crei un thread, lo avvii e lo attendi con `join()`.
3. Calcola il costo medio di una esecuzione in microsecondi per A e per B, e il rapporto B/A.

```java
static int contatore = 0;
static void compito() { contatore++; }

public static void main(String[] args) throws InterruptedException {
    final int N = 10_000;

    long t0 = System.nanoTime();
    for (int i = 0; i < N; i++) compito();
    long chiamate = System.nanoTime() - t0;

    t0 = System.nanoTime();
    for (int i = 0; i < N; i++) {
        // crea, avvia e attendi un thread che esegue compito()
    }
    long thread = System.nanoTime() - t0;

    // stampa i tempi medi in microsecondi e il rapporto
}
```

Output possibile (dipende molto dalla macchina):

```
Chiamata di metodo: 0.002 µs per esecuzione
Thread nuovo:      45.300 µs per esecuzione
Un thread costa circa 20000 volte una chiamata
```

**Attenzione alle misure**: la JVM ottimizza il codice mentre lo esegue. Ripeti l’intera misura 3–5 volte nello stesso programma e considera solo le ultime ripetizioni.

**Domande**:

1. Perché il `join()` nello stesso ciclo rende questa misura sequenziale? È un problema per lo scopo dell’esercizio?
2. Se un compito dura 10 µs, conviene creare un thread per eseguirlo? E se dura 1 secondo?
3. Come si potrebbe eseguire molti compiti brevi in parallelo senza pagare ogni volta il costo di creazione? (Anticipazione: *thread pool*, modulo 12.)

---

[← Intermedio ★★](02-intermedio.md) · [Elenco degli esercizi](README.md)
