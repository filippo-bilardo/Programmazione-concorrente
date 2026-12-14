# Modulo 9 – Esempi

Programmi Java completi e commentati, uno per concetto. Ogni file si esegue da solo e il commento iniziale spiega che cosa osservare.

## Come eseguire un esempio

Serve un JDK 21 o successivo (l’esempio 06 usa i virtual thread, introdotti in Java 21).

```bash
cd esempi
java 03-stati_del_thread.java      # da Java 11 un singolo file si esegue direttamente
```

Valgono le istruzioni del [modulo 8](../../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi). Molti esempi danno risultati **diversi a ogni esecuzione**: è il comportamento normale dei programmi concorrenti. Eseguili più volte.

## Capitolo 1 – Il ciclo di vita di un thread

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 01 | [`01-join.java`](01-join.java) | Somma parallela con raccolta dei risultati dopo `join()`; `join` con timeout |
| 02 | [`02-sleep_e_interrupt.java`](02-sleep_e_interrupt.java) | Fermare in modo pulito thread che dormono, calcolano o alternano le due cose |
| 03 | [`03-stati_del_thread.java`](03-stati_del_thread.java) | `NEW`, `RUNNABLE`, `TIMED_WAITING`, `WAITING`, `BLOCKED`, `TERMINATED` |
| 04 | [`04-thread_daemon.java`](04-thread_daemon.java) | Un thread daemon che non tiene in vita il programma |
| 05 | [`05-nomi_e_priorita.java`](05-nomi_e_priorita.java) | Le priorità sono solo un suggerimento |
| 06 | [`06-virtual_thread.java`](06-virtual_thread.java) | 100.000 virtual thread contro 2.000 platform thread (Java 21) |
| 07 | [`07-eccezioni_nei_thread.java`](07-eccezioni_nei_thread.java) | Un’eccezione termina solo il suo thread; `UncaughtExceptionHandler` |

---

[⬅ Indice del modulo](../README.md)
