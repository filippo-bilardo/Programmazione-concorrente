# Capitolo 1 – Introduzione alla programmazione concorrente

> [Indice](README.md) · [Multitasking nella vita quotidiana →](02-multitasking-vita-quotidiana.md)

## Obiettivi

- Capire che cosa significa “fare più cose insieme” e distinguere **concorrenza** e **parallelismo**.
- Riconoscere i tre ambiti in cui si incontra la concorrenza: la **vita quotidiana**, i **sistemi embedded** (bare metal e RTOS) e i **sistemi con sistema operativo** (PC, server, Linux).
- Conoscere il lessico di base, i vantaggi della concorrenza e i problemi che introduce.

## 1.1 Fare più cose “insieme”

Un programma **sequenziale** esegue le istruzioni una dopo l’altra, in un ordine fissato: finché un’operazione non è terminata, la successiva non può iniziare. È semplice da scrivere e da capire, ma ha un difetto evidente: quando un’operazione deve **aspettare** (che l’utente prema un tasto, che arrivi un dato dalla rete, che un sensore completi la misura), tutto il programma resta fermo.

Un programma **concorrente** è invece organizzato in più **attività** (o flussi di esecuzione) che avanzano nello stesso intervallo di tempo. Mentre un’attività aspetta, le altre possono proseguire. La programmazione concorrente studia come scrivere programmi di questo tipo: come suddividere il lavoro in attività, come farle avanzare insieme e come coordinarle quando devono collaborare o condividere qualcosa.

È un’idea che usiamo continuamente anche senza computer: chi cucina mette l’acqua sul fuoco e, mentre aspetta che bolla, prepara il sugo.

## 1.2 Concorrenza e parallelismo

**Concorrenza** è la capacità di un sistema di gestire più attività i cui intervalli di esecuzione si sovrappongono nel tempo. Non richiede più esecutori: uno solo può alternare rapidamente le attività dando l’impressione che avanzino insieme. È un problema di *struttura* del programma.

**Parallelismo** è l’esecuzione *effettivamente simultanea* di più attività su più unità di calcolo (più core, più processori, periferiche che lavorano da sole). È un problema di *risorse di esecuzione*.

```
Concorrenza su un solo esecutore (le attività si alternano)
Core:   │ A │ B │ A │ B │ A │ B │
        ─────────────────────────▶ tempo

Parallelismo su due esecutori (le attività avanzano nello stesso istante)
Core 0: │ A ─────────────────────│
Core 1: │ B ─────────────────────│
        ─────────────────────────▶ tempo
```

| Aspetto | Concorrenza | Parallelismo |
| --- | --- | --- |
| Idea chiave | Gestire più attività con tempi sovrapposti | Eseguire più attività nello stesso istante |
| Esecutori necessari | Anche uno solo | Almeno due |
| Obiettivo | Reattività, struttura, gestione degli eventi | Prestazioni, throughput |
| Nella vita quotidiana | Un cuoco che alterna più piatti | Più cuochi, ciascuno al proprio fornello |
| In un sistema informatico | Un processore a un core che alterna più attività | Un processore multicore, un DMA che trasferisce dati mentre la CPU calcola |

> *“Concurrency is about **dealing with** lots of things at once. Parallelism is about **doing** lots of things at once.”* — Rob Pike
>
> La concorrenza riguarda il modo in cui **strutturiamo** il programma, il parallelismo il modo in cui l’hardware lo **esegue**.

Un sistema può essere concorrente senza essere parallelo (un solo core che alterna più attività), parallelo senza essere concorrente nel senso stretto (due core che eseguono ciascuno un unico calcolo indipendente), oppure entrambe le cose (molte attività distribuite su più core).

## 1.3 Programmi sequenziali e programmi concorrenti

Prendiamo tre attività, ognuna fatta di un breve lavoro (`█`) seguito da una lunga attesa (`·`), per esempio la risposta di una periferica, di un disco o della rete.

```
Sequenziale (una attività dopo l'altra: durante le attese non si fa nulla)
A: ██······
B:         ██······
C:                 ██······
   |-------------------------| tempo totale = somma di tutto

Concorrente (mentre A aspetta, si portano avanti B e C)
A: ██······
B:   ██······
C:     ██······
   |-----------| tempo totale ≈ attesa più lunga + lavoro
```

Anche con un solo esecutore non si lavora mai su due attività nello stesso istante: si **sovrappongono le attese**. Ecco perché la concorrenza è utile anche quando il parallelismo non è disponibile.

| | Programma sequenziale | Programma concorrente |
| --- | --- | --- |
| Ordine delle istruzioni | Unico e prevedibile | Le attività si intercalano in modi diversi a ogni esecuzione |
| Comportamento | Deterministico: stesso ingresso, stessa uscita | Può dipendere dai tempi (non deterministico) |
| Ragionamento e debug | Semplici | Più difficili: i bug dipendono dall’ordine degli eventi |
| Uso delle risorse | Si resta fermi durante le attese | Le attese di un’attività sono usate dalle altre |
| Reattività | Bassa: un’operazione lunga blocca tutto | Alta: gli eventi urgenti vengono serviti subito |
| Coordinamento | Non serve | Necessario per i dati e le risorse condivise |

### Il non determinismo

Quando due attività si alternano, l’ordine in cui le loro istruzioni vengono eseguite (l’**interleaving**) non è fissato dal programma ma dai tempi: da quando arriva un evento, da quanto dura un’operazione, dalle decisioni di chi gestisce l’alternanza.

```
Attività 1: stampa "A", poi "B"
Attività 2: stampa "C", poi "D"

Uscite possibili: ABCD, ACBD, ACDB, CABD, CADB, CDAB
```

Ognuna delle sei uscite rispetta l’ordine interno di ciascuna attività (A prima di B, C prima di D), ma il programma nel suo insieme non è più deterministico. Finché le attività non condividono nulla è solo una curiosità; quando invece usano **gli stessi dati o le stesse risorse** nascono i problemi del paragrafo 1.6.

## 1.4 Dove si incontra la concorrenza: tre mondi

Gli stessi concetti (attività, attese, priorità, risorse condivise, coordinamento) si ritrovano in tre ambiti molto diversi. Questo modulo li affronta in quest’ordine, tenendoli ben distinti.

| | Vita quotidiana | Sistemi embedded | Sistemi con sistema operativo |
| --- | --- | --- | --- |
| Esempi | Cucinare, guidare, studiare | Termostato, lavatrice, centralina di un’auto, drone | PC, server, smartphone |
| Chi svolge il lavoro | Una o più persone | Un microcontrollore con uno o pochi core | Uno o più processori multicore |
| Chi decide che cosa fare | La persona, aiutata da agende e promemoria | Il programmatore (bare metal) o un piccolo kernel (RTOS) | Il sistema operativo (Linux, Windows, macOS) |
| Unità di lavoro | Attività, compiti | Funzioni, ISR, task | Processi e thread |
| Risorse condivise | Fornelli, strade, sportelli | Periferiche, bus, variabili in memoria | Memoria, file, rete, dispositivi |
| Obiettivo principale | Non perdere tempo, rispondere alle urgenze | Rispondere agli eventi entro tempi garantiti, con poche risorse | Sfruttare l’hardware, servire molti utenti e programmi |
| Dove lo studi | Capitolo 2 | Capitoli 3–12 di questo modulo | Moduli successivi del corso |

### Nella vita quotidiana

Ogni giorno alterniamo più attività, sfruttiamo i tempi morti, reagiamo agli imprevisti e decidiamo che cosa è più urgente. Le situazioni quotidiane offrono un’intuizione immediata di quasi tutti i meccanismi della programmazione concorrente: le vedremo nel [capitolo 2](02-multitasking-vita-quotidiana.md).

### Nei sistemi embedded: bare metal e RTOS

Un **sistema embedded** è un computer dedicato a un compito preciso e inserito in un dispositivo più grande: il controllo di una lavatrice, di un termostato, di un motore. Il cuore è un **microcontrollore** (MCU), che contiene in un solo chip CPU, memoria e periferiche e dialoga direttamente con sensori e attuatori. Il suo firmware deve seguire molti eventi del mondo fisico, ciascuno con i propri tempi: è concorrente quasi sempre.

Due approcci, che il modulo tratta in modo completo:

- **bare metal**: il firmware gira direttamente sull’hardware, senza sistema operativo, e la concorrenza è costruita a mano dal programmatore (polling, interrupt, macchine a stati);
- **RTOS** (*Real-Time Operating System*): un piccolo kernel, come FreeRTOS, alterna i task secondo le loro priorità e offre strumenti di sincronizzazione già pronti, con tempi di risposta prevedibili.

È l’argomento principale di questo modulo, dal [capitolo 3](03-concorrenza-nei-sistemi-embedded.md) al capitolo 12.

### Nei sistemi con sistema operativo (cenni)

PC, server e smartphone eseguono contemporaneamente molti programmi diversi, scritti da persone diverse. Qui la concorrenza è gestita dal **sistema operativo** (nel corso useremo principalmente **Linux**), che offre due unità di esecuzione:

- il **processo**, cioè un programma in esecuzione con il proprio spazio di memoria, protetto da quello degli altri processi;
- il **thread**, cioè un flusso di esecuzione all’interno di un processo, che ne condivide la memoria con gli altri thread dello stesso processo.

Lo scheduler del sistema operativo distribuisce processi e thread sui core disponibili e li alterna in modo preemptive. È ciò che permette a un server web di servire migliaia di client insieme, a un’interfaccia grafica di restare reattiva durante uno scaricamento e a un programma di calcolo di usare tutti i core del processore.

Questi argomenti sono approfonditi nei moduli successivi del corso (vedi l’[indice del corso](../README.md)).

## 1.5 Perché conviene: vantaggi e costi

In tutti e tre i mondi la concorrenza porta gli stessi benefici:

- **Reattività**: gli eventi urgenti vengono serviti subito, anche mentre si svolgono attività lente.
- **Efficienza**: le attese di un’attività vengono usate dalle altre; quando non c’è nulla da fare, l’esecutore può riposare (o la CPU dormire per risparmiare energia).
- **Modularità**: ogni attività è descritta separatamente, è più facile da capire, provare e modificare.
- **Prestazioni**: se ci sono più esecutori (più core, più persone), il lavoro può essere davvero diviso.

Ha però dei costi: il programma è più difficile da progettare e da provare, il passaggio da un’attività all’altra (*context switch*) richiede tempo, e soprattutto le attività che condividono qualcosa devono essere **coordinate**.

## 1.6 I problemi di sincronizzazione (cenni)

Quando più attività usano gli stessi dati o le stesse risorse, senza regole nascono errori tipici. Eccoli in breve, con un’analogia quotidiana:

| Problema | Che cosa succede | Analogia |
| --- | --- | --- |
| **Race condition** | Il risultato dipende da chi arriva prima: un aggiornamento può andare perso | Due persone prenotano insieme l’ultimo posto libero e lo ottengono entrambe |
| **Deadlock** | Ognuno attende una risorsa trattenuta da un altro: tutti fermi per sempre | Quattro auto a un incrocio senza precedenza, ciascuna aspetta le altre |
| **Starvation** | Un’attività non ottiene mai la risorsa perché altre passano sempre prima | In una fila qualcuno viene sempre scavalcato |
| **Inversione di priorità** | Un’attività urgente resta bloccata dietro una poco importante | Un’ambulanza ferma dietro un camion in coda |

Per evitarli servono strumenti di **sincronizzazione**: la **mutua esclusione** (una risorsa usata da una sola attività alla volta, come la chiave del bagno di un bar), i **semafori** e lo scambio di **messaggi** tramite code.

In questo modulo li vedrai applicati al firmware: gli strumenti dell’RTOS nel [capitolo 8](08-comunicazione-sincronizzazione.md) e i problemi, con le contromisure, nel [capitolo 9](09-problemi-della-concorrenza.md). Per processi e thread su Linux saranno ripresi nei moduli successivi.

## 1.7 Lessico essenziale

- **Attività (task)**: un compito con un proprio flusso di esecuzione. Nei sistemi operativi si parla di **processi** e **thread**.
- **Interrupt**: segnale hardware che interrompe il flusso normale per eseguire subito una routine di servizio (**ISR**, *Interrupt Service Routine*).
- **Contesto**: l’insieme dei registri e dello stato necessari per riprendere un’attività (program counter, stack pointer, registri della CPU).
- **Context switch**: salvataggio del contesto di un’attività e ripristino di quello di un’altra.
- **Scheduler**: componente che decide quale attività eseguire.
- **Cooperativo / preemptive**: nel multitasking cooperativo ogni attività cede volontariamente il controllo; in quello preemptive lo scheduler può toglierle la CPU in qualsiasi momento.
- **Latenza**: tempo tra un evento e l’inizio della risposta.
- **Jitter**: variazione di quella latenza (o del periodo di un’attività) da una volta all’altra.
- **Deadline**: istante entro cui un’attività deve completarsi.
- **Throughput**: quantità di lavoro completata nell’unità di tempo.
- **Sistema real-time**: la correttezza dipende anche dal *quando* arriva il risultato. È **hard** se mancare una deadline è un guasto (airbag, freni ABS) e **soft** se degrada soltanto la qualità (streaming audio, interfaccia grafica).

## 1.8 Il percorso del modulo

```
Cap. 1      Introduzione generale             → concetti, tre mondi, lessico
Cap. 2      Vita quotidiana                    → l'intuizione
Cap. 3      Sistemi embedded                   → perché un firmware è concorrente
Cap. 4–6    Bare metal                         → polling, interrupt, macchine a stati
Cap. 7–9    RTOS                               → task, sincronizzazione, problemi
Cap. 10–11  Parallelismo e progettazione       → multicore, DMA, test, debug
Cap. 12     Progetto finale                    → tutto insieme
Moduli 2+   Sistemi con sistema operativo      → processi e thread su Linux
```

## Best practice

- Ragiona per **attività, eventi e scadenze**, non per sequenze di istruzioni.
- Prima di scrivere codice, chiediti *quali attività* ci sono, *che cosa aspettano* e *che cosa condividono*.
- Distingui sempre il problema di **struttura** (concorrenza) da quello di **prestazioni** (parallelismo).

## Tip & trick

- Usa la domanda guida: *“sto aspettando, o sto lavorando?”*. Il codice che aspetta dovrebbe lasciare spazio alle altre attività.
- Se non riesci a spiegare a parole *chi aspetta chi*, il sistema ha già un problema di concorrenza nascosto.

## Esercizi

1. ★ Per ognuno dei seguenti sistemi dì se sono necessari concorrenza, parallelismo o entrambi: termostato domestico, drone quadricottero, cancello automatico, lettore MP3, server web, programma di montaggio video.
2. ★ Classifica nei tre mondi del paragrafo 1.4 (vita quotidiana, embedded, sistema operativo): cucina di un ristorante, lavatrice, browser web, centralina del motore di un’auto, smartphone, ufficio postale.
3. ★★ Due attività stampano rispettivamente `1 2 3` e `X Y`. Elenca tutte le uscite possibili se si alternano liberamente: quante sono? (Suggerimento: conta in quanti modi si possono scegliere le 2 posizioni di `X Y` tra le 5 stampe.)
4. ★★ Classifica come hard o soft real-time, motivando: airbag, streaming video, pacemaker, videogioco online, freni ABS, stampante.
5. ★★ Trova un esempio quotidiano, diverso da quelli del paragrafo 1.6, per ciascuno dei quattro problemi di sincronizzazione.

## Quiz di autovalutazione 1

**1.1** Quale affermazione descrive meglio la differenza tra concorrenza e parallelismo?

- A) Sono sinonimi
- B) La concorrenza riguarda la gestione di più attività con tempi sovrapposti, il parallelismo la loro esecuzione simultanea su più unità di calcolo
- C) Il parallelismo richiede sempre un sistema operativo, la concorrenza no
- D) La concorrenza è possibile solo con più core

**1.2** Un processore con un solo core può eseguire un programma concorrente?

- A) No, serve almeno un dual-core
- B) Sì, ma solo se c’è un sistema operativo
- C) Sì, alternando le attività nel tempo (concorrenza senza parallelismo)
- D) Sì, ma solo con gli interrupt disabilitati

**1.3** Perché un programma concorrente può produrre risultati diversi da un’esecuzione all’altra?

- A) Perché l’ordine in cui si alternano le attività (interleaving) dipende dai tempi e non è fissato dal programma
- B) Perché il compilatore genera ogni volta codice diverso
- C) Perché la CPU commette errori di calcolo
- D) Perché i programmi concorrenti non possono usare variabili

**1.4** Che cos’è il jitter?

- A) Il tempo di avvio del sistema
- B) La frequenza massima del clock
- C) Il numero di attività presenti nel sistema
- D) La variazione della latenza o del periodo di un’attività rispetto al valore nominale

---

[Indice](README.md) · [Multitasking nella vita quotidiana →](02-multitasking-vita-quotidiana.md)
