# Modulo 1 – Introduzione alla programmazione concorrente

*Guida al modulo: che cos’è la programmazione concorrente, come la usiamo ogni giorno e come si applica ai sistemi embedded, dal super-loop agli RTOS, con esempi, best practice, tip & trick, esercizi e quiz di autovalutazione.*

Perché un programma dovrebbe fare “più cose insieme”? Il modulo parte da un’introduzione generale e dalle situazioni della vita quotidiana, poi affronta in modo completo la concorrenza nei **sistemi embedded**, sia **bare metal** (polling, interrupt, macchine a stati) sia con **RTOS** (FreeRTOS). I **sistemi con sistema operativo** (Linux) sono solo accennati: processi e thread sono l’argomento dei moduli successivi.

---

## Struttura della cartella

```
A.01-introduzione_alla_programmazione_concorrente/
├── README.md                 ← sei qui: indice del modulo
├── 01-…md … 13-…md           ← GUIDA in 13 capitoli
├── img/                      ← immagini usate nei capitoli
├── esempi/                   ← sketch Arduino: 3 LED con i quattro approcci
└── esercizi/                 ← esercitazioni di laboratorio con template e soluzioni
```

---

## 📘 Guida

### Parte 1 – Introduzione generale

| # | Capitolo | Argomenti principali | Esempi |
| --- | --- | --- | --- |
| 1 | [Introduzione alla programmazione concorrente](01-introduzione-alla-concorrenza.md) | Sequenziale e concorrente, concorrenza vs parallelismo, non determinismo, i tre mondi (vita quotidiana, embedded, sistemi operativi), vantaggi, cenni ai problemi di sincronizzazione, lessico | – |
| 2 | [Multitasking nella vita quotidiana](02-multitasking-vita-quotidiana.md) | Cuoco sequenziale e concorrente, analogie per polling, interrupt, priorità, mutua esclusione, code; limiti del multitasking umano | – |

### Parte 2 – Sistemi embedded: bare metal e RTOS

| # | Capitolo | Argomenti principali | Esempi |
| --- | --- | --- | --- |
| 3 | [La concorrenza nei sistemi embedded](03-concorrenza-nei-sistemi-embedded.md) | Microcontrollori e firmware, vincoli dei sistemi embedded, il problema di `delay()`, bare metal e RTOS, mappa delle tecniche | [`01_led_sequenziale.ino`](esempi/01_led_sequenziale.ino) |
| 4 | [Super-loop e polling](04-polling-e-super-loop.md) | `millis()` non bloccante, debounce, latenza del ciclo, responsività, caso di studio: irrigazione intelligente | [`02_led_polling.ino`](esempi/02_led_polling.ino) |
| 5 | [Interrupt](05-interrupt.md) | Meccanismo, sorgenti su Arduino Uno, regole per le ISR, `volatile`, sezioni critiche, interrupt da timer, polling o interrupt | [`03_led_interrupt.ino`](esempi/03_led_interrupt.ino), [`03_led_interrupt_essenziale.ino`](esempi/03_led_interrupt_essenziale.ino), [`03_interrupt_task_separati.ino`](esempi/03_interrupt_task_separati.ino) |
| 6 | [Multitasking cooperativo e macchine a stati](06-multitasking-cooperativo-fsm.md) | FSM, scheduler a tabella, task come oggetti, libreria TaskScheduler, cooperativo vs preemptive | – |
| 7 | [Introduzione agli RTOS (FreeRTOS)](07-rtos-freertos.md) | Task, stati, priorità, tick, strategie di scheduling, `vTaskDelayUntil`, FreeRTOS su Uno ed ESP32 | [`04_led_rtos.ino`](esempi/04_led_rtos.ino) |
| 8 | [Comunicazione e sincronizzazione tra task](08-comunicazione-sincronizzazione.md) | Code, semafori, mutex, notifiche, event group, pattern gatekeeper | – |
| 9 | [I problemi della concorrenza](09-problemi-della-concorrenza.md) | Race condition, atomicità, deadlock e condizioni di Coffman, inversione di priorità, starvation, livelock; produttore–consumatore, lettori–scrittori, filosofi, barbiere con FreeRTOS; prevenzione e diagnosi | – |
| 10 | [Parallelismo reale](10-parallelismo-reale.md) | Dual core ESP32, spinlock, DMA, double buffering, legge di Amdahl, cenni sul parallelismo nei PC | – |
| 11 | [Progettare, testare e fare debug](11-progettazione-test-debug.md) | Dai requisiti ai task, Rate Monotonic Analysis, watchdog, tracing, test, consumi, checklist | – |
| 12 | [Progetto finale](12-progetto-finale.md) | Centralina di monitoraggio ambientale con allarme su ESP32 | – |
| 13 | [Soluzioni dei quiz](13-soluzioni-quiz.md) | Risposte e griglia di autovalutazione | – |

### Sistemi con sistema operativo

Nel modulo ne trovi solo un cenno ([paragrafo 1.4](01-introduzione-alla-concorrenza.md#nei-sistemi-con-sistema-operativo-cenni), con richiami nei capitoli 7 e 10). Processi e thread su Linux, con i relativi strumenti di sincronizzazione, sono trattati in dettaglio nei moduli successivi del corso (vedi l’[indice del corso](../README.md)).

### Come usare la guida

**Percorso consigliato**

```
Cap. 1–2   Introduzione generale e vita quotidiana  → che cos'è la concorrenza
Cap. 3     Sistemi embedded                         → perché un firmware è concorrente
Cap. 4–6   Bare metal                               → polling, interrupt, FSM (Arduino Uno)
Cap. 7–9   RTOS                                     → task, sincronizzazione, problemi (ESP32)
Cap. 10–11 Parallelismo e progettazione             → multicore, DMA, test, debug
Cap. 12    Progetto finale                          → tutto insieme
```

1. Leggi i capitoli 1–2 per le idee di base.
2. Studia il capitolo 3 e prova l’esempio `01`; poi studia il capitolo 4, prova l’esempio `02` e svolgi gli approcci 1 e 2 dell’esercitazione ES01.
3. Studia i capitoli 5–6, prova gli esempi `03` e svolgi l’approccio 3 di ES01.
4. Studia il capitolo 7, prova l’esempio `04` e svolgi l’approccio 4 di ES01.
5. Prosegui con i capitoli 8–12.

**Struttura di ogni capitolo**

- **Obiettivi**: cosa saprai fare al termine.
- **Contenuti ed esempi**: teoria breve, codice commentato, schemi.
- **Best practice** e **Tip & trick**: regole d’oro e scorciatoie dell’esperienza.
- **Esercizi**: a difficoltà crescente (★ base, ★★ intermedio, ★★★ avanzato).
- **Quiz di autovalutazione**: quattro domande a scelta multipla; le risposte sono nel [capitolo 13](13-soluzioni-quiz.md).

**Hardware e strumenti consigliati**

- Arduino Uno (ATmega328P, 8 bit, un solo core) per i capitoli sul polling e sugli interrupt.
- ESP32 classico o ESP32-S3 (due core, FreeRTOS integrato) per gli RTOS e il parallelismo reale.
- In alternativa il simulatore online [Wokwi](https://wokwi.com) (vedi [guida al setup](esempi/WOKWI_SETUP.md)) o una scheda STM32 / Raspberry Pi Pico.
- LED, pulsanti, resistenze, un sensore analogico (potenziometro o LDR), un buzzer, un display.

**Prerequisiti**: linguaggio C/C++ di base, uso delle porte digitali e analogiche, conoscenza elementare di un’architettura a microprocessore.

---

## 💻 Esempi ed esercitazioni

- **[Esempi](esempi/README.md)**: lo stesso compito (tre LED con periodi diversi) risolto in quattro modi, più il [setup del simulatore Wokwi](esempi/WOKWI_SETUP.md).
- **[ES01 – Sistema di controllo LED](esercizi/ES01-SistemaControlloLED/README.md)**: esercitazione guidata con template, soluzioni e test hardware per i quattro approcci (capitoli 3–7).

### Progetti Wokwi di riferimento

| Progetto | Argomento |
| --- | --- |
| [Arduino TASK](https://wokwi.com/projects/423168989470781441) | Multitasking cooperativo con `millis()` |
| [Led task mini](https://wokwi.com/projects/357812590739230721) | Task minimale |
| [OOP-Led task](https://wokwi.com/projects/357819864002560001) | Task come oggetti |
| [FSM_Pulsante_OOP_v10](https://wokwi.com/projects/422171332361372673) | Pulsante come macchina a stati, a oggetti |
| [My OOP-Leds_Pulsanti3](https://wokwi.com/projects/422167806095033345) | LED e pulsanti a oggetti |
| [My_Led_Pulsanti_task](https://wokwi.com/projects/387463839792162817) | LED e pulsanti come task |
| [GestioneParcheggio_Task_OOP](https://wokwi.com/projects/423301259081486337) | Caso di studio: gestione di un parcheggio |

---

## Per approfondire

- *Mastering the FreeRTOS Real Time Kernel* (guida gratuita di Richard Barry, sul sito di FreeRTOS).
- Documentazione ufficiale di **FreeRTOS** e di **ESP-IDF** (sezioni su task, code, semafori, SMP).
- Qing Li, Caroline Yao, *Real-Time Concepts for Embedded Systems*.
- Elecia White, *Making Embedded Systems*.
- Per esperimenti senza hardware: simulatore **Wokwi** per Arduino, ESP32 e Raspberry Pi Pico.

---

[⬅ Indice del corso](../README.md) · [Modulo 2 – Dal programma al processo ➡](../B.01-dal_programma_al_processo/)
