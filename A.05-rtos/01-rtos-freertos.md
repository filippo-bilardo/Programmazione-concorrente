# Capitolo 8 – Introduzione agli RTOS (FreeRTOS)

> [← Multitasking cooperativo e macchine a stati](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md) · [Indice del modulo](README.md) · [Comunicazione e sincronizzazione tra task: code, semafori, mutex →](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)

## Obiettivi

- Spiegare che cos’è un RTOS e quando conviene usarlo.
- Conoscere task, stati, priorità, tick e scheduler preemptive.
- Scrivere i primi task con FreeRTOS su ESP32.

## 8.1 Che cos’è un RTOS

Un **Real-Time Operating System** è un piccolo kernel che offre multitasking, sincronizzazione e gestione del tempo con un comportamento **prevedibile**. “Real-time” non significa “velocissimo”, ma *deterministico*: il tempo di risposta massimo è noto e limitato.

| Caratteristica | Bare metal (super-loop) | RTOS | OS general purpose (Linux) |
| --- | --- | --- | --- |
| Footprint tipico | Minimo | Pochi KB di flash e RAM | Megabyte, richiede MMU |
| Determinismo | Alto se semplice | Alto e configurabile | Basso (salvo patch RT) |
| Concorrenza | A mano (FSM, interrupt) | Task con priorità | Processi e thread |
| Dove | Dispositivi semplici | Firmware complessi | Gateway, SBC, PC |

RTOS molto diffusi: **FreeRTOS** (integrato in ESP32 e supportato da molte MCU), Zephyr, ThreadX, RTX/CMSIS-RTOS, mbed OS.

> 🖥 **Cenno: dal task al thread.** Molti concetti di un RTOS hanno un equivalente nei sistemi operativi general purpose, che studierai nelle parti B e C del corso. Su un microcontrollore senza MMU non esistono processi protetti: i task sono, a tutti gli effetti, **thread** che condividono la stessa memoria.
>
> | FreeRTOS | Linux e sistemi general purpose |
> | --- | --- |
> | Task | Thread (`pthread`, `java.lang.Thread`) |
> | `vTaskDelay()` | `sleep()` |
> | Coda | Pipe, message queue, `BlockingQueue` |
> | Semaforo, mutex | `sem_wait()`/`sem_post()`, `pthread_mutex_lock()`, `synchronized` |
> | `xTaskCreatePinnedToCore()` | Affinità dei thread (`sched_setaffinity()`) |

## 8.2 Concetti fondamentali

- **Task**: funzione con un ciclo infinito, un proprio **stack** e una priorità. Il kernel conserva i suoi dati nel *Task Control Block* (TCB).
- **Stati**: *Running* (in esecuzione), *Ready* (pronto, ma non ha la CPU), *Blocked* (attende un evento o un timeout), *Suspended* (sospeso esplicitamente).
- **Scheduler preemptive a priorità fisse**: esegue sempre il task *Ready* a priorità più alta. Se ne diventa pronto uno più prioritario, il kernel **toglie subito** la CPU a quello in corso. A pari priorità i task si alternano con **time slicing**.
- **Tick**: interrupt periodico di sistema (tipicamente 1 ms) che scandisce i timeout e può innescare un cambio di contesto.
- **Idle task**: task a priorità minima che gira quando nessun altro è pronto; è il punto adatto per mettere la CPU in basso consumo.

La regola d’oro: **un task ben scritto passa quasi tutto il tempo in stato Blocked**, in attesa di un evento. Così la CPU resta disponibile per gli altri.

```
                 xTaskCreate()
                       │
                       ▼
   ┌──────────┐  lo scheduler lo sceglie  ┌──────────┐
   │  READY   │ ────────────────────────> │ RUNNING  │
   │ (pronto) │ <──────────────────────── │(in esec.)│
   └──────────┘  preemption / time slice  └──────────┘
        ▲                                      │
        │ evento o timeout                     │ vTaskDelay(), xQueueReceive(),
        │                                      │ xSemaphoreTake() ...
   ┌──────────┐                                │
   │ BLOCKED  │ <──────────────────────────────┘
   │(attesa)  │
   └──────────┘        vTaskSuspend() / vTaskResume() → SUSPENDED
```

### Strategie di scheduling

| Strategia | Come sceglie il prossimo task | Pro | Contro |
| --- | --- | --- | --- |
| **Cooperativa** ([capitolo 7](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md)) | Il task in esecuzione decide quando cedere | Semplice, niente race condition tra task | Un task lento blocca tutti |
| **Round-robin** (time slicing) | A turno, ciascuno per un quanto di tempo (un tick) | Equa | Non distingue l’urgente dal rinviabile |
| **A priorità con preemption** | Sempre il task pronto più prioritario, anche togliendo la CPU a chi la sta usando | Latenza bassa per i task importanti | Rischio di starvation e inversione di priorità |

FreeRTOS combina le ultime due: **preemption tra priorità diverse, round-robin tra task di pari priorità**.

```
Priorità alta  H:        ██            ██        (si sveglia ogni 10 ms e lavora poco)
Priorità bassa L:  ██████  ████████████  ██████  (viene interrotto e poi riprende)
                   ───────────────────────────────> tempo
```

## 8.3 Primo esempio: due task su ESP32

```cpp
const int LED = 25;                     // LED rosso del circuito comune

void taskLed(void *param) {
  pinMode(LED, OUTPUT);
  bool acceso = false;
  for (;;) {                            // ogni task ha un ciclo infinito
    acceso = !acceso;
    digitalWrite(LED, acceso);
    vTaskDelay(pdMS_TO_TICKS(500));     // il task passa in Blocked per 500 ms
  }
}

void taskSeriale(void *param) {
  for (;;) {
    Serial.println("Sono vivo");
    vTaskDelay(pdMS_TO_TICKS(2000));
  }
}

void setup() {
  Serial.begin(115200);
  //             funzione      nome       stack  param priorità handle
  xTaskCreate(taskLed,     "LED",     2048, NULL, 1, NULL);
  xTaskCreate(taskSeriale, "Seriale", 2048, NULL, 1, NULL);
}

void loop() {
  vTaskDelay(pdMS_TO_TICKS(1000));      // anche loop() è un task ("loopTask", priorità 1)
}
```

Note:

- Sull’ESP32 con core Arduino la dimensione dello stack è espressa in **byte**; nel FreeRTOS “vanilla” è in **parole** da 4 byte (verifica sempre la documentazione della piattaforma).
- `vTaskDelay()` mette il task in stato *Blocked* e **cede il processore** agli altri task. Sull’ESP32 anche `delay()` chiama `vTaskDelay()`; su schede senza RTOS, come l’Arduino Uno, `delay()` invece tiene occupata la CPU. Nei task scrivi sempre `vTaskDelay(pdMS_TO_TICKS(ms))`: è chiaro e funziona con ogni FreeRTOS.
- Priorità più alta = numero più grande (su FreeRTOS).

### Il FreeRTOS dell’ESP32

Il core Arduino-ESP32 contiene la versione di FreeRTOS di Espressif (ESP-IDF), adattata ai due core. Rispetto al FreeRTOS “standard” descritto nei libri ci sono alcune differenze da ricordare:

| Aspetto | FreeRTOS standard | ESP32 con core Arduino |
| --- | --- | --- |
| Avvio dello scheduler | `vTaskStartScheduler()` alla fine dell’inizializzazione | Già avviato: `setup()` e `loop()` girano nel task `loopTask` (priorità 1, core 1) |
| Dimensione dello stack in `xTaskCreate()` | In parole | In **byte** (2048 = 2 KB) |
| Tick | Configurabile | 1 ms (`configTICK_RATE_HZ` = 1000) |
| Core | Uno | Due: `xTaskCreatePinnedToCore()` sceglie su quale gira il task |
| Sezioni critiche | `taskENTER_CRITICAL()` | `taskENTER_CRITICAL(&mux)`, con uno spinlock `portMUX_TYPE` ([capitolo 6](../A.03-interrupt/01-interrupt.md#64-sezioni-critiche-e-dati-condivisi)) |
| `#include` | `FreeRTOS.h`, `task.h`… | Nessuno: tutto è già incluso dal core |

Se il `loop()` non serve, il task che lo esegue può eliminarsi con `vTaskDelete(NULL)` e liberare la sua memoria.

> 💻 Prova: [`esempi/01_led_rtos.ino`](esempi/01_led_rtos.ino) crea un task per ogni LED più un task che stampa un contatore: ogni task è un ciclo infinito con il proprio `vTaskDelay()`. Confrontalo con [`01_led_polling.ino`](../A.02-polling_e_super_loop/esempi/01_led_polling.ino): il codice di ogni task torna a essere **lineare**, come quello sequenziale, ma senza bloccare gli altri.

## 8.4 Periodo preciso con `vTaskDelayUntil`

`vTaskDelay(100)` attende 100 ms *dopo* il lavoro: se il lavoro dura 7 ms il periodo reale è 107 ms e deriva nel tempo. Per periodi fissi:

```cpp
void taskCampionamento(void *p) {
  TickType_t ultimoRisveglio = xTaskGetTickCount();
  for (;;) {
    campionaSensore();                                          // dura qualche ms
    vTaskDelayUntil(&ultimoRisveglio, pdMS_TO_TICKS(100));      // periodo esatto: 100 ms
  }
}
```

## 8.5 Scegliere le priorità

Una regola pratica è il **Rate Monotonic**: a pari importanza, più alta è la frequenza dell’attività, più alta la priorità. In generale:

| Priorità | Tipi di task | Esempi |
| --- | --- | --- |
| Alta | Controllo con scadenze strette, gestione eventi critici | Anello di controllo motore, protezione |
| Media | Elaborazione, comunicazione | Parsing di pacchetti, protocollo |
| Bassa | Interfaccia, logging, diagnostica | Display, LED di stato, log su SD |

Attenzione: un task ad alta priorità che **non si blocca mai** fa morire di fame (*starvation*) tutti quelli a priorità inferiore.

## 8.6 Il costo di un RTOS

- **RAM**: ogni task richiede stack e TCB (qualche centinaio di byte più lo stack, tipicamente 1–4 KB).
- **CPU**: ogni cambio di contesto richiede microsecondi; il tick consuma tempo anche a riposo.
- **Complessità**: compaiono problemi nuovi (race condition, deadlock, inversione di priorità).

Quando **non** serve: dispositivi semplici con poche attività lente. Quando serve: molte attività con tempi diversi, protocolli di comunicazione, stack di rete, necessità di scadenze garantite, progetti che crescono nel tempo.

## Best practice

- Ogni task ha un solo compito chiaro e un nome parlante.
- Fai bloccare i task su **eventi** (code, semafori, notifiche) piuttosto che su `vTaskDelay()` quando possibile.
- Dimensiona gli stack misurando: `uxTaskGetStackHighWaterMark(NULL)` restituisce il minimo spazio libero raggiunto.
- Mantieni poche priorità distinte (3–5): sono più facili da ragionare.

## Tip & trick

- Abilita gli stack overflow check del kernel in fase di sviluppo.
- Su ESP32 `xTaskCreatePinnedToCore()` permette di scegliere il core ([capitolo 12](../A.09-parallelismo_reale/01-parallelismo-reale.md)).
- Metti il nome del task nei log: `pcTaskGetName(NULL)`.
- Evita variabili locali grosse (buffer da 1 KB) nello stack dei task: rendile `static` o globali.

## Esercizi

1. ★ Crea tre task che fanno lampeggiare tre LED con periodi diversi. Verifica che non si disturbino a vicenda.
2. ★★ Aggiungi un task a priorità maggiore che esegue un ciclo di calcolo di 200 ms senza mai bloccarsi. Cosa accade agli altri? Poi inserisci un `vTaskDelay()` e confronta.
3. ★★ Stampa periodicamente `uxTaskGetStackHighWaterMark()` per ogni task e riduci gli stack al minimo sicuro.
4. ★★★ Realizza un task di campionamento a 100 Hz con `vTaskDelayUntil()` e misura il jitter con un pin di debug.

## Quiz di autovalutazione 8

**8.1** Che cosa caratterizza un RTOS?

- A) La velocità di clock molto elevata
- B) L’assenza di task
- C) Il comportamento temporale prevedibile (deterministico) dello scheduler
- D) L’uso obbligatorio di Linux

**8.2** In quale stato si trova un task che ha chiamato `vTaskDelay()`?

- A) Running
- B) Blocked
- C) Suspended
- D) Deleted

**8.3** In uno scheduler preemptive a priorità, che cosa accade se un task a priorità maggiore diventa Ready mentre ne sta girando uno a priorità minore?

- A) Il kernel sospende subito quello a priorità minore ed esegue quello a priorità maggiore
- B) Il nuovo task attende che quello in esecuzione finisca
- C) I due task si alternano a ogni tick
- D) Il kernel cancella il task a priorità minore

**8.4** Qual è la differenza tra `vTaskDelayUntil()` e `vTaskDelay()`?

- A) `vTaskDelayUntil()` non blocca il task
- B) `vTaskDelay()` funziona solo negli interrupt
- C) Sono identiche
- D) `vTaskDelayUntil()` mantiene un periodo fisso tra i risvegli, compensando il tempo di esecuzione del task

<details>
<summary>Soluzioni del quiz</summary>

- **8.1 – C)** Il comportamento temporale prevedibile (deterministico) dello scheduler.
- **8.2 – B)** Blocked.
- **8.3 – A)** Il kernel sospende subito quello a priorità minore ed esegue quello a priorità maggiore.
- **8.4 – D)** `vTaskDelayUntil()` mantiene un periodo fisso tra i risvegli, compensando il tempo di esecuzione del task.

</details>

---

[← Multitasking cooperativo e macchine a stati](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md) · [Indice del modulo](README.md) · [Comunicazione e sincronizzazione tra task: code, semafori, mutex →](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)
