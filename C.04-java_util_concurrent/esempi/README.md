# Modulo 11 – Esempi

Programmi Java completi e commentati, uno per concetto, numerati nell’ordine dei capitoli. Ogni file si esegue da solo e il commento iniziale spiega che cosa osservare.

## Come eseguire un esempio

Serve un JDK 21 o successivo (gli esempi 06 e 08 usano i virtual thread).

```bash
cd esempi
java 01-executor_service.java
```

Valgono le istruzioni del [modulo 8](../../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi). Tempi, ordine delle righe e nomi dei thread cambiano da un’esecuzione all’altra e da un computer all’altro. Gli esempi con misure di velocità (09, 10) danno risultati significativi solo con almeno 4 core; su un computer con 2 core il pool comune ha un solo thread, e i compiti asincroni possono comparire con nomi come `Thread-0` invece di `ForkJoinPool.commonPool-worker-1`.

## Capitolo 1 – Thread pool ed Executor

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 01 | [`01-executor_service.java`](01-executor_service.java) | 10 compiti su un pool fisso di 3 thread, `shutdown()` e `awaitTermination()` |
| 02 | [`02-callable_future.java`](02-callable_future.java) | `Callable` e `Future`: risultati, `get()` con timeout, eccezioni, `cancel()` |
| 03 | [`03-invoke_all_any.java`](03-invoke_all_any.java) | Aspettare tutti i compiti con `invokeAll()`, il più veloce con `invokeAny()` |
| 04 | [`04-scheduled_executor.java`](04-scheduled_executor.java) | Compito ritardato, `scheduleAtFixedRate` e `scheduleWithFixedDelay` |
| 05 | [`05-thread_pool_executor.java`](05-thread_pool_executor.java) | Thread base e massimi, coda limitata, `AbortPolicy` e `CallerRunsPolicy` |
| 06 | [`06-executor_virtual_thread.java`](06-executor_virtual_thread.java) | 10.000 compiti bloccanti su virtual thread e su un pool di piattaforma |

## Capitolo 2 – Programmazione asincrona e parallela

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 07 | [`07-completable_future.java`](07-completable_future.java) | Una catena `supplyAsync` → `thenApply` → `thenAccept`, `thenCombine`, `exceptionally` |
| 08 | [`08-completable_future_composizione.java`](08-completable_future_composizione.java) | `thenCompose`, `allOf`, `anyOf`, `orTimeout` e `completeOnTimeout` |
| 09 | [`09-fork_join.java`](09-fork_join.java) | Somma dei quadrati con `RecursiveTask`: sequenziale e Fork/Join a confronto |
| 10 | [`10-stream_paralleli.java`](10-stream_paralleli.java) | Numeri primi con uno stream parallelo; `forEach` su un `ArrayList` condiviso |

## Capitolo 3 – Collezioni concorrenti

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 11 | [`11-collezioni_non_thread_safe.java`](11-collezioni_non_thread_safe.java) | Elementi persi ed eccezioni con `ArrayList` e `HashMap` condivisi |
| 12 | [`12-concurrent_hash_map.java`](12-concurrent_hash_map.java) | Conteggio delle parole: `get` + `put`, `merge` e `compute` |
| 13 | [`13-copy_on_write.java`](13-copy_on_write.java) | Ascoltatori di un sensore: `ConcurrentModificationException` e `CopyOnWriteArrayList` |
| 14 | [`14-blocking_queue.java`](14-blocking_queue.java) | Produttori e consumatori con `ArrayBlockingQueue` e pillola avvelenata |
| 15 | [`15-altre_strutture.java`](15-altre_strutture.java) | `PriorityBlockingQueue`, `ConcurrentSkipListMap`, `ConcurrentLinkedQueue` |

## Capitolo 4 – Sincronizzatori

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 16 | [`16-count_down_latch.java`](16-count_down_latch.java) | Una gara: partenza insieme con `CountDownLatch(1)`, arrivo di tutti con `CountDownLatch(5)` |
| 17 | [`17-cyclic_barrier.java`](17-cyclic_barrier.java) | Diffusione del calore a passi, con una barriera e la sua azione |
| 18 | [`18-phaser.java`](18-phaser.java) | Una gita a tappe con partecipanti che entrano ed escono |
| 19 | [`19-exchanger.java`](19-exchanger.java) | Doppio buffer: acquisizione ed elaborazione si scambiano i buffer |

---

[⬅ Indice del modulo](../README.md)
