# Modulo 1 – Introduzione alla programmazione concorrente

*Guida al corso: programmazione concorrente sui microcontrollori, dal super-loop agli RTOS, con esempi, best practice, tip & trick, esercizi e quiz di autovalutazione.*

Perché un programma dovrebbe fare “più cose insieme”? Come ci riesce un microcontrollore con un solo core? Il modulo parte dalle analogie della vita quotidiana e arriva agli RTOS, passando per polling, interrupt e macchine a stati.

---

## Struttura della cartella

```
01-Introduzione/
├── README.md                 ← sei qui: indice del modulo
├── 01-…md … 12-…md           ← GUIDA: concorrenza sui microcontrollori (12 capitoli)
├── T01-…md … T03-…md         ← TEORIA GENERALE: concorrenza su PC (Python, Java, C)
├── img/                      ← immagini usate nei capitoli
├── esempi/                   ← sketch Arduino: 3 LED con i quattro approcci
└── esercizi/                 ← esercitazioni di laboratorio con template e soluzioni
```

---

## 📘 Guida: programmazione concorrente sui microcontrollori

| # | Capitolo | Argomenti principali | Esempi |
| --- | --- | --- | --- |
| 1 | [Concorrenza e parallelismo](01-concorrenza-e-parallelismo.md) | Concorrenza vs parallelismo, lessico (task, ISR, latenza, jitter, deadline), il problema di `delay()`, sistemi embedded, mappa delle tecniche | [`01_led_sequenziale.ino`](esempi/01_led_sequenziale.ino) |
| 2 | [Multitasking nella vita quotidiana](02-multitasking-vita-quotidiana.md) | Cuoco sequenziale e concorrente, analogie per polling, interrupt, priorità, mutex, code; limiti del multitasking umano | – |
| 3 | [Super-loop e polling](03-polling-e-super-loop.md) | `millis()` non bloccante, debounce, latenza del ciclo, responsività, caso di studio: irrigazione intelligente | [`02_led_polling.ino`](esempi/02_led_polling.ino) |
| 4 | [Interrupt](04-interrupt.md) | Meccanismo, sorgenti su Arduino Uno, regole per le ISR, `volatile`, sezioni critiche, interrupt da timer, polling o interrupt | [`03_led_interrupt.ino`](esempi/03_led_interrupt.ino), [`03_led_interrupt_essenziale.ino`](esempi/03_led_interrupt_essenziale.ino), [`03_interrupt_task_separati.ino`](esempi/03_interrupt_task_separati.ino) |
| 5 | [Multitasking cooperativo e macchine a stati](05-multitasking-cooperativo-fsm.md) | FSM, scheduler a tabella, task come oggetti, libreria TaskScheduler, cooperativo vs preemptive | – |
| 6 | [Introduzione agli RTOS (FreeRTOS)](06-rtos-freertos.md) | Task, stati, priorità, tick, strategie di scheduling, `vTaskDelayUntil`, FreeRTOS su Uno ed ESP32 | [`04_led_rtos.ino`](esempi/04_led_rtos.ino) |
| 7 | [Comunicazione e sincronizzazione tra task](07-comunicazione-sincronizzazione.md) | Code, semafori, mutex, notifiche, event group, pattern gatekeeper | – |
| 8 | [I problemi classici](08-problemi-classici.md) | Race condition, deadlock, inversione di priorità, starvation, livelock, diagnosi | – |
| 9 | [Parallelismo reale](09-parallelismo-reale.md) | Dual core ESP32, spinlock, DMA, double buffering, legge di Amdahl | – |
| 10 | [Progettare, testare e fare debug](10-progettazione-test-debug.md) | Dai requisiti ai task, Rate Monotonic Analysis, watchdog, tracing, test, consumi, checklist | – |
| 11 | [Progetto finale](11-progetto-finale.md) | Centralina di monitoraggio ambientale con allarme su ESP32 | – |
| 12 | [Soluzioni dei quiz](12-soluzioni-quiz.md) | Risposte commentate e griglia di autovalutazione | – |

### Come usare la guida

**Percorso consigliato**

```
Cap. 1-2  Concetti e intuizione          → perché serve la concorrenza
Cap. 3-5  Bare metal                     → polling, interrupt, FSM (Arduino Uno)
Cap. 6-8  RTOS                           → task, sincronizzazione, problemi classici (ESP32)
Cap. 9-10 Parallelismo e progettazione   → multicore, DMA, test, debug
Cap. 11   Progetto finale                → tutto insieme
```

1. Leggi i capitoli 1–2 per le idee di base.
2. Prova gli esempi `01` e `02` e studia il capitolo 3; svolgi gli approcci 1 e 2 dell’esercitazione ES01.
3. Studia i capitoli 4–5, prova gli esempi `03` e svolgi l’approccio 3 di ES01.
4. Studia il capitolo 6, prova l’esempio `04` e svolgi l’approccio 4 di ES01.
5. Prosegui con i capitoli 7–11 e, se vuoi il punto di vista dei PC, con la teoria generale.

**Struttura di ogni capitolo**

- **Obiettivi**: cosa saprai fare al termine.
- **Contenuti ed esempi**: teoria breve, codice commentato, schemi.
- **Best practice** e **Tip & trick**: regole d’oro e scorciatoie dell’esperienza.
- **Esercizi**: a difficoltà crescente (★ base, ★★ intermedio, ★★★ avanzato).
- **Quiz di autovalutazione**: quattro domande a scelta multipla; le risposte sono nel [capitolo 12](12-soluzioni-quiz.md).

**Hardware e strumenti consigliati**

- Arduino Uno (ATmega328P, 8 bit, un solo core) per i capitoli sul polling e sugli interrupt.
- ESP32 classico o ESP32-S3 (due core, FreeRTOS integrato) per gli RTOS e il parallelismo reale.
- In alternativa il simulatore online [Wokwi](https://wokwi.com) (vedi [guida al setup](esempi/WOKWI_SETUP.md)) o una scheda STM32 / Raspberry Pi Pico.
- LED, pulsanti, resistenze, un sensore analogico (potenziometro o LDR), un buzzer, un display.

**Prerequisiti**: linguaggio C/C++ di base, uso delle porte digitali e analogiche, conoscenza elementare di un’architettura a microprocessore.

---

## 📗 Teoria generale (PC e sistemi operativi)

Gli stessi concetti visti dal lato dei computer general purpose, con esempi in Python, Java e C. Servono da ponte verso i moduli su processi e thread.

1. [T01 – Concetti fondamentali](T01-concetti-fondamentali.md): sequenziale vs concorrente, vantaggi e sfide, modelli di esecuzione
2. [T02 – Architetture hardware](T02-architetture-hardware.md): multi-core, SMT, cache, NUMA, GPU
3. [T03 – Problematiche](T03-problematiche.md): race condition, deadlock, starvation, livelock, atomicità, priority inversion, problemi classici

---

## 💻 Esempi ed esercitazioni

- **[Esempi](esempi/README.md)**: lo stesso compito (tre LED con periodi diversi) risolto in quattro modi, più il [setup del simulatore Wokwi](esempi/WOKWI_SETUP.md).
- **[ES01 – Sistema di controllo LED](esercizi/ES01-SistemaControlloLED/README.md)**: esercitazione guidata con template, soluzioni e test hardware per i quattro approcci (capitoli 1–6).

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

[⬅ Indice del corso](../README.md) · [Modulo 2 – Processi Linux ➡](../02-Processi-Linux/README.md)
