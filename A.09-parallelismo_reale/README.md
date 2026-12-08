# A.09 – Parallelismo reale

*Quando le attività avvengono davvero nello stesso istante: i due core dell’ESP32, i nuovi rischi del vero parallelismo, il DMA e la legge di Amdahl.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 12 – Parallelismo reale: sistemi multicore, DMA e periferiche hardware](01-parallelismo-reale.md) |
| **Esercitazione** | [esercizi del capitolo](01-parallelismo-reale.md#esercizi) · [quiz di autovalutazione](01-parallelismo-reale.md#quiz-di-autovalutazione-12) |
| **Materiale** | ESP32 DevKit V1 (due core) o simulatore Wokwi |

## Obiettivi

- Distinguere il pseudo-parallelismo di un RTOS dal parallelismo vero.
- Usare i due core di un ESP32 e conoscere i rischi dell’SMP.
- Delegare lavoro all’hardware con DMA e periferiche dedicate.
- Avere un’idea di come cambia il parallelismo nei processori dei PC (cenni).

## Contenuti

**[Capitolo 12 – Parallelismo reale: sistemi multicore, DMA e periferiche hardware](01-parallelismo-reale.md)**

- [12.1 Dove c’è parallelismo vero in un microcontrollore](01-parallelismo-reale.md#121-dove-cè-parallelismo-vero-in-un-microcontrollore)
- [12.2 Due core su ESP32](01-parallelismo-reale.md#122-due-core-su-esp32)
- [12.3 Nuovi rischi con il vero parallelismo](01-parallelismo-reale.md#123-nuovi-rischi-con-il-vero-parallelismo)
- [12.4 DMA: trasferimenti senza CPU](01-parallelismo-reale.md#124-dma-trasferimenti-senza-cpu)
- [12.5 Delegare all’hardware](01-parallelismo-reale.md#125-delegare-allhardware)
- [12.6 Quanto accelera un secondo core? La legge di Amdahl](01-parallelismo-reale.md#126-quanto-accelera-un-secondo-core-la-legge-di-amdahl)
- [12.7 Il parallelismo nei PC (cenni)](01-parallelismo-reale.md#127-il-parallelismo-nei-pc-cenni)

## Esempi

Gli esempi di codice sono nel testo del capitolo: copiali nell’IDE di Arduino o in un progetto Wokwi e provali prima di svolgere gli esercizi.

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.

---

[⬅ A.08 – I problemi classici di sincronizzazione](../A.08-problemi_classici/README.md) · [Indice del corso](../README.md) · [A.10 – Progettare, testare e fare debug ➡](../A.10-progettazione_test_e_debug/README.md)
