# Modulo 10 – Esempi

Programmi Java completi e commentati, uno per concetto, numerati nell’ordine dei capitoli. Ogni file si esegue da solo e il commento iniziale spiega che cosa osservare.

## Come eseguire un esempio

Serve un JDK 21 o successivo.

```bash
cd esempi
java 01-visibilita_senza_volatile.java
```

Valgono le istruzioni del [modulo 8](../../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi). Molti esempi mostrano effetti che dipendono dal processore e dalla JVM: visibilità, riordino, false sharing, equità dei lock. Se un effetto non compare, esegui di nuovo il programma e leggi il commento iniziale.

## Capitolo 1 – Visibilità e Java Memory Model

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 01 | [`01-visibilita_senza_volatile.java`](01-visibilita_senza_volatile.java) | Un thread che non vede mai il flag scritto dal `main` |
| 02 | [`02-flag_volatile.java`](02-flag_volatile.java) | Lo stesso programma con `volatile`: si ferma subito |
| 03 | [`03-volatile_non_atomico.java`](03-volatile_non_atomico.java) | `volatile` perde incrementi; `synchronized` e `AtomicInteger` no |
| 04 | [`04-happens_before.java`](04-happens_before.java) | Pubblicare dati normali con un flag `volatile` |
| 05 | [`05-riordino.java`](05-riordino.java) | Il risultato “impossibile” (0, 0) causato dal riordino |
| 06 | [`06-pubblicazione_sicura.java`](06-pubblicazione_sicura.java) | Fuga di `this` dal costruttore, factory, oggetto immutabile pubblicato |
| 07 | [`07-singleton.java`](07-singleton.java) | Quattro singleton: pigro, `synchronized`, double-checked locking, holder |
| 08 | [`08-false_sharing.java`](08-false_sharing.java) | Contatori vicini e lontani nella stessa linea di cache |

## Capitolo 2 – I problemi classici della concorrenza

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 09 | [`09-deadlock.java`](09-deadlock.java) | Un deadlock garantito e la sua diagnosi con `ThreadMXBean` |
| 10 | [`10-ordine_dei_lock.java`](10-ordine_dei_lock.java) | Un lock per conto e ordine globale: nessun deadlock |
| 11 | [`11-filosofi_a_cena.java`](11-filosofi_a_cena.java) | Filosofi a cena: versione ingenua bloccata, ordine delle risorse |
| 12 | [`12-livelock.java`](12-livelock.java) | Due persone in un corridoio: livelock e reazione casuale |
| 13 | [`13-starvation.java`](13-starvation.java) | Il lock di `synchronized` non è equo |
| 14 | [`14-lettori_scrittori.java`](14-lettori_scrittori.java) | Monitor lettori-scrittori con priorità agli scrittori |
| 15 | [`15-barbiere_addormentato.java`](15-barbiere_addormentato.java) | Il barbiere addormentato con 3 sedie |

## Capitolo 3 – Lock espliciti e variabili atomiche

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 16 | [`16-reentrant_lock.java`](16-reentrant_lock.java) | Schema `lock`/`try`/`finally`/`unlock`, rientranza, `unlock()` dimenticato |
| 17 | [`17-try_lock.java`](17-try_lock.java) | `tryLock` con timeout e backoff casuale: niente deadlock |
| 18 | [`18-lock_interrompibile.java`](18-lock_interrompibile.java) | `synchronized` ignora `interrupt()`, `lockInterruptibly()` no |
| 19 | [`19-lock_equo.java`](19-lock_equo.java) | Lock non equo e lock equo a confronto |
| 20 | [`20-condition.java`](20-condition.java) | Buffer limitato con due `Condition` |
| 21 | [`21-read_write_lock.java`](21-read_write_lock.java) | Lettori in parallelo con `ReentrantReadWriteLock` |
| 22 | [`22-stamped_lock.java`](22-stamped_lock.java) | Lettura ottimistica con `StampedLock` |
| 23 | [`23-variabili_atomiche.java`](23-variabili_atomiche.java) | I metodi di `AtomicInteger`, `AtomicBoolean`, `AtomicReference` |
| 24 | [`24-cas_a_mano.java`](24-cas_a_mano.java) | Un ciclo Compare-And-Swap scritto a mano |
| 25 | [`25-confronto_contatori.java`](25-confronto_contatori.java) | `synchronized`, `ReentrantLock`, `AtomicLong` e `LongAdder` a confronto |

## Capitolo 4 – I semafori

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 26 | [`26-semaforo_contatore.java`](26-semaforo_contatore.java) | 8 studenti e 3 PC: al massimo 3 thread insieme |
| 27 | [`27-semaforo_segnalazione.java`](27-semaforo_segnalazione.java) | Semaforo a 0 per “prima A, poi B”; turni `tic tac toc` |
| 28 | [`28-produttore_consumatore_semafori.java`](28-produttore_consumatore_semafori.java) | Buffer limitato con tre semafori; deadlock con l’ordine sbagliato |

---

[⬅ Indice del modulo](../README.md)
