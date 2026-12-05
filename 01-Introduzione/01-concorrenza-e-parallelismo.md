# Capitolo 1 – Concorrenza e parallelismo: concetti di base

> [Indice](README.md) · [Multitasking nella vita quotidiana →](02-multitasking-vita-quotidiana.md)

## Obiettivi

- Distinguere **concorrenza** e **parallelismo**.
- Riconoscere perché un firmware reale è quasi sempre concorrente.
- Conoscere il lessico di base: task, ISR, contesto, scheduler, latenza, jitter, deadline.

## 1.1 Due parole spesso confuse

**Concorrenza** è la capacità di un sistema di gestire più attività i cui intervalli di esecuzione si sovrappongono nel tempo. Non richiede più processori: una CPU può alternare rapidamente le attività dando l’impressione che avanzino insieme. È un problema di *struttura* del programma.

**Parallelismo** è l’esecuzione *effettivamente simultanea* di più attività su più unità di calcolo (core, coprocessori, periferiche hardware). È un problema di *risorse di esecuzione*.

| Aspetto | Concorrenza | Parallelismo |
| --- | --- | --- |
| Idea chiave | Gestire più cose “contemporaneamente” | Eseguire più cose nello stesso istante |
| Hardware minimo | Anche un solo core | Almeno due unità di calcolo |
| Obiettivo | Reattività, struttura, gestione degli eventi | Prestazioni, throughput |
| Esempio MCU | ATmega328P: loop + interrupt | ESP32: un task per core |
| Rischi tipici | Race condition, deadlock | Gli stessi, più la coerenza tra core |

Un sistema può essere concorrente senza essere parallelo (Arduino Uno), parallelo senza essere concorrente nel senso stretto (due core che eseguono ciascuno un unico calcolo indipendente), oppure entrambe le cose (ESP32 con molti task su due core).

## 1.2 Perché nei microcontrollori serve la concorrenza

Un MCU vive immerso nel mondo fisico, dove gli eventi arrivano quando vogliono:

- un pulsante viene premuto;
- un sensore ha un nuovo campione;
- un byte arriva dalla seriale o dal Wi-Fi;
- un motore deve essere pilotato con tempi precisi;
- il display va aggiornato, il watchdog va servito…

Tutte queste attività hanno **scadenze** e **frequenze** diverse. Il firmware deve rispondere a ciascuna entro un tempo accettabile, senza che l’una blocchi le altre.

## 1.3 Lessico essenziale

- **Task (o thread)**: attività con un proprio flusso di esecuzione e un proprio stack.
- **ISR (Interrupt Service Routine)**: funzione eseguita dall’hardware in risposta a un evento, che interrompe il flusso normale.
- **Contesto**: l’insieme dei registri e dello stato necessari per riprendere un’attività (program counter, stack pointer, registri di CPU).
- **Context switch**: salvataggio del contesto di un’attività e ripristino di quello di un’altra.
- **Scheduler**: componente che decide quale attività eseguire.
- **Latenza**: tempo tra l’evento e l’inizio della risposta.
- **Jitter**: variazione di quella latenza (o del periodo di un’attività) da una volta all’altra.
- **Deadline**: istante entro cui l’attività deve completarsi.
- **Sistema real-time**: la correttezza dipende anche dal *quando* arriva il risultato. È **hard** se mancare una deadline è un guasto (airbag, freni ABS) e **soft** se degrada soltanto la qualità (streaming audio, interfaccia grafica).

## 1.4 Il primo problema: `delay()`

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

Il pulsante viene controllato una volta ogni 2 secondi: una pressione breve va persa. La CPU non sta lavorando, **sta aspettando**. Questo è il problema che la programmazione concorrente risolve: *usare il tempo di attesa di un’attività per far progredire le altre*.

> 💻 Prova: [`esempi/01_led_sequenziale.ino`](esempi/01_led_sequenziale.ino) fa lampeggiare tre LED con `delay()`. Osserva che i LED non lampeggiano in modo indipendente ma **a turno**: ciascuno si riaccende solo quando gli altri hanno finito, cioè ogni 1,7 s (la somma di tutte le attese).

### Sequenziale e concorrente a confronto

Prendiamo tre attività, ognuna fatta di un breve lavoro della CPU (`█`) seguito da una lunga attesa (`·`), per esempio di un sensore o di una periferica.

```
Sequenziale (una attività dopo l'altra, la CPU aspetta durante le attese)
A: ██······
B:         ██······
C:                 ██······
   |-------------------------| tempo totale = somma di tutto

Concorrente (mentre A aspetta, la CPU porta avanti B e C)
A: ██······
B:   ██······
C:     ██······
   |-----------| tempo totale ≈ attesa più lunga + lavoro
```

Con una sola CPU non si lavora mai su due attività nello stesso istante: si **sovrappongono le attese**. Ecco perché la concorrenza è utile anche su un microcontrollore a un solo core.

## 1.5 Che cosa rende speciali i sistemi embedded

Un PC esegue programmi generici con un sistema operativo che fa da intermediario. Un microcontrollore esegue di solito **un solo firmware**, scritto per un compito preciso e collegato direttamente al mondo fisico. Ne derivano vincoli specifici.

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

## 1.6 La mappa delle tecniche: dal bare metal all’RTOS

Il corso segue un percorso a difficoltà crescente. Ogni tecnica risolve un limite della precedente e ne introduce di nuovi.

| Tecnica | Idea | Chi decide cosa eseguire | Capitolo | Esempio |
| --- | --- | --- | --- | --- |
| **Sequenziale** con `delay()` | Una cosa dopo l’altra | Nessuno: l’ordine è fisso | 1 | [`01_led_sequenziale.ino`](esempi/01_led_sequenziale.ino) |
| **Polling / super-loop** con `millis()` | Controllo ciclico “è ora?” | Il `loop()` | 3 | [`02_led_polling.ino`](esempi/02_led_polling.ino) |
| **Interrupt** | L’hardware avvisa quando succede qualcosa | L’hardware (controller degli interrupt) | 4 | [`03_led_interrupt.ino`](esempi/03_led_interrupt.ino) |
| **Cooperativo / FSM** | Attività spezzate in stati, ciascuna cede il controllo | Uno scheduler a tabella | 5 | – |
| **RTOS** (preemptive) | Task indipendenti con priorità | Il kernel | 6–7 | [`04_led_rtos.ino`](esempi/04_led_rtos.ino) |
| **Parallelismo reale** | Più core, DMA, periferiche autonome | Hardware e kernel SMP | 9 | – |

Le prime tre righe e la quarta sono dette **bare metal**: il firmware gira direttamente sull’hardware, senza sistema operativo, e la concorrenza è costruita a mano dal programmatore. Con un **RTOS** un piccolo kernel si occupa di alternare i task e offre strumenti di sincronizzazione già pronti.

Le stesse idee si ritrovano nei sistemi operativi dei PC, che vedrai nei moduli successivi:

| Microcontrollore | Sistema operativo general purpose |
| --- | --- |
| ISR (Interrupt Service Routine) | Gestore di interrupt del kernel, segnali |
| Task FreeRTOS | Thread (`pthread`, `java.lang.Thread`) |
| `vTaskDelay()` | `sleep()` |
| Scheduler dell’RTOS | Scheduler di Linux o Windows |
| Coda FreeRTOS | Pipe, message queue, `BlockingQueue` |
| Semaforo e mutex FreeRTOS | `sem_wait()`/`sem_post()`, `pthread_mutex_lock()`, `synchronized` |

> 🛠 Esercitazione di laboratorio collegata: [ES01 – Sistema di controllo LED](esercizi/ES01-SistemaControlloLED/README.md) realizza lo stesso progetto con i quattro approcci.

## Best practice

- Ragiona per **eventi e scadenze**, non per sequenze di istruzioni.
- Prima di scrivere codice, elenca le attività del sistema con **periodo**, **deadline** e **priorità**.
- Evita le attese attive (`delay()`, cicli vuoti) in tutto ciò che non sia un semplice test.

## Tip & trick

- Una tabella “attività / evento che la attiva / tempo massimo di risposta” disegnata prima del codice vale più di mille righe di debug.
- Se non riesci a spiegare a parole *chi aspetta chi*, il programma ha già un problema di concorrenza nascosto.

## Esercizi

1. ★ Elenca almeno cinque attività concorrenti presenti in un distributore automatico di bevande e per ciascuna indica se è periodica o guidata da un evento.
2. ★ Per ognuno dei seguenti sistemi dì se sono necessari concorrenza, parallelismo o entrambi: termostato domestico, drone quadricottero, cancello automatico, lettore MP3.
3. ★★ Prendi il codice del paragrafo 1.4 e misura con l’oscilloscopio (o il monitor seriale) per quanto tempo una pressione del pulsante può restare non rilevata.
4. ★★ Classifica ciascuna delle attività dell’esercizio 1 come hard o soft real-time e motiva la scelta.

## Quiz di autovalutazione 1

**1.1** Quale affermazione descrive meglio la differenza tra concorrenza e parallelismo?

- A) Sono sinonimi
- B) La concorrenza riguarda la gestione di più attività con tempi sovrapposti, il parallelismo la loro esecuzione simultanea su più unità di calcolo
- C) Il parallelismo richiede sempre un sistema operativo, la concorrenza no
- D) La concorrenza è possibile solo con più core

**1.2** Un ATmega328P ha un solo core. Può eseguire un programma concorrente?

- A) No, serve almeno un dual-core
- B) Sì, ma solo usando un RTOS
- C) Sì, alternando le attività nel tempo (concorrenza senza parallelismo)
- D) Sì, ma solo con gli interrupt disabilitati

**1.3** Perché `delay()` è problematico in un sistema che deve gestire più eventi?

- A) Blocca la CPU in attesa e impedisce di servire le altre attività
- B) Consuma troppa memoria RAM
- C) Disabilita sempre gli interrupt
- D) Non è preciso al microsecondo

**1.4** Che cos’è il jitter?

- A) Il tempo di avvio del microcontrollore
- B) La frequenza massima del clock
- C) Il numero di task presenti nel sistema
- D) La variazione della latenza o del periodo di un’attività rispetto al valore nominale

---

[Indice](README.md) · [Multitasking nella vita quotidiana →](02-multitasking-vita-quotidiana.md)
