# A.02 – Super-loop e polling

*Il codice bloccante e i problemi che causa; il super-loop con `millis()`, il debounce del pulsante, la latenza del ciclo e un caso di studio completo. Poi la comunicazione tra task: i modelli, gli strumenti e la loro realizzazione nel super-loop.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 4 – Super-loop e polling](01-polling-e-super-loop.md) · [Capitolo 5 – La comunicazione tra task](02-comunicazione-tra-task.md) |
| **Esempi** | [`01_led_polling.ino`](esempi/01_led_polling.ino) · [`02`](esempi/02_bloccante_vs_non_bloccante.ino) · [`03`](esempi/03_debounce.ino) · [`04`](esempi/04_tempo_di_ciclo.ino) · [`05`](esempi/05_seriale_non_bloccante.ino) · [`06`](esempi/06_quattro_attivita.ino) · [`07`](esempi/07_irrigazione.ino) · [`08`](esempi/08_ultimo_valore_e_eventi.ino) · [`09`](esempi/09_coda_circolare.ino) · [`10`](esempi/10_custode_seriale.ino) |
| **Esercitazione** | [esercizi di laboratorio 01–08](esercizi/README.md) · esercizi e quiz dei capitoli [4](01-polling-e-super-loop.md#esercizi) ([quiz](01-polling-e-super-loop.md#quiz-di-autovalutazione-4)) e [5](02-comunicazione-tra-task.md#esercizi) ([quiz](02-comunicazione-tra-task.md#quiz-di-autovalutazione-5)) · [ES01 – Approccio 2: polling non bloccante](../A.01-introduzione_alla_programmazione_concorrente/esercizi/ES01-SistemaControlloLED/README.md#-approccio-2-polling-non-bloccante-millis) |
| **Materiale** | ESP32 DevKit V1 (o simulatore Wokwi), LED, resistenze da 220 Ω, pulsanti, un potenziometro o una LDR |

## Obiettivi

- Descrivere l’architettura **super-loop** e il **polling**.
- Riconoscere il **codice bloccante**, anche quando è nascosto in una funzione di libreria, e spiegare i problemi che causa.
- Scrivere attività periodiche non bloccanti con `millis()`.
- Calcolare la latenza peggiore di un super-loop e riconoscerne i limiti.
- Capire perché i task devono comunicare e distinguere comunicazione, sincronizzazione e mutua esclusione.
- Conoscere i due modelli di comunicazione (memoria condivisa e scambio di messaggi) e gli strumenti che li realizzano.
- Realizzare in un super-loop una variabile con un solo scrittore, un flag o contatore di eventi, una coda circolare e un custode della seriale.

## Contenuti

**[Capitolo 4 – Super-loop e polling](01-polling-e-super-loop.md)**

- [5.1 L’architettura super-loop](01-polling-e-super-loop.md#41-larchitettura-super-loop)
- [5.2 Il problema del codice bloccante](01-polling-e-super-loop.md#42-il-problema-del-codice-bloccante)
- [5.3 Polling non bloccante con `millis()`](01-polling-e-super-loop.md#43-polling-non-bloccante-con-millis)
- [5.4 Il debounce del pulsante](01-polling-e-super-loop.md#44-il-debounce-del-pulsante)
- [5.5 Quanto è reattivo un super-loop?](01-polling-e-super-loop.md#45-quanto-è-reattivo-un-super-loop)
- [5.6 Aggiungere attività al super-loop](01-polling-e-super-loop.md#46-aggiungere-attività-al-super-loop)
- [5.7 Pro e contro](01-polling-e-super-loop.md#47-pro-e-contro)
- [5.8 Caso di studio: un sistema di irrigazione intelligente](01-polling-e-super-loop.md#48-caso-di-studio-un-sistema-di-irrigazione-intelligente)

**[Capitolo 5 – La comunicazione tra task](02-comunicazione-tra-task.md)**

- [5.1 Perché i task devono comunicare](02-comunicazione-tra-task.md#51-perché-i-task-devono-comunicare)
- [5.2 Due modelli: memoria condivisa e scambio di messaggi](02-comunicazione-tra-task.md#52-due-modelli-memoria-condivisa-e-scambio-di-messaggi)
- [5.3 Sincrona o asincrona, bloccante o no](02-comunicazione-tra-task.md#53-sincrona-o-asincrona-bloccante-o-no)
- [5.4 Un modello da ricordare: produttore e consumatore](02-comunicazione-tra-task.md#54-un-modello-da-ricordare-produttore-e-consumatore)
- [5.5 Gli strumenti: una panoramica](02-comunicazione-tra-task.md#55-gli-strumenti-una-panoramica)
- [5.6 Che cosa può andare storto (cenni)](02-comunicazione-tra-task.md#56-che-cosa-può-andare-storto-cenni)
- [5.7 Progettare la comunicazione: un esempio](02-comunicazione-tra-task.md#57-progettare-la-comunicazione-un-esempio)
- [5.8 La comunicazione nel super-loop](02-comunicazione-tra-task.md#58-la-comunicazione-nel-super-loop)

## Esempi

| Sketch | Che cosa mostra |
| --- | --- |
| [`01_led_polling.ino`](esempi/01_led_polling.ino) | “Blink without delay”: ogni LED ha il proprio timer e lampeggia con il proprio periodo |
| [`02_bloccante_vs_non_bloccante.ino`](esempi/02_bloccante_vs_non_bloccante.ino) | Le stesse tre attività con `delay()` e con `millis()`: periodo reale del LED e pressioni del pulsante perse (par. 4.2–4.3) |
| [`03_debounce.ino`](esempi/03_debounce.ino) | Pressioni contate con e senza debounce: i rimbalzi dei contatti si vedono sul monitor seriale (par. 4.4) |
| [`04_tempo_di_ciclo.ino`](esempi/04_tempo_di_ciclo.ino) | Durata minima, media e massima del `loop()` e giri al secondo, con e senza un’attività lenta (par. 4.5) |
| [`05_seriale_non_bloccante.ino`](esempi/05_seriale_non_bloccante.ino) | Comandi dal monitor seriale letti carattere per carattere, confrontati con `Serial.readString()` (par. 4.2) |
| [`06_quattro_attivita.ino`](esempi/06_quattro_attivita.ino) | Un super-loop con quattro attività indipendenti e periodi diversi (par. 4.6) |
| [`07_irrigazione.ino`](esempi/07_irrigazione.ino) | Il caso di studio completo con LCD I²C, pompa, buzzer e pulsante; circuito Wokwi in [`07_irrigazione_diagram.json`](esempi/07_irrigazione_diagram.json) (par. 4.8) |
| [`08_ultimo_valore_e_eventi.ino`](esempi/08_ultimo_valore_e_eventi.ino) | L’ultima misura in una `struct` con un solo scrittore; gli eventi del pulsante con un flag o con un contatore: con il flag le pressioni ravvicinate si perdono (par. 5.8) |
| [`09_coda_circolare.ino`](esempi/09_coda_circolare.ino) | Produttore e consumatore collegati da una coda circolare non bloccante: dimensione del buffer, dati persi, occupazione massima (par. 5.4 e 5.8) |
| [`10_custode_seriale.ino`](esempi/10_custode_seriale.ino) | Tre task che scrivono messaggi di log, direttamente o attraverso un custode della seriale: tempo di ciclo massimo a confronto (par. 5.8) |

Il circuito è lo stesso per tutti gli esempi della parte A: vedi il [setup del simulatore Wokwi](../A.01-introduzione_alla_programmazione_concorrente/esempi/WOKWI_SETUP.md) e il [confronto tra i quattro approcci](../A.01-introduzione_alla_programmazione_concorrente/esempi/README.md).

## Come svolgere l’esercitazione

1. Leggi il capitolo 4 e prova gli esempi 01–07, poi il capitolo 5 con gli esempi 08–10.
2. Svolgi gli [esercizi di laboratorio](esercizi/README.md) e quelli del capitolo in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.
4. Realizza l’**approccio 2** (polling non bloccante) dell’esercitazione [ES01 – Sistema di controllo LED](../A.01-introduzione_alla_programmazione_concorrente/esercizi/ES01-SistemaControlloLED/README.md).

---

[⬅ A.01 – Introduzione alla programmazione concorrente](../A.01-introduzione_alla_programmazione_concorrente/README.md) · [Indice del corso](../README.md) · [A.03 – Interrupt ➡](../A.03-interrupt/README.md)
