# Modulo 7 – Esercizi

Gli esercizi sono numerati da 01 a 13 nell’ordine dei capitoli e sono raccolti in tre file, uno per livello di difficoltà. Ogni esercizio contiene il contesto, i requisiti, il codice di partenza o il codice da analizzare, un esempio dell’output atteso e le domande a cui rispondere.

| Livello | File | Esercizi | Impegno |
| --- | --- | --- | --- |
| ★ Base | [`01-base.md`](01-base.md) | 01, 02, 03, 07, 12 | 20–45 minuti ciascuno: un concetto alla volta |
| ★★ Intermedio | [`02-intermedio.md`](02-intermedio.md) | 04, 05, 06, 08, 09, 11 | 45–90 minuti ciascuno: più concetti insieme |
| ★★★ Avanzato | [`03-avanzato.md`](03-avanzato.md) | 10, 13 e progetto finale | 1–2 ore ciascuno: progettazione, misure e relazione |

---

## Elenco completo

### Capitolo 1 – Introduzione alla comunicazione tra processi

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 01 | [Che cosa eredita il figlio](01-base.md#esercizio-01--che-cosa-eredita-il-figlio) | ★ | Teoria |

### Capitolo 2 – Le pipe

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 02 | [Un messaggio dal figlio](01-base.md#esercizio-02--un-messaggio-dal-figlio) | ★ | Codice |
| 03 | [Conta le righe](01-base.md#esercizio-03--conta-le-righe) | ★ | Codice |
| 04 | [Calcolatrice client-server](02-intermedio.md#esercizio-04--calcolatrice-client-server) | ★★ | Codice |
| 05 | [Pipeline a tre comandi](02-intermedio.md#esercizio-05--pipeline-a-tre-comandi) | ★★ | Codice |
| 06 | [Trova l’errore: pipe](02-intermedio.md#esercizio-06--trova-lerrore-pipe) | ★★ | Teoria |

### Capitolo 3 – Le FIFO

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 07 | [Chat su FIFO](01-base.md#esercizio-07--chat-su-fifo) | ★ | Codice |
| 08 | [Server di log](02-intermedio.md#esercizio-08--server-di-log) | ★★ | Codice |

### Capitolo 4 – Memoria condivisa e semafori

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 09 | [Contatore condiviso](02-intermedio.md#esercizio-09--contatore-condiviso) | ★★ | Codice e misure |
| 10 | [Produttori e consumatori tra processi](03-avanzato.md#esercizio-10--produttori-e-consumatori-tra-processi) | ★★★ | Codice e misure |

### Capitolo 5 – Code di messaggi e socket locali

| N. | Esercizio | Livello | Tipo |
| --- | --- | --- | --- |
| 11 | [Coda di stampa](02-intermedio.md#esercizio-11--coda-di-stampa) | ★★ | Codice |
| 12 | [Quale meccanismo scegliere?](01-base.md#esercizio-12--quale-meccanismo-scegliere) | ★ | Teoria |
| 13 | [Misurare la latenza](03-avanzato.md#esercizio-13--misurare-la-latenza) | ★★★ | Codice e misure |

### Progetto di fine modulo

🐚 **[La mini shell](03-avanzato.md#progetto-di-fine-modulo-la-mini-shell)**: un interprete di comandi con argomenti, comandi interni (`cd`, `exit`), ridirezioni `<`, `>`, `>>` e pipeline `cmd1 | cmd2 | cmd3`. Mette insieme `fork()`, `exec()`, `wait()`, `pipe()`, `dup2()` e i segnali ed è pensato anche per un lavoro di gruppo.

---

## Soluzioni

Le soluzioni (programmi C e risposte agli esercizi di teoria) si trovano nella cartella `soluzioni/`, che **non viene pubblicata** nel repository perché è elencata nel file `.gitignore`: il docente le mette a disposizione dopo la consegna. Prova sempre a risolvere l’esercizio da solo prima di confrontarti con la soluzione.

## Come compilare i propri programmi

Salva ogni esercizio in un file `NN-nome_esercizio.c` e compilalo con tutti gli avvisi attivi:

```bash
gcc -Wall -Wextra -pthread -o 09-contatore_condiviso 09-contatore_condiviso.c -lrt
./09-contatore_condiviso 4 1000000
```

Se il docente lo permette, puoi risolvere gli esercizi anche in Python (`NN-nome_esercizio.py`), prendendo spunto dalle versioni `.py` degli [esempi](../esempi/README.md).

---

[⬅ Indice del modulo](../README.md)
