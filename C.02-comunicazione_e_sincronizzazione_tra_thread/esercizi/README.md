# Modulo 9 – Esercizi

Gli esercizi sono numerati da 01 a 16 nell’ordine dei capitoli e sono raccolti in tre file, uno per livello di difficoltà. Ogni esercizio contiene il contesto, i requisiti, il codice di partenza o il codice da analizzare, un esempio dell’output atteso e le domande a cui rispondere.

| Livello | File | Esercizi | Impegno |
| --- | --- | --- | --- |
| ★ Base | [`01-base.md`](01-base.md) | 01, 02, 03, 09, 10 | 15–45 minuti ciascuno: un concetto alla volta |
| ★★ Intermedio | [`02-intermedio.md`](02-intermedio.md) | 04, 05, 06, 11, 12, 13, 14 | 30–90 minuti ciascuno: più concetti insieme |
| ★★★ Avanzato | [`03-avanzato.md`](03-avanzato.md) | 07, 08, 15, 16 e progetto finale | 1–2 ore ciascuno: progettazione, misure e relazione |

---

## Elenco completo

### Capitolo 1 – Race condition e `synchronized`

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 01 | [Misurare la race condition](01-base.md#esercizio-01--misurare-la-race-condition) | ★ | Sperimentazione |
| 02 | [Contapersone del museo](01-base.md#esercizio-02--contapersone-del-museo) | ★ | Codice |
| 03 | [Biglietteria corretta](01-base.md#esercizio-03--biglietteria-corretta) | ★ | Codice |
| 04 | [Trova l’errore: lock sbagliati](02-intermedio.md#esercizio-04--trova-lerrore-lock-sbagliati) | ★★ | Teoria |
| 05 | [Statistiche dei sensori](02-intermedio.md#esercizio-05--statistiche-dei-sensori) | ★★ | Codice |
| 06 | [Lista condivisa](02-intermedio.md#esercizio-06--lista-condivisa) | ★★ | Codice |
| 07 | [Trasferimenti tra conti](03-avanzato.md#esercizio-07--trasferimenti-tra-conti) | ★★★ | Codice |
| 08 | [Granularità dei lock](03-avanzato.md#esercizio-08--granularità-dei-lock) | ★★★ | Codice e misure |

### Capitolo 2 – Comunicazione tra thread

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 09 | [Pronti, partenza, via!](01-base.md#esercizio-09--pronti-partenza-via) | ★ | Codice |
| 10 | [Ping, pong, pang](01-base.md#esercizio-10--ping-pong-pang) | ★ | Codice |
| 11 | [Trova l’errore: `wait` e `notify`](02-intermedio.md#esercizio-11--trova-lerrore-wait-e-notify) | ★★ | Teoria |
| 12 | [Produttore-consumatore verificato](02-intermedio.md#esercizio-12--produttore-consumatore-verificato) | ★★ | Codice |
| 13 | [Semaforo fatto a mano](02-intermedio.md#esercizio-13--semaforo-fatto-a-mano) | ★★ | Codice |
| 14 | [Barriera fatta a mano](02-intermedio.md#esercizio-14--barriera-fatta-a-mano) | ★★ | Codice |
| 15 | [Pipeline a tre stadi](03-avanzato.md#esercizio-15--pipeline-a-tre-stadi) | ★★★ | Codice |
| 16 | [Ponte a senso unico alternato](03-avanzato.md#esercizio-16--ponte-a-senso-unico-alternato) | ★★★ | Codice |

### Progetto di fine modulo

🍕 **[La pizzeria](03-avanzato.md#progetto-di-fine-modulo-la-pizzeria)**: clienti, banco ordini, pizzaioli e forno a capienza limitata. Mette insieme tutti gli argomenti del modulo ed è pensato per un lavoro di gruppo.

---

## Soluzioni

Le soluzioni (file `.java` e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

## Come eseguire i propri programmi

Salva ogni esercizio in un file `NN-nome_esercizio.java` con una classe **non** `public` ed eseguilo con `java NN-nome_esercizio.java`. Le istruzioni complete sono nel [modulo 8](../../C.01-i_thread_java/README.md#come-compilare-ed-eseguire-gli-esempi).

---

[⬅ Indice del modulo](../README.md)
