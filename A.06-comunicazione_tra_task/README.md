# A.06 – Comunicazione e sincronizzazione tra task

*Gli strumenti dell’RTOS per far collaborare i task senza variabili globali: code, semafori, mutex e notifiche dirette.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 9 – Comunicazione e sincronizzazione tra task: code, semafori, mutex](01-comunicazione-sincronizzazione.md) |
| **Esercitazione** | [esercizi del capitolo](01-comunicazione-sincronizzazione.md#esercizi) · [quiz di autovalutazione](01-comunicazione-sincronizzazione.md#quiz-di-autovalutazione-9) |
| **Materiale** | ESP32 DevKit V1 (o simulatore Wokwi), LED, resistenze da 220 Ω, pulsanti, un sensore analogico |

## Obiettivi

- Distinguere **comunicare** e **coordinarsi**.
- Usare code, semafori, mutex e notifiche di FreeRTOS.
- Collegare ISR e task con il pattern dell’elaborazione differita.

## Contenuti

**[Capitolo 9 – Comunicazione e sincronizzazione tra task: code, semafori, mutex](01-comunicazione-sincronizzazione.md)**

- [9.1 Perché servono strumenti dedicati](01-comunicazione-sincronizzazione.md#91-perché-servono-strumenti-dedicati)
- [9.2 Code: il pattern produttore–consumatore](01-comunicazione-sincronizzazione.md#92-code-il-pattern-produttoreconsumatore)
- [9.3 Semaforo binario: dall’ISR al task](01-comunicazione-sincronizzazione.md#93-semaforo-binario-dallisr-al-task)
- [9.4 Mutex: mutua esclusione](01-comunicazione-sincronizzazione.md#94-mutex-mutua-esclusione)
- [9.5 Notifiche dirette ai task](01-comunicazione-sincronizzazione.md#95-notifiche-dirette-ai-task)
- [9.6 Quale strumento scelgo?](01-comunicazione-sincronizzazione.md#96-quale-strumento-scelgo)

## Esempi

Gli esempi di codice sono nel testo del capitolo: copiali nell’IDE di Arduino o in un progetto Wokwi e provali prima di svolgere gli esercizi.

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.

---

[⬅ A.05 – Introduzione agli RTOS: FreeRTOS](../A.05-rtos/README.md) · [Indice del corso](../README.md) · [A.07 – I problemi della concorrenza ➡](../A.07-problemi_della_concorrenza/README.md)
