# Capitolo 2 – Multitasking nella vita quotidiana

> [← Concorrenza e parallelismo: concetti di base](01-concorrenza-e-parallelismo.md) · [Indice](README.md) · [Super-loop e polling →](03-polling-e-super-loop.md)

## Obiettivi

- Costruire un’intuizione solida dei meccanismi concorrenti partendo da situazioni note.
- Associare ogni analogia alla tecnica corrispondente nei microcontrollori.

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

Il cuoco è sempre **uno solo**: non lavora più in fretta, ma non resta mai fermo ad aspettare. È esattamente ciò che fa un microcontrollore a core singolo quando esegue un programma concorrente.

## 2.2 In cucina: preparare una cena

Immagina di preparare pasta, sugo e una torta in forno, con una sola persona (te) e un solo fornello.

1. Metti l’acqua sul fuoco. Mentre scalda **non resti a fissarla**: tagli le cipolle.
2. Ogni tanto lanci un’occhiata alla pentola per vedere se bolle.
3. Imposti il **timer del forno** a 40 minuti e ti dedichi ad altro: quando suona, interrompi ciò che fai.
4. Se suona il telefono mentre mescoli il sugo, decidi cosa è più urgente.
5. Quando arrivano amici, qualcuno ti aiuta: ora ci sono **più persone che lavorano davvero nello stesso momento**.

Ogni passaggio ha un corrispondente tecnico:

| Vita quotidiana | Concetto informatico | Su microcontrollore |
| --- | --- | --- |
| Fissare la pentola senza fare altro | Attesa attiva / blocco | `delay()`, cicli di attesa |
| Guardare la pentola ogni tanto | **Polling** | Lettura periodica di un pin o di un flag nel `loop()` |
| Timer del forno che suona | **Interrupt** | ISR agganciata a timer o pin |
| Lasciare un lavoro a metà per rispondere al telefono | Preemption e context switch | Scheduler di un RTOS |
| Decidere cosa è più urgente | **Priorità** | Priorità dei task o degli interrupt |
| Un solo fornello per due cuochi | Risorsa condivisa | **Mutex** su una periferica (I²C, UART) |
| Più cuochi con fornelli separati | **Parallelismo** | Due core o periferiche con DMA |
| Il cuoco che passa il piatto al cameriere | Comunicazione tra task | **Coda** (queue) |
| “Quando il sugo è pronto, avvisami” | Sincronizzazione | **Semaforo** o notifica |

## 2.3 Altri scenari quotidiani

**Guidare**: tieni la strada (attività periodica ad alta priorità), controlli gli specchietti (polling), senti un clacson (interrupt), ascolti la radio (attività a bassa priorità). Se il navigatore ti distrae troppo dalla strada, hai un problema di priorità e di deadline mancata.

**Studiare con il telefono accanto**: ogni notifica è un interrupt. Il costo non sta solo nei secondi persi, ma nel **context switch**: per riprendere il lavoro devi ricostruire il contesto mentale. Anche nei sistemi informatici un cambio di contesto costa tempo e memoria, quindi troppi interrupt o troppi task *peggiorano* le prestazioni.

**Il semaforo stradale** è un meccanismo di sincronizzazione: regola l’accesso a una risorsa condivisa (l’incrocio). Senza di esso si verifica una collisione, cioè una **race condition**. Se quattro auto arrivano insieme a un incrocio senza precedenza e ciascuna aspetta che le altre passino, nessuna si muove: è un **deadlock**.

**La mensa della scuola**: la fila è una coda FIFO, il cassiere è una risorsa condivisa, se il cassiere ha un solo registratore di cassa il collo di bottiglia determina il throughput di tutto il sistema.

**In palestra**: l’esercizio (per esempio uno squat) è l’attività principale; lo smartwatch misura il battito e il tempo trascorso e vibra quando si supera una soglia. Il dispositivo fa da **sensore con interrupt**: non devi guardarlo di continuo, ti avvisa lui.

**In casa**: mentre prepari la cena aiuti qualcuno con i compiti e rispondi ai messaggi. Imposti un timer per la pasta così non devi ricordartene (**interrupt da timer**) e, se arriva un’emergenza, lasci tutto il resto (**priorità**).

**Al lavoro**: scrivi un documento, ma intanto arrivano email e riunioni. Calendario e promemoria decidono che cosa fare e quando, come lo **scheduler** di un sistema operativo.

### Polling e interrupt nella vita reale

| Situazione | Polling (controllo periodico) | Interrupt (avviso) |
| --- | --- | --- |
| Posta | Aprire la cassetta ogni ora per vedere se c’è qualcosa | Il postino suona il campanello |
| Email | Aggiornare la casella ogni minuto | Notifica push sul telefono |
| Cucina | Controllare il pollo sulla griglia ogni 5 minuti | Il timer del forno suona quando il pane è pronto |
| Sorveglianza | Un vigilante che ispeziona la porta a ogni giro | Un sensore di allarme che scatta all’apertura |

Il polling ha senso quando l’evento è frequente o quando un controllo costa poco. L’interrupt conviene quando l’evento è raro, urgente o breve e rischieresti di non vederlo.

## 2.4 Multitasking umano e multitasking di un microcontrollore

Le analogie aiutano, ma hanno dei limiti. Il cervello non esegue davvero due compiti impegnativi nello stesso momento: **alterna l’attenzione**, proprio come una CPU a core singolo, e ogni cambio ha un costo.

| Caratteristica | Persona | Microcontrollore |
| --- | --- | --- |
| Risorsa limitata | Attenzione, energia mentale | Tempo di CPU, RAM |
| Priorità | Le urgenze (sicurezza) vengono prima | Interrupt e task ad alta priorità |
| Non bloccarsi | Fare altro mentre si aspetta | `millis()`, interrupt, `vTaskDelay()` |
| Costo del cambio | Bisogna “rientrare” nel compito | Context switch: salvataggio e ripristino dei registri |
| Strumenti di supporto | Timer, calendari, promemoria | Timer hardware, scheduler, librerie |
| Errori tipici | Distrazione, dimenticanze, sovraccarico | Eventi persi, deadline mancate, overhead eccessivo |

**Vantaggi** del multitasking: si sfrutta meglio il tempo, ci si adatta agli imprevisti, si risponde agli eventi urgenti.
**Rischi**: troppe attività contemporanee causano distrazione, errori e stress. Allo stesso modo troppi task o troppi interrupt su un microcontrollore portano overhead, comportamenti difficili da prevedere e bug.

## 2.5 Cosa insegnano queste analogie

- Nessuna di queste attività “gira” sempre: la maggior parte del tempo si **attende un evento**. Attendere in modo intelligente è il cuore della programmazione concorrente.
- La concorrenza senza regole produce incidenti (collisioni, deadlock): per questo servono **protocolli di sincronizzazione**.
- Il multitasking ha un costo (il cambio di contesto) e un limite (le risorse realmente condivise).

## Best practice

- Quando progetti, prova a “recitare” il sistema: assegna a ogni compagno il ruolo di un task e osserva dove si bloccano a vicenda.
- Per ogni risorsa fisica unica (bus, display, EEPROM, modulo radio) chiediti: *chi può usarla? può essere usata da due attività insieme?*

## Tip & trick

- Disegna uno **schema a corsie** (swimlane) con una riga per attività e il tempo sull’asse orizzontale: è il modo più rapido per vedere sovrapposizioni e conflitti.
- Usa sempre la domanda guida: *“sto aspettando, o sto lavorando?”*. Il codice che aspetta dovrebbe cedere la CPU.

## Esercizi

1. ★ Descrivi con un’analogia a tua scelta (non tra quelle viste) polling, interrupt e priorità.
2. ★ Per la “cena” del paragrafo 2.2 disegna uno schema a corsie con tre attività: acqua, sugo, torta. Indica dove avviene polling e dove l’interrupt.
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

---

[← Concorrenza e parallelismo: concetti di base](01-concorrenza-e-parallelismo.md) · [Indice](README.md) · [Super-loop e polling →](03-polling-e-super-loop.md)
