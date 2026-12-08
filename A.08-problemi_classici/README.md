# A.08 – I problemi classici di sincronizzazione

*Quattro modelli che rappresentano famiglie di situazioni reali, risolti con FreeRTOS: produttore–consumatore, lettori–scrittori, cena dei filosofi e barbiere addormentato.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 11 – I problemi classici di sincronizzazione](01-problemi-classici.md) |
| **Esercitazione** | [esercizi del capitolo](01-problemi-classici.md#esercizi) · [quiz di autovalutazione](01-problemi-classici.md#quiz-di-autovalutazione-11) |
| **Materiale** | ESP32 DevKit V1 (o simulatore Wokwi), LED, resistenze da 220 Ω, pulsanti |

## Obiettivi

- Riconoscere nei problemi reali di un firmware i quattro **problemi classici**: produttore–consumatore, lettori–scrittori, cena dei filosofi, barbiere addormentato.
- Risolverli con gli strumenti di FreeRTOS: semafori contatori, semafori binari, mutex e code.
- Spiegare quale condizione di Coffman rompe ciascuna soluzione al deadlock dei filosofi e perché la soluzione dei lettori–scrittori può causare starvation.

## Contenuti

**[Capitolo 11 – I problemi classici di sincronizzazione](01-problemi-classici.md)**

- [11.1 Produttore–consumatore (buffer limitato)](01-problemi-classici.md#111-produttoreconsumatore-buffer-limitato)
- [11.2 Lettori–scrittori](01-problemi-classici.md#112-lettoriscrittori)
- [11.3 Cena dei filosofi](01-problemi-classici.md#113-cena-dei-filosofi)
- [11.4 Barbiere addormentato](01-problemi-classici.md#114-barbiere-addormentato)

## Esempi

Gli esempi di codice sono nel testo del capitolo: copiali nell’IDE di Arduino o in un progetto Wokwi e provali prima di svolgere gli esercizi.

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.

---

[⬅ A.07 – I problemi della concorrenza](../A.07-problemi_della_concorrenza/README.md) · [Indice del corso](../README.md) · [A.09 – Parallelismo reale ➡](../A.09-parallelismo_reale/README.md)
