# A.07 – I problemi della concorrenza

*I difetti tipici dei programmi concorrenti, come riconoscerli e come evitarli: race condition, atomicità, deadlock, inversione di priorità, starvation e livelock.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 10 – I problemi della concorrenza: race condition, deadlock, inversione di priorità, starvation](01-problemi-della-concorrenza.md) |
| **Esercitazione** | [esercizi del capitolo](01-problemi-della-concorrenza.md#esercizi) · [quiz di autovalutazione](01-problemi-della-concorrenza.md#quiz-di-autovalutazione-10) |
| **Materiale** | ESP32 DevKit V1 (o simulatore Wokwi), LED, resistenze da 220 Ω, pulsanti |

## Obiettivi

- Riconoscere e spiegare i difetti tipici dei sistemi concorrenti: race condition, deadlock, inversione di priorità, starvation e livelock.
- Capire che cos’è un’operazione **atomica** e come la garantiscono l’hardware e il linguaggio.
- Applicare le contromisure corrette: mutex, ordine dei lock, timeout, priority inheritance.
- Leggere i sintomi di un bug concorrente.

## Contenuti

**[Capitolo 10 – I problemi della concorrenza: race condition, deadlock, inversione di priorità, starvation](01-problemi-della-concorrenza.md)**

- [10.1 Race condition (corsa critica)](01-problemi-della-concorrenza.md#101-race-condition-corsa-critica)
- [10.2 Atomicità](01-problemi-della-concorrenza.md#102-atomicità)
- [10.3 Deadlock (stallo)](01-problemi-della-concorrenza.md#103-deadlock-stallo)
- [10.4 Inversione di priorità](01-problemi-della-concorrenza.md#104-inversione-di-priorità)
- [10.5 Starvation e livelock](01-problemi-della-concorrenza.md#105-starvation-e-livelock)
- [10.6 Altre insidie tipiche dei firmware concorrenti](01-problemi-della-concorrenza.md#106-altre-insidie-tipiche-dei-firmware-concorrenti)
- [10.7 Tecniche di prevenzione](01-problemi-della-concorrenza.md#107-tecniche-di-prevenzione)
- [10.8 Sintomi e diagnosi](01-problemi-della-concorrenza.md#108-sintomi-e-diagnosi)

## Esempi

Gli esempi di codice sono nel testo del capitolo: copiali nell’IDE di Arduino o in un progetto Wokwi e provali prima di svolgere gli esercizi.

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.

---

[⬅ A.06 – Comunicazione e sincronizzazione tra task](../A.06-comunicazione_tra_task/README.md) · [Indice del corso](../README.md) · [A.08 – I problemi classici di sincronizzazione ➡](../A.08-problemi_classici/README.md)
