# Capitolo 2 – Multitasking nella vita quotidiana

> [← Introduzione alla programmazione concorrente](01-introduzione-alla-concorrenza.md) · [Indice del modulo](README.md) · [La concorrenza nei sistemi embedded: bare metal e RTOS →](03-concorrenza-nei-sistemi-embedded.md)

## Obiettivi

- Costruire un’intuizione solida dei meccanismi concorrenti partendo da situazioni note.
- Associare ogni situazione quotidiana al concetto informatico corrispondente.

## 2.1 Il cuoco sequenziale e il cuoco concorrente

<img src="img/image.png" alt="Un cuoco che attende davanti ai fornelli" width="300"/>

Un cuoco **sequenziale** segue la ricetta un passo alla volta e non inizia un’attività finché la precedente non è finita. Mentre l’acqua scalda resta a guardarla. Prepariamo così una colazione:

```
Approccio sequenziale
Bollire l'acqua  (5 min) █████
Preparare il tè  (2 min)      ██
Tostare il pane  (3 min)        ███
Cuocere le uova  (4 min)           ████
                         |-------------| 14 minuti
```

Un cuoco **concorrente** nota che molte attività sono soprattutto **attesa** (l’acqua che scalda, il pane nel tostapane) e sfrutta quei tempi morti:

```
Approccio concorrente (sempre un solo cuoco)
Bollire l'acqua  █████
Tostare il pane  ███          ← mentre l'acqua scalda
Cuocere le uova    ████       ← mentre il pane tosta
Preparare il tè       ██      ← quando l'acqua bolle
                 |-------| circa 7 minuti
```

Il cuoco è sempre **uno solo**: non lavora più in fretta, ma non resta mai fermo ad aspettare. È esattamente ciò che fa un processore con un solo core quando esegue un programma concorrente.

## 2.2 In cucina: preparare una cena

Immagina di preparare pasta, sugo e una torta in forno, con una sola persona (te) e un solo fornello.

1. Metti l’acqua sul fuoco. Mentre scalda **non resti a fissarla**: tagli le cipolle.
2. Ogni tanto lanci un’occhiata alla pentola per vedere se bolle.
3. Imposti il **timer del forno** a 40 minuti e ti dedichi ad altro: quando suona, interrompi ciò che fai.
4. Se suona il telefono mentre mescoli il sugo, decidi cosa è più urgente.
5. Quando arrivano amici, qualcuno ti aiuta: ora ci sono **più persone che lavorano davvero nello stesso momento**.

Ogni passaggio ha un corrispondente tecnico:

| Vita quotidiana | Concetto informatico |
| --- | --- |
| Fissare la pentola senza fare altro | **Attesa attiva**: si resta bloccati senza produrre nulla |
| Guardare la pentola ogni tanto | **Polling**: controllo periodico di una condizione |
| Timer del forno che suona | **Interrupt**: è l’evento ad avvisare |
| Lasciare un lavoro a metà per rispondere al telefono | **Preemption** e **context switch** |
| Decidere cosa è più urgente | **Priorità** |
| Un solo fornello per due cuochi | **Risorsa condivisa** da usare uno alla volta (**mutua esclusione**) |
| Più cuochi con fornelli separati | **Parallelismo** |
| Il cuoco che passa il piatto al cameriere | **Comunicazione** tramite una **coda** |
| “Quando il sugo è pronto, avvisami” | **Sincronizzazione** con un segnale (**semaforo**) |

Nei capitoli successivi ognuno di questi concetti diventerà una tecnica concreta di programmazione.

## 2.3 Altri scenari quotidiani

**Guidare**: tieni la strada (attività periodica ad alta priorità), controlli gli specchietti (polling), senti un clacson (interrupt), ascolti la radio (attività a bassa priorità). Se il navigatore ti distrae troppo dalla strada, hai un problema di priorità e di deadline mancata.

**Studiare con il telefono accanto**: ogni notifica è un interrupt. Il costo non sta solo nei secondi persi, ma nel **context switch**: per riprendere il lavoro devi ricostruire il contesto mentale. Anche nei sistemi informatici un cambio di contesto costa tempo e memoria, quindi troppi interrupt o troppi task *peggiorano* le prestazioni.

**Il semaforo stradale** è un meccanismo di sincronizzazione: regola l’accesso a una risorsa condivisa (l’incrocio). Senza di esso si verifica una collisione, cioè una **race condition**. Se quattro auto arrivano insieme a un incrocio senza precedenza e ciascuna aspetta che le altre passino, nessuna si muove: è un **deadlock**.

**La mensa della scuola**: la fila è una coda FIFO, il cassiere è una risorsa condivisa, se il cassiere ha un solo registratore di cassa il collo di bottiglia determina il throughput di tutto il sistema.

**Al lavoro**: scrivi un documento, ma intanto arrivano email e riunioni. Calendario e promemoria decidono che cosa fare e quando, come lo **scheduler** di un sistema operativo.

### Polling e interrupt nella vita reale

| Situazione | Polling (controllo periodico) | Interrupt (avviso) |
| --- | --- | --- |
| Posta | Aprire la cassetta ogni ora per vedere se c’è qualcosa | Il postino suona il campanello |
| Email | Aggiornare la casella ogni minuto | Notifica push sul telefono |
| Cucina | Controllare il pollo sulla griglia ogni 5 minuti | Il timer del forno suona quando il pane è pronto |
| Sorveglianza | Un vigilante che ispeziona la porta a ogni giro | Un sensore di allarme che scatta all’apertura |

Il polling ha senso quando l’evento è frequente o quando un controllo costa poco. L’interrupt conviene quando l’evento è raro, urgente o breve e rischieresti di non vederlo.

## 2.4 Multitasking umano e multitasking di un computer

Le analogie aiutano, ma hanno dei limiti. Il cervello non esegue davvero due compiti impegnativi nello stesso momento: **alterna l’attenzione**, proprio come una CPU a core singolo, e ogni cambio ha un costo.

| Caratteristica | Persona | Computer |
| --- | --- | --- |
| Risorsa limitata | Attenzione, energia mentale | Tempo di CPU, memoria |
| Priorità | Le urgenze (sicurezza) vengono prima | Attività e interrupt ad alta priorità |
| Non bloccarsi | Fare altro mentre si aspetta | Attese non bloccanti, interrupt |
| Costo del cambio | Bisogna “rientrare” nel compito | Context switch: salvataggio e ripristino dei registri |
| Strumenti di supporto | Timer, calendari, promemoria | Timer hardware, scheduler |
| Errori tipici | Distrazione, dimenticanze, sovraccarico | Eventi persi, deadline mancate, overhead eccessivo |

**Vantaggi** del multitasking: si sfrutta meglio il tempo, ci si adatta agli imprevisti, si risponde agli eventi urgenti.
**Rischi**: troppe attività contemporanee causano distrazione, errori e stress. Allo stesso modo troppe attività o troppi interrupt in un computer portano overhead, comportamenti difficili da prevedere e bug.

## 2.5 Cosa insegnano queste analogie

- Nessuna di queste attività “gira” sempre: la maggior parte del tempo si **attende un evento**. Attendere in modo intelligente è il cuore della programmazione concorrente.
- La concorrenza senza regole produce incidenti (collisioni, deadlock): per questo servono **protocolli di sincronizzazione**.
- Il multitasking ha un costo (il cambio di contesto) e un limite (le risorse realmente condivise).

## Best practice

- Quando progetti, prova a “recitare” il sistema: assegna a ogni compagno il ruolo di un task e osserva dove si bloccano a vicenda.
- Per ogni risorsa unica (un fornello, una stampante, un bus di comunicazione) chiediti: *chi può usarla? può essere usata da due attività insieme?*

## Tip & trick

- Disegna uno **schema a corsie** (swimlane) con una riga per attività e il tempo sull’asse orizzontale: è il modo più rapido per vedere sovrapposizioni e conflitti.

## Esercizi

1. ★ Descrivi con un’analogia a tua scelta (non tra quelle viste) polling, interrupt e priorità.
2. ★ Per la “cena” del [paragrafo 2.2](#22-in-cucina-preparare-una-cena) disegna uno schema a corsie con tre attività: acqua, sugo, torta. Indica dove avviene polling e dove l’interrupt.
3. ★★ Trova nella tua giornata scolastica un esempio di deadlock e proponi una regola per evitarlo.
4. ★★ Spiega perché aggiungere più cuochi a una cucina con un solo fornello non migliora le prestazioni oltre un certo punto, collegando la risposta al concetto di risorsa condivisa.

## Quiz di autovalutazione 2

**2.1** Nell’analogia della cucina, il timer del forno che suona corrisponde a:

- A) un mutex
- B) un interrupt
- C) un’attesa attiva
- D) un deadlock

**2.2** Un solo fornello usato da due cuochi corrisponde a:

- A) una risorsa condivisa da proteggere con un mutex
- B) un task periodico
- C) un watchdog
- D) un vettore di interrupt

**2.3** Controllare la pentola ogni minuto per vedere se l’acqua bolle è l’analogo di:

- A) DMA
- B) context switch
- C) polling
- D) preemption

**2.4** Più cuochi, ciascuno con il proprio fornello, che lavorano nello stesso istante rappresentano:

- A) concorrenza su singolo core
- B) un super-loop
- C) un’inversione di priorità
- D) parallelismo

<details>
<summary>Soluzioni del quiz</summary>

- **2.1 – B)** Un interrupt.
- **2.2 – A)** Una risorsa condivisa da proteggere con un mutex.
- **2.3 – C)** Polling.
- **2.4 – D)** Parallelismo.

</details>

---

[← Introduzione alla programmazione concorrente](01-introduzione-alla-concorrenza.md) · [Indice del modulo](README.md) · [La concorrenza nei sistemi embedded: bare metal e RTOS →](03-concorrenza-nei-sistemi-embedded.md)
