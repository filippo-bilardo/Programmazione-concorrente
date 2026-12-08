# A.01 – Introduzione alla programmazione concorrente

*Che cos’è la concorrenza, come la usiamo ogni giorno e perché il firmware di un microcontrollore è quasi sempre concorrente. Si chiude con il primo, ingenuo, programma che fa “più cose insieme” con `delay()`.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 1 – Introduzione alla programmazione concorrente](01-introduzione-alla-concorrenza.md) · [Capitolo 2 – Multitasking nella vita quotidiana](02-multitasking-vita-quotidiana.md) · [Capitolo 3 – La concorrenza nei sistemi embedded: bare metal e RTOS](03-concorrenza-nei-sistemi-embedded.md) |
| **Esempi** | [`01_led_sequenziale.ino`](esempi/01_led_sequenziale.ino) |
| **Esercitazione** | [esercizi del capitolo](01-introduzione-alla-concorrenza.md#esercizi) · [quiz di autovalutazione](01-introduzione-alla-concorrenza.md#quiz-di-autovalutazione-1) · [ES01 – Approccio 1: codice sequenziale](esercizi/ES01-SistemaControlloLED/README.md#-approccio-1-codice-sequenziale-bloccante) |
| **Materiale** | ESP32 DevKit V1 (o simulatore Wokwi), LED, resistenze da 220 Ω, pulsanti |

## Obiettivi

- Capire che cosa significa “fare più cose insieme” e distinguere **concorrenza** e **parallelismo**.
- Riconoscere i tre ambiti in cui si incontra la concorrenza: la **vita quotidiana**, i **sistemi embedded** (bare metal e RTOS) e i **sistemi con sistema operativo** (PC, server, Linux), fino ai **sistemi distribuiti** su più computer in rete.
- Conoscere il lessico di base, i vantaggi della concorrenza e i problemi che introduce.
- Costruire un’intuizione solida dei meccanismi concorrenti partendo da situazioni note.
- Associare ogni situazione quotidiana al concetto informatico corrispondente.
- Riconoscere perché il firmware di un microcontrollore è quasi sempre concorrente.
- Conoscere i vincoli che rendono speciali i sistemi embedded.
- Capire perché `delay()` è il primo ostacolo da superare.
- Orientarsi tra le tecniche, dal bare metal all’RTOS, che i capitoli successivi trattano in dettaglio.
- Sapere che le attività comunicano con memoria condivisa o con scambio di messaggi (approfondito nel [capitolo 5](../A.02-polling_e_super_loop/02-comunicazione-tra-task.md)).

## Contenuti

**[Capitolo 1 – Introduzione alla programmazione concorrente](01-introduzione-alla-concorrenza.md)**

- [1.1 Fare più cose “insieme”](01-introduzione-alla-concorrenza.md#11-fare-più-cose-insieme)
- [1.2 Concorrenza e parallelismo](01-introduzione-alla-concorrenza.md#12-concorrenza-e-parallelismo)
- [1.3 Programmi sequenziali e programmi concorrenti](01-introduzione-alla-concorrenza.md#13-programmi-sequenziali-e-programmi-concorrenti)
- [1.4 Dove si incontra la concorrenza: tre mondi](01-introduzione-alla-concorrenza.md#14-dove-si-incontra-la-concorrenza-tre-mondi)
- [1.5 Perché conviene: vantaggi e costi](01-introduzione-alla-concorrenza.md#15-perché-conviene-vantaggi-e-costi)
- [1.6 I problemi di sincronizzazione (cenni)](01-introduzione-alla-concorrenza.md#16-i-problemi-di-sincronizzazione-cenni)
- [1.7 La comunicazione tra attività (cenni)](01-introduzione-alla-concorrenza.md#17-la-comunicazione-tra-attività-cenni)
- [1.8 Lessico essenziale](01-introduzione-alla-concorrenza.md#18-lessico-essenziale)
- [1.9 Il percorso della parte A](01-introduzione-alla-concorrenza.md#19-il-percorso-della-parte-a)

**[Capitolo 2 – Multitasking nella vita quotidiana](02-multitasking-vita-quotidiana.md)**

- [2.1 Il cuoco sequenziale e il cuoco concorrente](02-multitasking-vita-quotidiana.md#21-il-cuoco-sequenziale-e-il-cuoco-concorrente)
- [2.2 In cucina: preparare una cena](02-multitasking-vita-quotidiana.md#22-in-cucina-preparare-una-cena)
- [2.3 Altri scenari quotidiani](02-multitasking-vita-quotidiana.md#23-altri-scenari-quotidiani)
- [2.4 Multitasking umano e multitasking di un computer](02-multitasking-vita-quotidiana.md#24-multitasking-umano-e-multitasking-di-un-computer)
- [2.5 Cosa insegnano queste analogie](02-multitasking-vita-quotidiana.md#25-cosa-insegnano-queste-analogie)

**[Capitolo 3 – La concorrenza nei sistemi embedded: bare metal e RTOS](03-concorrenza-nei-sistemi-embedded.md)**

- [3.1 Che cos’è un sistema embedded](03-concorrenza-nei-sistemi-embedded.md#31-che-cosè-un-sistema-embedded)
- [3.2 Perché un firmware è concorrente](03-concorrenza-nei-sistemi-embedded.md#32-perché-un-firmware-è-concorrente)
- [3.3 Che cosa rende speciali i sistemi embedded](03-concorrenza-nei-sistemi-embedded.md#33-che-cosa-rende-speciali-i-sistemi-embedded)
- [3.4 Il primo problema: `delay()`](03-concorrenza-nei-sistemi-embedded.md#34-il-primo-problema-delay)
- [3.5 Bare metal e RTOS](03-concorrenza-nei-sistemi-embedded.md#35-bare-metal-e-rtos)
- [3.6 La mappa delle tecniche](03-concorrenza-nei-sistemi-embedded.md#36-la-mappa-delle-tecniche)


## Esempi

| Sketch | Che cosa mostra |
| --- | --- |
| [`01_led_sequenziale.ino`](esempi/01_led_sequenziale.ino) | Tre LED fatti lampeggiare uno dopo l’altro con `delay()`: il codice bloccante e i suoi limiti |

Il circuito è lo stesso per tutti gli esempi della parte A: vedi il [setup del simulatore Wokwi](esempi/WOKWI_SETUP.md) e il [confronto tra i quattro approcci](esempi/README.md).

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.
4. Realizza l’**approccio 1** (codice sequenziale) dell’esercitazione [ES01 – Sistema di controllo LED](esercizi/ES01-SistemaControlloLED/README.md).

## La parte A del corso

La parte A introduce la programmazione concorrente e la applica ai **sistemi embedded**, sia **bare metal** (polling, interrupt, macchine a stati) sia con un **RTOS** (FreeRTOS). Si usa sempre la stessa scheda, l’**ESP32 DevKit V1**. I sistemi con sistema operativo sono solo accennati: processi e thread sono l’argomento delle parti B e C.

È divisa in undici moduli. Ogni modulo è un’**esercitazione di laboratorio**: un capitolo di teoria, esempi da provare, esercizi a difficoltà crescente e un quiz con le soluzioni.

| Modulo | Capitolo | Argomenti | Come si usa l’ESP32 |
| --- | --- | --- | --- |
| **A.01** – [Introduzione](README.md) | 1–3 | Concorrenza e parallelismo, vita quotidiana, sistemi embedded, il problema di `delay()` | bare metal |
| **A.02** – [Super-loop e polling](../A.02-polling_e_super_loop/README.md) | 4–5 | Codice bloccante, `millis()`, debounce, latenza del ciclo; la comunicazione tra task e la sua realizzazione nel super-loop | bare metal |
| **A.03** – [Interrupt](../A.03-interrupt/README.md) | 6 | ISR, `volatile`, sezioni critiche, interrupt da timer | bare metal |
| **A.04** – [Macchine a stati e multitasking cooperativo](../A.04-FSM_e_multitasking_cooperativo/README.md) | 7 | FSM, scheduler a tabella, task come oggetti, TaskScheduler | bare metal |
| **A.05** – [RTOS: FreeRTOS](../A.05-rtos/README.md) | 8 | Task, stati, priorità, tick, `vTaskDelayUntil` | FreeRTOS |
| **A.06** – [Comunicazione tra task](../A.06-comunicazione_tra_task/README.md) | 9 | Code, semafori, mutex, notifiche | FreeRTOS |
| **A.07** – [Problemi della concorrenza](../A.07-problemi_della_concorrenza/README.md) | 10 | Race condition, atomicità, deadlock, inversione di priorità, starvation | FreeRTOS |
| **A.08** – [Problemi classici](../A.08-problemi_classici/README.md) | 11 | Produttore–consumatore, lettori–scrittori, filosofi, barbiere | FreeRTOS |
| **A.09** – [Parallelismo reale](../A.09-parallelismo_reale/README.md) | 12 | Due core, spinlock, DMA, legge di Amdahl | FreeRTOS, due core |
| **A.10** – [Progettazione, test e debug](../A.10-progettazione_test_e_debug/README.md) | 13 | Dai requisiti ai task, RMA, watchdog, tracing, test | FreeRTOS |
| **A.11** – [Progetto finale](../A.11-progetto_finale/README.md) | 14 | Centralina di monitoraggio ambientale, riepilogo delle tecniche | FreeRTOS, due core |

### Il filo conduttore: tre LED, quattro approcci

Lo stesso compito, far lampeggiare tre LED con periodi diversi, è risolto con le quattro tecniche principali: sequenziale (A.01), polling (A.02), interrupt (A.03) e FreeRTOS (A.05). Gli esempi sono nelle cartelle `esempi/` dei moduli; il [confronto tra i quattro approcci](esempi/README.md) e il [setup del simulatore Wokwi](esempi/WOKWI_SETUP.md) sono qui in A.01.

L’esercitazione [ES01 – Sistema di controllo LED](esercizi/ES01-SistemaControlloLED/README.md), con template, soluzioni e test hardware, accompagna i moduli A.01, A.02, A.03 e A.05: ogni modulo ne svolge un approccio.

### Hardware e strumenti

- **ESP32 DevKit V1** (due core a 240 MHz, 520 KB di RAM, FreeRTOS integrato) per tutti i moduli, programmata con l’Arduino IDE e il core **Arduino-ESP32 3.x**. Nei moduli A.01–A.04 la usiamo come un microcontrollore semplice (*bare metal*), dal modulo A.05 con FreeRTOS.
- In alternativa il simulatore online [Wokwi](https://wokwi.com): la [guida](esempi/WOKWI_SETUP.md) descrive il circuito comune e i pin da usare.
- LED, pulsanti, resistenze, un potenziometro o una LDR, un buzzer, un display LCD 16×2 con interfaccia I²C.

| Componente | GPIO |
| --- | --- |
| LED rosso, verde, blu | 25, 26, 27 |
| Pulsanti (verso GND, `INPUT_PULLUP`) | 18, 19 |
| Potenziometro o LDR (ADC1) | 34 |
| Buzzer | 23 |
| Pompa o relè (simulati con un LED) | 4 |
| LCD e sensori I²C | SDA 21, SCL 22 |

**Prerequisiti**: linguaggio C/C++ di base, uso delle porte digitali e analogiche, conoscenza elementare di un’architettura a microprocessore.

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

### Per approfondire

- *Mastering the FreeRTOS Real Time Kernel* (guida gratuita di Richard Barry, sul sito di FreeRTOS).
- Documentazione ufficiale di **FreeRTOS** e di **ESP-IDF** (sezioni su task, code, semafori, SMP).
- Qing Li, Caroline Yao, *Real-Time Concepts for Embedded Systems*.
- Elecia White, *Making Embedded Systems*.


---

[⬅ Indice del corso](../README.md) · [A.02 – Super-loop e polling ➡](../A.02-polling_e_super_loop/README.md)
