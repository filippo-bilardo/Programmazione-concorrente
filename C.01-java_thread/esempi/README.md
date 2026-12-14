# Modulo 8 – Esempi

Programmi Java completi e commentati, uno per concetto, numerati nell’ordine dei capitoli. Ogni file si esegue da solo e il commento iniziale spiega che cosa osservare.

## Come eseguire un esempio

Serve un JDK 21 o successivo (consigliato per tutti i moduli sui thread Java).

```bash
cd esempi
java 01-sequenziale_vs_concorrente.java      # da Java 11: compila ed esegue il singolo file
```

Il nome del file inizia con un numero, quindi la classe al suo interno non è `public` e ha un nome diverso (per esempio `SequenzialeVsConcorrente`): Java lo consente per le classi non pubbliche. Per compilare tutti gli esempi insieme:

```bash
javac -d classi *.java
java -cp classi SequenzialeVsConcorrente
```

Molti esempi danno risultati **diversi a ogni esecuzione**: è il comportamento normale dei programmi concorrenti. Eseguili più volte.

## Capitolo 1 – Dai processi ai thread

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 01 | [`01-sequenziale_vs_concorrente.java`](01-sequenziale_vs_concorrente.java) | Tre download simulati: in sequenza il tempo è la somma, con i thread è il più lungo |
| 02 | [`02-thread_della_jvm.java`](02-thread_della_jvm.java) | Il thread `main`, i core disponibili e i thread di servizio della JVM |
| 03 | [`03-memoria_condivisa.java`](03-memoria_condivisa.java) | Variabili locali private e array condiviso tra i thread |

## Capitolo 2 – Creare i thread

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 04 | [`04-esempio_base_a.java`](04-esempio_base_a.java) | Due thread che contano da 1 a 5: l’output esce a blocchi |
| 05 | [`05-esempio_base_b.java`](05-esempio_base_b.java) | Gli stessi thread con un ciclo vuoto dopo ogni stampa: l’output si alterna |
| 06 | [`06-estendere_thread.java`](06-estendere_thread.java) | Sottoclasse di `Thread` con `run()` ridefinito |
| 07 | [`07-implementare_runnable.java`](07-implementare_runnable.java) | `Runnable`, lambda, method reference, un compito eseguito da due thread |
| 08 | [`08-start_vs_run.java`](08-start_vs_run.java) | `run()` è sequenziale, `start()` crea un thread; un thread non riparte |

Gli esempi sul ciclo di vita dei thread (`join()`, `sleep()`, `interrupt()`, stati, daemon, virtual thread) sono nel [modulo 9](../../C.02-ciclo_di_vita_dei_thread/esempi/README.md).

---

[⬅ Indice del modulo](../README.md)
