# Modulo 8 – Esempi

Programmi Java completi e commentati, uno per concetto, numerati nell’ordine dei capitoli. Ogni file si esegue da solo e il commento iniziale spiega che cosa osservare.

## Come eseguire un esempio

Serve un JDK 21 o successivo (l’esempio 12 usa i virtual thread, introdotti in Java 21).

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
| 04 | [`04-estendere_thread.java`](04-estendere_thread.java) | Sottoclasse di `Thread` con `run()` ridefinito |
| 05 | [`05-implementare_runnable.java`](05-implementare_runnable.java) | `Runnable`, lambda, method reference, un compito eseguito da due thread |
| 06 | [`06-start_vs_run.java`](06-start_vs_run.java) | `run()` è sequenziale, `start()` crea un thread; un thread non riparte |

## Capitolo 3 – Il ciclo di vita di un thread

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 07 | [`07-join.java`](07-join.java) | Somma parallela con raccolta dei risultati dopo `join()`; `join` con timeout |
| 08 | [`08-sleep_e_interrupt.java`](08-sleep_e_interrupt.java) | Fermare in modo pulito thread che dormono, calcolano o alternano le due cose |
| 09 | [`09-stati_del_thread.java`](09-stati_del_thread.java) | `NEW`, `RUNNABLE`, `TIMED_WAITING`, `WAITING`, `BLOCKED`, `TERMINATED` |
| 10 | [`10-thread_daemon.java`](10-thread_daemon.java) | Un thread daemon che non tiene in vita il programma |
| 11 | [`11-nomi_e_priorita.java`](11-nomi_e_priorita.java) | Le priorità sono solo un suggerimento |
| 12 | [`12-virtual_thread.java`](12-virtual_thread.java) | 100.000 virtual thread contro 2.000 platform thread (Java 21) |
| 13 | [`13-eccezioni_nei_thread.java`](13-eccezioni_nei_thread.java) | Un’eccezione termina solo il suo thread; `UncaughtExceptionHandler` |

---

[⬅ Indice del modulo](../README.md)
