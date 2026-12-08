# Modulo 10 – Esercizi

Gli esercizi sono numerati da 01 a 21 nell’ordine dei capitoli e sono raccolti in tre file, uno per livello di difficoltà. Ogni esercizio contiene il contesto, i requisiti, il codice di partenza o il codice da analizzare, un esempio dell’output atteso e le domande a cui rispondere.

| Livello | File | Esercizi | Impegno |
| --- | --- | --- | --- |
| ★ Base | [`01-base.md`](01-base.md) | 01, 02, 06, 07, 12, 18 | 15–45 minuti ciascuno: un concetto alla volta |
| ★★ Intermedio | [`02-intermedio.md`](02-intermedio.md) | 03, 04, 08, 09, 13, 14, 15, 19, 20 | 30–90 minuti ciascuno: più concetti insieme |
| ★★★ Avanzato | [`03-avanzato.md`](03-avanzato.md) | 05, 10, 11, 16, 17, 21 e progetto finale | 1–2 ore ciascuno: progettazione, misure e relazione |

---

## Elenco completo

### Capitolo 1 – Visibilità e Java Memory Model

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 01 | [Flag di arresto](01-base.md#esercizio-01--flag-di-arresto) | ★ | Codice |
| 02 | [Vero o falso sul Java Memory Model](01-base.md#esercizio-02--vero-o-falso-sul-java-memory-model) | ★ | Teoria |
| 03 | [Configurazione ricaricabile](02-intermedio.md#esercizio-03--configurazione-ricaricabile) | ★★ | Codice |
| 04 | [Trova l’errore: visibilità](02-intermedio.md#esercizio-04--trova-lerrore-visibilità) | ★★ | Teoria |
| 05 | [False sharing: misure](03-avanzato.md#esercizio-05--false-sharing-misure) | ★★★ | Codice e misure |

### Capitolo 2 – I problemi classici della concorrenza

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 06 | [Un deadlock a tre](01-base.md#esercizio-06--un-deadlock-a-tre) | ★ | Codice |
| 07 | [Le condizioni di Coffman](01-base.md#esercizio-07--le-condizioni-di-coffman) | ★ | Teoria |
| 08 | [Filosofi a cena: cameriere e tutte o nessuna](02-intermedio.md#esercizio-08--filosofi-a-cena-cameriere-e-tutte-o-nessuna) | ★★ | Codice |
| 09 | [Lettori-scrittori: misurare la starvation](02-intermedio.md#esercizio-09--lettori-scrittori-misurare-la-starvation) | ★★ | Codice e misure |
| 10 | [Un negozio con più barbieri](03-avanzato.md#esercizio-10--un-negozio-con-più-barbieri) | ★★★ | Codice |
| 11 | [L’incrocio a quattro quadranti](03-avanzato.md#esercizio-11--lincrocio-a-quattro-quadranti) | ★★★ | Codice |

### Capitolo 3 – Lock espliciti e variabili atomiche

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 12 | [Il parcheggio con pazienza](01-base.md#esercizio-12--il-parcheggio-con-pazienza) | ★ | Codice |
| 13 | [Trova l’errore: lock e variabili atomiche](02-intermedio.md#esercizio-13--trova-lerrore-lock-e-variabili-atomiche) | ★★ | Teoria |
| 14 | [Una cache con `ReadWriteLock`](02-intermedio.md#esercizio-14--una-cache-con-readwritelock) | ★★ | Codice |
| 15 | [Generatore di identificativi e statistiche](02-intermedio.md#esercizio-15--generatore-di-identificativi-e-statistiche) | ★★ | Codice |
| 16 | [Trasferimenti con `tryLock`](03-avanzato.md#esercizio-16--trasferimenti-con-trylock) | ★★★ | Codice e misure |
| 17 | [Uno stack lock-free](03-avanzato.md#esercizio-17--uno-stack-lock-free) | ★★★ | Codice |

### Capitolo 4 – I semafori

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 18 | [Il laboratorio con `Semaphore`](01-base.md#esercizio-18--il-laboratorio-con-semaphore) | ★ | Codice |
| 19 | [Trova l’errore: semafori](02-intermedio.md#esercizio-19--trova-lerrore-semafori) | ★★ | Teoria |
| 20 | [Ping, pong e tre giocatori](02-intermedio.md#esercizio-20--ping-pong-e-tre-giocatori) | ★★ | Codice |
| 21 | [Il barbiere addormentato con i semafori](03-avanzato.md#esercizio-21--il-barbiere-addormentato-con-i-semafori) | ★★★ | Codice |

### Progetto di fine modulo

🏭 **[Il magazzino automatizzato](03-avanzato.md#progetto-di-fine-modulo-il-magazzino-automatizzato)**: robot che spostano pezzi tra scaffali con un lock ciascuno, consegne con `tryLock`, coda degli ordini con `Condition`, inventario coerente e statistiche atomiche. Mette insieme tutti gli argomenti del modulo ed è pensato per un lavoro di gruppo.

---

## Soluzioni

Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

## Come eseguire i propri programmi

Salva ogni esercizio in un file `NN-nome_esercizio.java` con una classe **non** `public` ed eseguilo con `java NN-nome_esercizio.java`. Le istruzioni complete sono nel [modulo 8](../../C.01-java_thread/README.md#come-compilare-ed-eseguire-gli-esempi).

---

[⬅ Indice del modulo](../README.md)
