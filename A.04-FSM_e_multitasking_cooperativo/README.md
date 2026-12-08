# A.04 – Macchine a stati e multitasking cooperativo

*Le attività fatte di più passi diventano macchine a stati finiti; più macchine a stati convivono grazie a uno scheduler cooperativo a tabella, scritto a mano o con la libreria TaskScheduler.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 7 – Multitasking cooperativo e macchine a stati](01-multitasking-cooperativo-fsm.md) |
| **Esercitazione** | [esercizi del capitolo](01-multitasking-cooperativo-fsm.md#esercizi) · [quiz di autovalutazione](01-multitasking-cooperativo-fsm.md#quiz-di-autovalutazione-7) |
| **Materiale** | ESP32 DevKit V1 (o simulatore Wokwi), LED, resistenze da 220 Ω, pulsanti, un buzzer |

## Obiettivi

- Trasformare sequenze temporizzate in **macchine a stati finiti (FSM)** non bloccanti.
- Costruire un piccolo **scheduler cooperativo** a tabella.
- Capire limiti e vantaggi del multitasking cooperativo rispetto a quello preemptive.

## Contenuti

**[Capitolo 7 – Multitasking cooperativo e macchine a stati](01-multitasking-cooperativo-fsm.md)**

- [7.1 Il problema delle sequenze](01-multitasking-cooperativo-fsm.md#71-il-problema-delle-sequenze)
- [7.2 Macchina a stati finiti (FSM)](01-multitasking-cooperativo-fsm.md#72-macchina-a-stati-finiti-fsm)
- [7.3 Uno scheduler cooperativo a tabella](01-multitasking-cooperativo-fsm.md#73-uno-scheduler-cooperativo-a-tabella)
- [7.4 Task come oggetti](01-multitasking-cooperativo-fsm.md#74-task-come-oggetti)
- [7.5 Librerie pronte: TaskScheduler](01-multitasking-cooperativo-fsm.md#75-librerie-pronte-taskscheduler)
- [7.6 Cooperativo e preemptive a confronto](01-multitasking-cooperativo-fsm.md#76-cooperativo-e-preemptive-a-confronto)

## Esempi

Gli esempi di codice sono nel testo del capitolo: copiali nell’IDE di Arduino o in un progetto Wokwi e provali prima di svolgere gli esercizi.

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.

---

[⬅ A.03 – Interrupt](../A.03-interrupt/README.md) · [Indice del corso](../README.md) · [A.05 – Introduzione agli RTOS: FreeRTOS ➡](../A.05-rtos/README.md)
