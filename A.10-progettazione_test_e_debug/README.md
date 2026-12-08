# A.10 – Progettare, testare e fare debug

*Un metodo per passare dai requisiti ai task, verificare che le scadenze siano rispettate, osservare il sistema in funzione e provarlo: Rate Monotonic Analysis, watchdog, tracing, test e consumi.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 13 – Progettare, testare e fare debug di sistemi concorrenti](01-progettazione-test-debug.md) |
| **Esercitazione** | [esercizi del capitolo](01-progettazione-test-debug.md#esercizi) · [quiz di autovalutazione](01-progettazione-test-debug.md#quiz-di-autovalutazione-13) |
| **Materiale** | ESP32 DevKit V1 (o simulatore Wokwi), LED, resistenze da 220 Ω, pulsanti, un analizzatore logico o un oscilloscopio (facoltativi) |

## Obiettivi

- Seguire un metodo per passare dai requisiti ai task.
- Verificare la schedulabilità con un calcolo semplice.
- Usare watchdog, strumenti di tracing e tecniche di test adatte al tempo reale.

## Contenuti

**[Capitolo 13 – Progettare, testare e fare debug di sistemi concorrenti](01-progettazione-test-debug.md)**

- [13.1 Dal requisito ai task: un metodo in sei passi](01-progettazione-test-debug.md#131-dal-requisito-ai-task-un-metodo-in-sei-passi)
- [13.2 Una verifica di schedulabilità: Rate Monotonic Analysis](01-progettazione-test-debug.md#132-una-verifica-di-schedulabilità-rate-monotonic-analysis)
- [13.3 Watchdog: l’ultima rete di sicurezza](01-progettazione-test-debug.md#133-watchdog-lultima-rete-di-sicurezza)
- [13.4 Strumenti di osservazione](01-progettazione-test-debug.md#134-strumenti-di-osservazione)
- [13.5 Strategie di test](01-progettazione-test-debug.md#135-strategie-di-test)
- [13.6 Consumi: dormire bene](01-progettazione-test-debug.md#136-consumi-dormire-bene)
- [13.7 Checklist di revisione di un firmware concorrente](01-progettazione-test-debug.md#137-checklist-di-revisione-di-un-firmware-concorrente)

## Esempi

Gli esempi di codice sono nel testo del capitolo: copiali nell’IDE di Arduino o in un progetto Wokwi e provali prima di svolgere gli esercizi.

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.

---

[⬅ A.09 – Parallelismo reale](../A.09-parallelismo_reale/README.md) · [Indice del corso](../README.md) · [A.11 – Progetto finale ➡](../A.11-progetto_finale/README.md)
