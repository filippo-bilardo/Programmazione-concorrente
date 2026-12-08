# A.05 – Introduzione agli RTOS: FreeRTOS

*Un piccolo kernel real-time alterna i task secondo le priorità: task, stati, tick, scheduling preemptive e periodi precisi con `vTaskDelayUntil()`.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 8 – Introduzione agli RTOS (FreeRTOS)](01-rtos-freertos.md) |
| **Esempi** | [`01_led_rtos.ino`](esempi/01_led_rtos.ino) |
| **Esercitazione** | [esercizi del capitolo](01-rtos-freertos.md#esercizi) · [quiz di autovalutazione](01-rtos-freertos.md#quiz-di-autovalutazione-8) · [ES01 – Approccio 4: FreeRTOS](../A.01-introduzione_alla_programmazione_concorrente/esercizi/ES01-SistemaControlloLED/README.md#-approccio-4-freertos) |
| **Materiale** | ESP32 DevKit V1 (o simulatore Wokwi), LED, resistenze da 220 Ω, pulsanti |

## Obiettivi

- Spiegare che cos’è un RTOS e quando conviene usarlo.
- Conoscere task, stati, priorità, tick e scheduler preemptive.
- Scrivere i primi task con FreeRTOS su ESP32.

## Contenuti

**[Capitolo 8 – Introduzione agli RTOS (FreeRTOS)](01-rtos-freertos.md)**

- [8.1 Che cos’è un RTOS](01-rtos-freertos.md#81-che-cosè-un-rtos)
- [8.2 Concetti fondamentali](01-rtos-freertos.md#82-concetti-fondamentali)
- [8.3 Primo esempio: due task su ESP32](01-rtos-freertos.md#83-primo-esempio-due-task-su-esp32)
- [8.4 Periodo preciso con `vTaskDelayUntil`](01-rtos-freertos.md#84-periodo-preciso-con-vtaskdelayuntil)
- [8.5 Scegliere le priorità](01-rtos-freertos.md#85-scegliere-le-priorità)
- [8.6 Il costo di un RTOS](01-rtos-freertos.md#86-il-costo-di-un-rtos)

## Esempi

| Sketch | Che cosa mostra |
| --- | --- |
| [`01_led_rtos.ino`](esempi/01_led_rtos.ino) | Un task FreeRTOS per ogni LED, ognuno con il proprio periodo |

Il circuito è lo stesso per tutti gli esempi della parte A: vedi il [setup del simulatore Wokwi](../A.01-introduzione_alla_programmazione_concorrente/esempi/WOKWI_SETUP.md) e il [confronto tra i quattro approcci](../A.01-introduzione_alla_programmazione_concorrente/esempi/README.md).

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.
4. Realizza l’**approccio 4** (FreeRTOS) dell’esercitazione [ES01 – Sistema di controllo LED](../A.01-introduzione_alla_programmazione_concorrente/esercizi/ES01-SistemaControlloLED/README.md).

---

[⬅ A.04 – Macchine a stati e multitasking cooperativo](../A.04-FSM_e_multitasking_cooperativo/README.md) · [Indice del corso](../README.md) · [A.06 – Comunicazione e sincronizzazione tra task ➡](../A.06-comunicazione_tra_task/README.md)
