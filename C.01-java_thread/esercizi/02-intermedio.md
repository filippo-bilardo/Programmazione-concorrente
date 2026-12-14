# Modulo 8 – Esercizi di livello intermedio ★★

> [← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)

Esercizi di ragionamento e di osservazione: distinguere i dati condivisi da quelli privati di ogni thread e ritrovare i thread di un programma Java nel sistema operativo. Ognuno richiede da 30 a 60 minuti.

| N. | Esercizio | Capitolo | Tipo |
| --- | --- | --- | --- |
| 04 | [Condiviso o privato?](#esercizio-04--condiviso-o-privato) | 1 | Teoria |
| 05 | [Thread del sistema operativo](#esercizio-05--thread-del-sistema-operativo) | 1 | Osservazione |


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

[← Base ★](01-base.md) · [Elenco degli esercizi](README.md) · [Avanzato ★★★ →](03-avanzato.md)
