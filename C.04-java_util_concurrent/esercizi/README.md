# Modulo 11 – Esercizi

Gli esercizi sono numerati da 01 a 11 nell’ordine dei capitoli e sono raccolti in tre file, uno per livello di difficoltà. Ogni esercizio contiene il contesto, i requisiti, il codice di partenza o il codice da analizzare, un esempio dell’output atteso e le domande a cui rispondere.

| Livello | File | Esercizi | Impegno |
| --- | --- | --- | --- |
| ★ Base | [`01-base.md`](01-base.md) | 01, 06, 09 | 20–45 minuti ciascuno: un concetto alla volta |
| ★★ Intermedio | [`02-intermedio.md`](02-intermedio.md) | 02, 03, 04, 07, 08, 10 | 40–90 minuti ciascuno: più concetti insieme |
| ★★★ Avanzato | [`03-avanzato.md`](03-avanzato.md) | 05, 11 e progetto finale | 1–2 ore ciascuno: progettazione, misure e relazione |

---

## Elenco completo

### Capitolo 1 – Thread pool ed Executor

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 01 | [Download simulati](01-base.md#esercizio-01--download-simulati) | ★ | Codice |
| 02 | [Trova l’errore: executor](02-intermedio.md#esercizio-02--trova-lerrore-executor) | ★★ | Teoria |
| 03 | [Il server di stampa](02-intermedio.md#esercizio-03--il-server-di-stampa) | ★★ | Codice |

### Capitolo 2 – Programmazione asincrona e parallela

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 04 | [Il viaggio prenotato in parallelo](02-intermedio.md#esercizio-04--il-viaggio-prenotato-in-parallelo) | ★★ | Codice |
| 05 | [Merge sort con Fork/Join](03-avanzato.md#esercizio-05--merge-sort-con-forkjoin) | ★★★ | Codice e misure |

### Capitolo 3 – Collezioni concorrenti

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 06 | [Conteggio delle parole](01-base.md#esercizio-06--conteggio-delle-parole) | ★ | Codice |
| 07 | [La pizzeria con la `BlockingQueue`](02-intermedio.md#esercizio-07--la-pizzeria-con-la-blockingqueue) | ★★ | Codice |
| 08 | [Trova l’errore: collezioni concorrenti](02-intermedio.md#esercizio-08--trova-lerrore-collezioni-concorrenti) | ★★ | Teoria |

### Capitolo 4 – Sincronizzatori

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 09 | [L’avvio dei servizi](01-base.md#esercizio-09--lavvio-dei-servizi) | ★ | Codice |
| 10 | [Il pool di connessioni](02-intermedio.md#esercizio-10--il-pool-di-connessioni) | ★★ | Codice |
| 11 | [Il gioco della vita in parallelo](03-avanzato.md#esercizio-11--il-gioco-della-vita-in-parallelo) | ★★★ | Codice e misure |

### Progetto di fine modulo

📚 **[Il motore di ricerca della biblioteca](03-avanzato.md#progetto-di-fine-modulo-il-motore-di-ricerca-della-biblioteca)**: lettura dei documenti con virtual thread e un semaforo, una `BlockingQueue` verso gli indicizzatori, un indice inverso in una `ConcurrentHashMap`, ricerche parallele con `CompletableFuture` durante l’indicizzazione. Mette insieme tutti gli argomenti del modulo ed è pensato per un lavoro di gruppo.

---

## Soluzioni

Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

## Come eseguire i propri programmi

Salva ogni esercizio in un file `NN-nome_esercizio.java` con una classe **non** `public` ed eseguilo con `java NN-nome_esercizio.java`. Serve un JDK 21 o successivo (per i virtual thread). Le istruzioni complete sono nel [modulo 8](../../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi).

---

[⬅ Indice del modulo](../README.md)
