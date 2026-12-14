# Capitolo 1 – Dai processi ai thread

*Un thread è un flusso di esecuzione che vive *dentro* un processo e ne condivide la memoria. In questo capitolo vediamo che cosa condividono i thread e che cosa resta privato, come si confrontano con i processi, perché conviene usarli e quanto costano, e scopriamo che anche il programma Java più semplice è già multithread.*

> [Indice](README.md) · [Creare i thread →](02-creare_i_thread.md)

## Obiettivi

- Spiegare che cos’è un thread e in che cosa differisce da un processo.
- Distinguere la memoria **condivisa** tra i thread (heap) da quella **privata** di ciascun thread (stack).
- Capire perché i thread rendono un programma più reattivo e più veloce, e quali rischi introducono.
- Riconoscere i thread che la JVM crea anche in un programma “senza thread”.

---

## 1.1 Un programma, molte attività

Pensa a un elaboratore di testi. Mentre scrivi, il programma controlla l’ortografia, salva una copia di sicurezza ogni pochi minuti e aggiorna il conteggio delle parole. Se tutto fosse eseguito in sequenza, ogni salvataggio bloccherebbe la tastiera per qualche istante.

Nel [modulo 2](../B.01-dal_programma_al_processo/06-differenze_tra_processo_e_thread.md) abbiamo visto una prima soluzione: creare più **processi**. Ogni processo però ha la propria memoria, e per scambiarsi dati i processi devono passare dal sistema operativo (pipe, segnali, memoria condivisa: moduli 3–7). Per attività che lavorano **sugli stessi dati**, come il documento aperto, serve qualcosa di più leggero: i **thread**.

> **Thread** (filo di esecuzione): sequenza di istruzioni eseguita in modo indipendente *all’interno* di un processo. Un processo contiene almeno un thread; può contenerne molti, che condividono la memoria del processo.

## 1.2 Che cosa condividono i thread

```
                        PROCESSO (una JVM)
┌──────────────────────────────────────────────────────────────┐
│  Codice del programma                         (condiviso)    │
│  Heap: oggetti, array, campi static           (condiviso)    │
│  File aperti, socket, risorse del SO          (condiviso)    │
│                                                              │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐        │
│  │  Thread main │  │  Thread T1   │  │  Thread T2   │        │
│  │  stack       │  │  stack       │  │  stack       │ privati│
│  │  (variabili  │  │  (variabili  │  │  (variabili  │        │
│  │   locali)    │  │   locali)    │  │   locali)    │        │
│  │  registri,PC │  │  registri,PC │  │  registri,PC │        │
│  └──────────────┘  └──────────────┘  └──────────────┘        │
└──────────────────────────────────────────────────────────────┘
```

Ogni thread ha:

- un proprio **program counter** (a quale istruzione è arrivato);
- un proprio **stack**, con le variabili locali e i parametri dei metodi che sta eseguendo;
- un proprio stato (in esecuzione, in attesa…), un nome e una priorità.

Tutti i thread di un processo **condividono** il codice, lo **heap** (tutti gli oggetti creati con `new`, compresi gli array) e i campi `static`.

In pratica, in Java:

| Che cosa | Dove vive | Condiviso? |
| --- | --- | --- |
| Variabile locale di un metodo, parametro | Stack del thread | No: ogni thread ha la sua copia |
| Oggetto creato con `new`, array | Heap | Sì, se più thread ne hanno un riferimento |
| Campo di un oggetto | Heap (dentro l’oggetto) | Sì, come l’oggetto |
| Campo `static` | Heap (area della classe) | Sì, sempre |

> 💻 **Esempio 03** – [`03-memoria_condivisa.java`](esempi/03-memoria_condivisa.java): tre thread usano una variabile locale (privata) e scrivono il risultato in un array condiviso che il `main` legge alla fine.

<details>
<summary>Output possibile dell’esempio 03</summary>

```
Thread 0: la mia variabile locale vale 5
Thread 2: la mia variabile locale vale 15
Thread 1: la mia variabile locale vale 10
Il main legge la lavagna condivisa: 5, 10, 15
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

La condivisione della memoria è il **punto di forza** dei thread (comunicano semplicemente leggendo e scrivendo gli stessi oggetti) ed è anche la loro **principale fonte di errori**: se due thread modificano lo stesso dato nello stesso momento il risultato può essere sbagliato. È l’argomento del [modulo 10](../C.03-comunicazione_e_sincronizzazione_tra_thread/01-race_condition_e_synchronized.md).

## 1.3 Processi e thread a confronto

| Aspetto | Processo | Thread |
| --- | --- | --- |
| Memoria | Spazio di indirizzi proprio e protetto | Condivide la memoria del processo |
| Creazione | Costosa (`fork()`: copia della tabella delle pagine, nuove strutture del kernel) | Leggera (nuovo stack e poche strutture) |
| Cambio di contesto | Più lento: cambia lo spazio di indirizzi, le cache si “raffreddano” | Più veloce: lo spazio di indirizzi resta lo stesso |
| Comunicazione | Tramite il SO: pipe, socket, memoria condivisa, segnali | Diretta: lettura e scrittura degli stessi oggetti |
| Isolamento | Un crash non coinvolge gli altri processi | Un errore grave (es. memoria esaurita) può far cadere tutto il processo |
| Sincronizzazione | Necessaria solo per le risorse condivise esplicitamente | Necessaria per *ogni* dato condiviso modificabile |

**Quando usare i processi**: programmi diversi, isolamento e sicurezza (ogni scheda del browser in un processo separato), possibilità di eseguire su macchine diverse.
**Quando usare i thread**: più attività dello stesso programma che lavorano sugli stessi dati, server che gestiscono molte richieste, calcoli divisibili in parti.

Su Linux ogni thread Java corrisponde a un thread del kernel: lo scheduler del sistema operativo li tratta come entità schedulabili, proprio come i processi. Puoi vederli con `ps -T -p <PID>` oppure con `top -H`.

## 1.4 Perché usare i thread

1. **Reattività.** Un’attività lenta (salvataggio, download, calcolo) va in un thread separato e l’interfaccia continua a rispondere. È la stessa idea dei task del [modulo A.01](../A.01-introduzione_alla_programmazione_concorrente/README.md).
2. **Sfruttare le attese.** Mentre un thread aspetta la rete o il disco, gli altri lavorano. Il tempo totale scende dalla *somma* delle attese alla *più lunga*.
3. **Sfruttare più core.** Un calcolo diviso in parti indipendenti può girare su più core contemporaneamente (parallelismo vero).
4. **Struttura del programma.** Un server che dedica un thread a ogni cliente è più semplice da scrivere di uno che gestisce tutti i clienti in un unico ciclo.

```
Sequenziale: un thread solo           Concorrente: un thread per download
foto  ████                            foto  ████
video     ████████                    video ████████
musica            ██████              musica██████
      |------------------| 4,5 s           |--------| 2 s
```

> 💻 **Esempio 01** – [`01-sequenziale_vs_concorrente.java`](esempi/01-sequenziale_vs_concorrente.java): tre download simulati, prima in sequenza e poi con un thread ciascuno. Il tempo passa da circa 4,5 s a circa 2 s.

<details>
<summary>Output possibile dell’esempio 01</summary>

```
=== Versione sequenziale ===
  inizio foto.jpg  [main]
  fine   foto.jpg
  inizio video.mp4  [main]
  fine   video.mp4
  inizio musica.mp3  [main]
  fine   musica.mp3
Tempo totale: 4510 ms

=== Versione concorrente (un thread per download) ===
  inizio foto.jpg  [download-0]
  inizio video.mp4  [download-1]
  inizio musica.mp3  [download-2]
  fine   foto.jpg
  fine   musica.mp3
  fine   video.mp4
Tempo totale: 2002 ms
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

## 1.5 I costi

I thread non sono gratis:

- ogni thread occupa memoria (lo stack, di solito fino a 1 MB di spazio riservato) e la sua creazione richiede una chiamata al sistema operativo;
- se i thread sono più dei core, il sistema li alterna con **cambi di contesto** che consumano tempo;
- il programma diventa **non deterministico**: lo stesso codice può produrre output in ordine diverso a ogni esecuzione, e gli errori possono comparire una volta su mille;
- i dati condivisi vanno **sincronizzati**, e una sincronizzazione sbagliata porta a race condition o a blocchi (deadlock, [modulo 11](../C.04-sincronizzazione_avanzata_in_java/README.md)).

Per questo non si crea un thread per ogni piccola operazione: per molti compiti brevi si usano i *thread pool* ([modulo 12](../C.05-java_util_concurrent/README.md)) o, da Java 21, i *virtual thread* ([modulo 9, § 1.9](../C.02-ciclo_di_vita_dei_thread/01-ciclo_di_vita_di_un_thread.md#19-i-virtual-thread-java-21)).

## 1.6 La JVM è già multithread

Anche il programma Java più semplice è eseguito da un thread, chiamato `main`. Accanto a lui la JVM avvia thread di servizio: il gestore dei riferimenti, la finalizzazione, la ricezione dei segnali del sistema operativo, uno o più thread del garbage collector e del compilatore JIT.

```java
Thread io = Thread.currentThread();          // il thread che sta eseguendo questa riga
System.out.println(io.getName());            // "main"
System.out.println(Runtime.getRuntime().availableProcessors());   // core disponibili
```

Il secondo numero è il numero di core del computer su cui gira il programma.

> 💻 **Esempio 02** – [`02-thread_della_jvm.java`](esempi/02-thread_della_jvm.java): stampa il thread corrente, il numero di core, il PID e l’elenco dei thread della JVM con stato, priorità e flag daemon.

<details>
<summary>Output possibile dell’esempio 02</summary>

```
Sto eseguendo nel thread: main (id 1)
Processori disponibili: 2
PID del processo JVM: 4065479

Thread attivi nella JVM: 6
NOME                         STATO           DAEMON   PRIORITÀ
Notification Thread          RUNNABLE        true     9
Common-Cleaner               TIMED_WAITING   true     8
Reference Handler            RUNNABLE        true     10
Signal Dispatcher            RUNNABLE        true     9
Finalizer                    WAITING         true     8
main                         RUNNABLE        false    5
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

## 1.7 Concorrenza e parallelismo con i thread

Ricordiamo la distinzione del [modulo A.01](../A.01-introduzione_alla_programmazione_concorrente/01-introduzione-alla-concorrenza.md):

- con **un solo core** i thread si alternano rapidamente: c’è **concorrenza** ma non parallelismo;
- con **più core** più thread girano **davvero nello stesso istante**: c’è anche **parallelismo**.

Il programmatore Java non sceglie su quale core gira un thread: lo decide lo scheduler del sistema operativo. Il programma deve essere **corretto in entrambi i casi**: un codice che “funziona” su un portatile a 2 core può sbagliare su un server a 32 core.

---

## Best practice

- Usa i thread per attività **indipendenti** o che passano molto tempo ad **aspettare**.
- Riduci al minimo i dati condivisi: ciò che è locale a un thread non ha bisogno di sincronizzazione.
- Dai sempre un **nome** ai thread: rende leggibili log, messaggi di errore e strumenti di monitoraggio.
- Non dare per scontato l’ordine di esecuzione: se l’ordine conta, va imposto esplicitamente (moduli 9 e 10).

## Errori frequenti

- Pensare che più thread rendano *sempre* il programma più veloce: con compiti piccoli o con molti dati condivisi può diventare più lento.
- Credere che un programma concorrente corretto “perché l’ho provato e funziona”: gli errori di concorrenza dipendono dai tempi e possono non comparire nelle prove.
- Confondere le variabili locali (private) con i campi degli oggetti (condivisi se l’oggetto è condiviso).

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 01 | [Processo o thread?](esercizi/01-base.md#esercizio-01--processo-o-thread) | ★ base |
| 02 | [Cinque download](esercizi/01-base.md#esercizio-02--cinque-download) | ★ base |
| 03 | [Elenco dei thread](esercizi/01-base.md#esercizio-03--elenco-dei-thread) | ★ base |
| 04 | [Condiviso o privato?](esercizi/02-intermedio.md#esercizio-04--condiviso-o-privato) | ★★ intermedio |
| 05 | [Thread del sistema operativo](esercizi/02-intermedio.md#esercizio-05--thread-del-sistema-operativo) | ★★ intermedio |
| 06 | [Quanto costa un thread?](esercizi/03-avanzato.md#esercizio-06--quanto-costa-un-thread) | ★★★ avanzato |

---

## Domande di verifica

1. Quali elementi della memoria sono condivisi tra i thread di un processo e quali sono privati?
2. Perché il cambio di contesto tra due thread dello stesso processo è più rapido di quello tra due processi?
3. Un programma con 8 thread su un processore a 1 core è concorrente, parallelo o entrambi?
4. Perché un errore in un thread può far cadere l’intero programma, mentre il crash di un processo non coinvolge gli altri?
5. Se un programma Java non crea alcun thread, quanti thread ci sono nella JVM? Citane almeno due.
6. Perché tre download con un thread ciascuno durano circa quanto il download più lungo e non quanto la somma?

<details>
<summary>Risposte</summary>

1. Condivisi: codice, heap (oggetti, array), campi `static`, file e risorse del processo. Privati: stack (variabili locali e parametri), program counter e registri.
2. Perché i thread condividono lo spazio di indirizzi: non serve cambiare la tabella delle pagine né svuotare il TLB, e le cache restano utili.
3. Concorrente ma non parallelo: i thread si alternano sull’unico core.
4. Perché i thread condividono memoria e risorse dello stesso processo: un errore che termina il processo (memoria esaurita, `System.exit`, crash della JVM) li coinvolge tutti. I processi hanno invece spazi di memoria separati e protetti.
5. Almeno il thread `main` più alcuni thread di servizio della JVM, per esempio `Reference Handler`, `Finalizer`, `Signal Dispatcher`, `Common-Cleaner` e i thread del garbage collector e del compilatore JIT.
6. Perché i download passano il tempo ad aspettare la rete: le attese dei tre thread si sovrappongono invece di sommarsi.

</details>

---

[Indice](README.md) · [Creare i thread →](02-creare_i_thread.md)
