# Modulo 10 – Esempi

Programmi Java completi e commentati, uno per concetto, numerati nell’ordine dei capitoli. Ogni file si esegue da solo e il commento iniziale spiega che cosa osservare.

## Come eseguire un esempio

Serve un JDK 17 o successivo (consigliato JDK 21).

```bash
cd esempi
java 01-race_condition.java      # da Java 11: compila ed esegue il singolo file
```

Il nome del file inizia con un numero, quindi la classe al suo interno non è `public` e ha un nome diverso (per esempio `RaceCondition`): Java lo consente per le classi non pubbliche. Per compilare tutti gli esempi insieme:

```bash
javac -d classi *.java
java -cp classi RaceCondition
```

Molti esempi danno risultati **diversi a ogni esecuzione**: è il comportamento normale dei programmi concorrenti. Eseguili più volte.

## Capitolo 1 – Race condition e `synchronized`

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 01 | [`01-race_condition.java`](01-race_condition.java) | `contatore++` da due thread perde incrementi |
| 02 | [`02-biglietteria.java`](02-biglietteria.java) | Controlla-poi-agisci: più biglietti venduti che posti |
| 03 | [`03-metodi_synchronized.java`](03-metodi_synchronized.java) | Contatore corretto con metodi `synchronized` |
| 04 | [`04-blocchi_synchronized.java`](04-blocchi_synchronized.java) | Blocchi `synchronized` con lock privati, un lock per dato indipendente |
| 05 | [`05-rientranza.java`](05-rientranza.java) | Un metodo `synchronized` che ne chiama un altro sullo stesso oggetto |
| 06 | [`06-static_synchronized.java`](06-static_synchronized.java) | Lock di istanza e lock della classe per un campo `static` |
| 07 | [`07-conto_bancario.java`](07-conto_bancario.java) | Una classe thread-safe con invariante verificato |
| 08 | [`08-oggetto_immutabile.java`](08-oggetto_immutabile.java) | Oggetti immutabili e `record` condivisi senza lock |

## Capitolo 2 – Comunicazione tra thread

| N. | File | Che cosa mostra |
| --- | --- | --- |
| 09 | [`09-attesa_attiva.java`](09-attesa_attiva.java) | Attesa attiva: miliardi di controlli inutili |
| 10 | [`10-wait_notify.java`](10-wait_notify.java) | Casella postale con `wait()` e `notifyAll()` |
| 11 | [`11-produttore_consumatore.java`](11-produttore_consumatore.java) | Buffer limitato, più produttori e consumatori, pillola avvelenata |
| 12 | [`12-ping_pong.java`](12-ping_pong.java) | Alternanza stretta con una variabile di turno |
| 13 | [`13-if_vs_while.java`](13-if_vs_while.java) | Perché `wait()` va in un `while` |
| 14 | [`14-parcheggio.java`](14-parcheggio.java) | Un monitor completo: parcheggio con posti limitati |

---

[⬅ Indice del modulo](../README.md)
