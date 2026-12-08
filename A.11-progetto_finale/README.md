# A.11 – Progetto finale

*Una centralina di monitoraggio ambientale con allarme su ESP32 che mette insieme tutto ciò che hai studiato, e un riepilogo delle tecniche di concorrenza nei sistemi embedded.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 14 – Progetto finale: centralina di monitoraggio ambientale con allarme](01-progetto-finale.md) · [Concorrenza nei sistemi embedded: tecniche, pattern e best practice](02-riepilogo-tecniche-embedded.md) |
| **Esercitazione** | [esercizi del capitolo](01-progetto-finale.md) · [quiz di autovalutazione](01-progetto-finale.md#quiz-di-autovalutazione-14) |
| **Materiale** | ESP32 DevKit V1, sensori di temperatura e umidità, display, buzzer, scheda SD (o simulatore Wokwi) |

## Obiettivi



## Contenuti

**[Capitolo 14 – Progetto finale: centralina di monitoraggio ambientale con allarme](01-progetto-finale.md)**

- [14.1 Specifica](01-progetto-finale.md#141-specifica)
- [14.2 Architettura proposta](01-progetto-finale.md#142-architettura-proposta)
- [14.3 Fasi di sviluppo consigliate](01-progetto-finale.md#143-fasi-di-sviluppo-consigliate)
- [14.4 Criteri di valutazione](01-progetto-finale.md#144-criteri-di-valutazione)
- [14.5 Estensioni](01-progetto-finale.md#145-estensioni)

**[Concorrenza nei sistemi embedded: tecniche, pattern e best practice](02-riepilogo-tecniche-embedded.md)**

- [1. Il super-loop (foreground/background)](02-riepilogo-tecniche-embedded.md#1-il-super-loop-foregroundbackground)
- [2. Interrupt e routine di servizio (ISR)](02-riepilogo-tecniche-embedded.md#2-interrupt-e-routine-di-servizio-isr)
- [3. Macchine a stati finiti e multitasking cooperativo](02-riepilogo-tecniche-embedded.md#3-macchine-a-stati-finiti-e-multitasking-cooperativo)
- [4. Lo scheduler time-triggered](02-riepilogo-tecniche-embedded.md#4-lo-scheduler-time-triggered)
- [5. RTOS: multitasking con preemption](02-riepilogo-tecniche-embedded.md#5-rtos-multitasking-con-preemption)
- [6. Sincronizzazione e comunicazione tra task](02-riepilogo-tecniche-embedded.md#6-sincronizzazione-e-comunicazione-tra-task)
- [7. Tecniche avanzate: lock-free, DMA e multicore](02-riepilogo-tecniche-embedded.md#7-tecniche-avanzate-lock-free-dma-e-multicore)
- [8. Confronto e criteri di scelta](02-riepilogo-tecniche-embedded.md#8-confronto-e-criteri-di-scelta)
- [9. Esercizi proposti](02-riepilogo-tecniche-embedded.md#9-esercizi-proposti)
- [10. Domande di autovalutazione](02-riepilogo-tecniche-embedded.md#10-domande-di-autovalutazione)

## Esempi

Gli esempi di codice sono nel testo del capitolo: copiali nell’IDE di Arduino o in un progetto Wokwi e provali prima di svolgere gli esercizi.

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.

## Come valutare il tuo percorso

Alla fine della parte A conta le risposte corrette di tutti i quiz dei capitoli 1–14 (le soluzioni sono in fondo a ogni capitolo):

| Risposte corrette | Livello |
| --- | --- |
| 90% o più | Ottimo: sei pronto per progettare un sistema concorrente |
| 70–89% | Buono: ripassa i capitoli in cui hai sbagliato più domande |
| 50–69% | Sufficiente: rileggi i capitoli 6–11 e rifai gli esercizi ★★ |
| meno del 50% | Da rivedere: riparti dai moduli A.01–A.02 e dagli esempi pratici |

---

[⬅ A.10 – Progettare, testare e fare debug](../A.10-progettazione_test_e_debug/README.md) · [Indice del corso](../README.md) · [B.01 – Dal programma al processo ➡](../B.01-dal_programma_al_processo/README.md)
