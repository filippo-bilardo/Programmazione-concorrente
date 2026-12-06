# Capitolo 3 – La concorrenza nei sistemi embedded: bare metal e RTOS

> [← Multitasking nella vita quotidiana](02-multitasking-vita-quotidiana.md) · [Indice](README.md) · [Super-loop e polling →](04-polling-e-super-loop.md)

## Obiettivi

- Riconoscere perché il firmware di un microcontrollore è quasi sempre concorrente.
- Conoscere i vincoli che rendono speciali i sistemi embedded.
- Capire perché `delay()` è il primo ostacolo da superare.
- Orientarsi tra le tecniche, dal bare metal all’RTOS, che i capitoli successivi trattano in dettaglio.

## 3.1 Che cos’è un sistema embedded

Un **sistema embedded** (sistema “incorporato”) è un sistema di elaborazione progettato per un compito preciso e inserito in un dispositivo più grande: la scheda di controllo di una lavatrice, il termostato di casa, la centralina del motore di un’auto, il controllore di volo di un drone.

Il suo cuore è un **microcontrollore** (MCU): un unico chip che contiene CPU, memoria flash per il programma, RAM e numerose **periferiche** (porte digitali, convertitori analogico-digitali, timer, interfacce seriali). Il programma che esegue si chiama **firmware**.

| | PC con sistema operativo | Microcontrollore |
| --- | --- | --- |
| Programmi | Molti, installati e avviati dall’utente | Un solo firmware, sempre lo stesso |
| Risorse | GB di RAM, più core a GHz | Da 2 KB a pochi MB di RAM, clock da 16 a 240 MHz |
| Interfaccia | Schermo, tastiera, rete | Sensori, attuatori, pulsanti, LED, bus |
| Gestione della concorrenza | Il sistema operativo | Il programmatore o un piccolo RTOS |
| Esempi nel corso | Linux (moduli successivi) | Arduino Uno (ATmega328P), ESP32 |

## 3.2 Perché un firmware è concorrente

Un MCU vive immerso nel mondo fisico, dove gli eventi arrivano quando vogliono:

- un pulsante viene premuto;
- un sensore ha un nuovo campione;
- un byte arriva dalla seriale o dal Wi-Fi;
- un motore deve essere pilotato con tempi precisi;
- il display va aggiornato, il watchdog va servito…

Tutte queste attività hanno **scadenze** e **frequenze** diverse. Il firmware deve rispondere a ciascuna entro un tempo accettabile, senza che l’una blocchi le altre. Anche con un solo core, quindi, il firmware deve essere **concorrente**.

## 3.3 Che cosa rende speciali i sistemi embedded

| Caratteristica | Conseguenza per la concorrenza |
| --- | --- |
| **Risorse limitate**: pochi KB di RAM, clock da decine di MHz, nessuna MMU | Ogni task, stack o buffer ha un costo che si vede; niente processi separati e protetti |
| **Vincoli di tempo reale**: risposte entro tempi garantiti | Non basta che il risultato sia giusto, deve arrivare in tempo |
| **Interazione con il mondo fisico**: sensori, attuatori, bus | Gli eventi arrivano in modo asincrono e non si possono “rimandare” |
| **Affidabilità**: il dispositivo deve funzionare per anni senza assistenza | Un deadlock o uno stack overflow sono guasti, non semplici bug |
| **Consumi**: spesso a batteria | La CPU deve dormire il più possibile, quindi niente attese attive |

Per questi motivi il multitasking su microcontrollore porta tre benefici concreti:

- **Reattività**: gli eventi critici vengono serviti subito, anche mentre si svolgono attività lente.
- **Efficienza**: la CPU non resta ferma ad aspettare e, quando non c’è nulla da fare, può dormire.
- **Modularità**: ogni attività è isolata in una funzione o in un task, facile da capire, provare e modificare.

## 3.4 Il primo problema: `delay()`

Ecco il classico firmware “sequenziale”:

```cpp
const int LED = 13;
const int BTN = 2;

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(BTN, INPUT_PULLUP);
}

void loop() {
  digitalWrite(LED, HIGH);
  delay(1000);                    // la CPU resta ferma 1 s
  digitalWrite(LED, LOW);
  delay(1000);                    // ...e altri 1000 ms
  if (digitalRead(BTN) == LOW) {  // letto solo una volta ogni 2 s!
    // reazione al pulsante
  }
}
```

Il pulsante viene controllato una volta ogni 2 secondi: una pressione breve va persa. La CPU non sta lavorando, **sta aspettando**. Questo è il problema che la programmazione concorrente risolve: *usare il tempo di attesa di un’attività per far progredire le altre* (paragrafo 1.3).

> 💻 Prova: [`esempi/01_led_sequenziale.ino`](esempi/01_led_sequenziale.ino) fa lampeggiare tre LED con `delay()`. Osserva che i LED non lampeggiano in modo indipendente ma **a turno**: ciascuno si riaccende solo quando gli altri hanno finito, cioè ogni 1,7 s (la somma di tutte le attese).

## 3.5 Bare metal e RTOS

Nei sistemi embedded la concorrenza si realizza in due modi.

**Bare metal** (“sul metallo nudo”): il firmware gira direttamente sull’hardware, senza sistema operativo. La concorrenza è costruita a mano dal programmatore con tre strumenti, che vedremo in ordine:

- il **polling** in un **super-loop**: un ciclo infinito che controlla a turno se ogni attività ha qualcosa da fare;
- gli **interrupt**: l’hardware interrompe il programma quando succede qualcosa;
- le **macchine a stati** e lo **scheduler cooperativo**: ogni attività è spezzata in passi brevi che non bloccano mai.

**RTOS** (*Real-Time Operating System*): un piccolo kernel, come **FreeRTOS**, gestisce più **task**. Ogni task è scritto come un programma a sé, con un ciclo infinito; lo scheduler li alterna secondo le **priorità** e può togliere la CPU a un task in qualsiasi momento (*preemption*). L’RTOS offre inoltre strumenti di comunicazione e sincronizzazione già pronti (code, semafori, mutex) e garantisce tempi di risposta **prevedibili**.

| | Bare metal | RTOS |
| --- | --- | --- |
| Chi alterna le attività | Il programmatore (loop, interrupt, stati) | Lo scheduler del kernel |
| Multitasking | Cooperativo: ogni attività deve tornare in fretta | Preemptive a priorità |
| Memoria | Minima: uno stack condiviso | Uno stack per ogni task, più il kernel |
| Sincronizzazione | Variabili `volatile`, sezioni critiche | Code, semafori, mutex, notifiche |
| Adatto a | Dispositivi semplici, poche attività, MCU piccoli | Molte attività con tempi diversi, protocolli di rete |
| Nel corso | Arduino Uno, capitoli 4–6 | ESP32 (o Arduino Uno con FreeRTOS), capitoli 7–9 |

## 3.6 La mappa delle tecniche

Il modulo segue un percorso a difficoltà crescente. Ogni tecnica risolve un limite della precedente e ne introduce di nuovi. Lo stesso compito, far lampeggiare tre LED con periodi diversi, è risolto negli [esempi](esempi/README.md) con ciascuna tecnica.

| Tecnica | Idea | Chi decide cosa eseguire | Capitolo | Esempio |
| --- | --- | --- | --- | --- |
| **Sequenziale** con `delay()` | Una cosa dopo l’altra | Nessuno: l’ordine è fisso | 3 | [`01_led_sequenziale.ino`](esempi/01_led_sequenziale.ino) |
| **Polling / super-loop** con `millis()` | Controllo ciclico “è ora?” | Il `loop()` | 4 | [`02_led_polling.ino`](esempi/02_led_polling.ino) |
| **Interrupt** | L’hardware avvisa quando succede qualcosa | L’hardware (controller degli interrupt) | 5 | [`03_led_interrupt.ino`](esempi/03_led_interrupt.ino) |
| **Cooperativo / FSM** | Attività spezzate in stati, ciascuna cede il controllo | Uno scheduler a tabella | 6 | – |
| **RTOS** (preemptive) | Task indipendenti con priorità | Il kernel | 7–9 | [`04_led_rtos.ino`](esempi/04_led_rtos.ino) |
| **Parallelismo reale** | Più core, DMA, periferiche autonome | Hardware e kernel SMP | 10 | – |

Le prime quattro tecniche sono **bare metal**; le ultime due richiedono un RTOS o hardware con più unità di calcolo. Il capitolo 11 raccoglie il metodo per progettare, provare e fare debug di un firmware concorrente e il capitolo 12 mette tutto insieme in un progetto.

> 🛠 Esercitazione di laboratorio collegata: [ES01 – Sistema di controllo LED](esercizi/ES01-SistemaControlloLED/README.md) realizza lo stesso progetto con i quattro approcci.

## Best practice

- Prima di scrivere codice, elenca le attività del sistema con **periodo**, **deadline** e **priorità**.
- Evita le attese attive (`delay()`, cicli vuoti) in tutto ciò che non sia un semplice test.
- Scegli la tecnica più semplice che soddisfa i requisiti: un RTOS non serve per far lampeggiare un LED.

## Tip & trick

- Una tabella “attività / evento che la attiva / tempo massimo di risposta” disegnata prima del codice vale più di mille righe di debug.
- Il simulatore online [Wokwi](https://wokwi.com) permette di provare tutti gli esempi senza hardware (vedi la [guida al setup](esempi/WOKWI_SETUP.md)).

## Esercizi

1. ★ Elenca almeno cinque attività concorrenti presenti in un distributore automatico di bevande e per ciascuna indica se è periodica o guidata da un evento.
2. ★★ Classifica ciascuna delle attività dell’esercizio 1 come hard o soft real-time e motiva la scelta.
3. ★★ Prendi il codice del paragrafo 3.4 e misura con l’oscilloscopio (o il monitor seriale) per quanto tempo una pressione del pulsante può restare non rilevata.
4. ★★ Per ciascuno dei seguenti dispositivi indica se sceglieresti un firmware bare metal o un RTOS, motivando: telecomando TV, termostato connesso al Wi-Fi, giocattolo con tre LED, stazione meteo che invia dati a un server, controllore di volo di un drone.

## Quiz di autovalutazione 3

**3.1** Perché `delay()` è problematico in un sistema che deve gestire più eventi?

- A) Blocca la CPU in attesa e impedisce di servire le altre attività
- B) Consuma troppa memoria RAM
- C) Disabilita sempre gli interrupt
- D) Non è preciso al microsecondo

**3.2** Che cosa si intende per firmware *bare metal*?

- A) Un firmware che usa un RTOS
- B) Un firmware che gira direttamente sull’hardware, senza sistema operativo, con la concorrenza costruita dal programmatore
- C) Un firmware scritto in linguaggio assembly
- D) Un firmware che gira su Linux

**3.3** Quale dei seguenti è un vincolo tipico di un sistema embedded?

- A) Disporre di diversi gigabyte di RAM
- B) Dover eseguire molti programmi installati dall’utente
- C) Risorse limitate e scadenze temporali da rispettare
- D) Avere sempre un’interfaccia grafica

**3.4** In un sistema con RTOS, chi decide quale task eseguire?

- A) Il programmatore, nel `loop()`
- B) L’utente, premendo un pulsante
- C) Il controller degli interrupt
- D) Lo scheduler del kernel, in base alle priorità dei task

---

[← Multitasking nella vita quotidiana](02-multitasking-vita-quotidiana.md) · [Indice](README.md) · [Super-loop e polling →](04-polling-e-super-loop.md)
