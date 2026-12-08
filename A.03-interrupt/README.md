# A.03 – Interrupt

*L’hardware avvisa il programma quando succede qualcosa: routine di servizio (ISR), `volatile`, sezioni critiche, interrupt da timer e il confronto con il polling.*

| | |
| --- | --- |
| **Teoria** | [Capitolo 6 – Interrupt](01-interrupt.md) |
| **Esempi** | [`01_led_interrupt_essenziale.ino`](esempi/01_led_interrupt_essenziale.ino) · [`02_led_interrupt.ino`](esempi/02_led_interrupt.ino) · [`03_interrupt_task_separati.ino`](esempi/03_interrupt_task_separati.ino) · [`04_interrupt_pulsanti.ino`](esempi/04_interrupt_pulsanti.ino) · [`05_coda_eventi_isr.ino`](esempi/05_coda_eventi_isr.ino) · [`06_parametri_loop_isr.ino`](esempi/06_parametri_loop_isr.ino) |
| **Esercitazione** | [esercizi del capitolo](01-interrupt.md#esercizi) · [quiz di autovalutazione](01-interrupt.md#quiz-di-autovalutazione-6) · [ES01 – Approccio 3: interrupt hardware](../A.01-introduzione_alla_programmazione_concorrente/esercizi/ES01-SistemaControlloLED/README.md#-approccio-3-interrupt-hardware) |
| **Materiale** | ESP32 DevKit V1 (o simulatore Wokwi), LED, resistenze da 220 Ω, pulsanti |

## Obiettivi

- Spiegare come funziona un interrupt a livello hardware e software.
- Scrivere ISR corrette e brevi.
- Condividere dati tra ISR e programma principale senza errori.
- Far comunicare ISR e `loop()` in entrambe le direzioni: contatori di eventi, coda circolare, parametri coerenti.

## Contenuti

**[Capitolo 6 – Interrupt](01-interrupt.md)**

- [6.1 Il meccanismo](01-interrupt.md#61-il-meccanismo)
- [6.2 Primo esempio: pulsante con interrupt](01-interrupt.md#62-primo-esempio-pulsante-con-interrupt)
- [6.3 Regole d’oro per scrivere ISR](01-interrupt.md#63-regole-doro-per-scrivere-isr)
- [6.4 Sezioni critiche e dati condivisi](01-interrupt.md#64-sezioni-critiche-e-dati-condivisi)
- [6.5 Interrupt da timer: attività periodiche precise](01-interrupt.md#65-interrupt-da-timer-attività-periodiche-precise)
- [6.6 La comunicazione tra ISR e `loop()`](01-interrupt.md#66-la-comunicazione-tra-isr-e-loop)
- [6.7 Polling o interrupt?](01-interrupt.md#67-polling-o-interrupt)

## Esempi

| Sketch | Che cosa mostra |
| --- | --- |
| [`01_led_interrupt_essenziale.ino`](esempi/01_led_interrupt_essenziale.ino) | Tre LED comandati da un interrupt da timer: la versione minima, da usare come punto di partenza |
| [`02_led_interrupt.ino`](esempi/02_led_interrupt.ino) | Lo stesso esempio commentato in dettaglio |
| [`03_interrupt_task_separati.ino`](esempi/03_interrupt_task_separati.ino) | ISR brevi che segnalano un evento e lavoro svolto nel `loop()` |
| [`04_interrupt_pulsanti.ino`](esempi/04_interrupt_pulsanti.ino) | Due pulsanti con interrupt: `FALLING` e contatore di pressioni, `CHANGE` e durata della pressione, debounce nell’ISR, nessuna pressione persa anche con un `loop()` lento |
| [`05_coda_eventi_isr.ino`](esempi/05_coda_eventi_isr.ino) | Dall’ISR al `loop()`: ogni fronte dei pulsanti diventa un evento con il suo istante in una coda circolare senza sezioni critiche; con un `loop()` lento gli eventi aspettano nella coda (par. 6.6) |
| [`06_parametri_loop_isr.ino`](esempi/06_parametri_loop_isr.ino) | Dal `loop()` all’ISR: due parametri di un PWM generato dal timer, passati con e senza sezione critica; l’ISR conta le coppie incoerenti (par. 6.4 e 6.6) |

Il circuito è lo stesso per tutti gli esempi della parte A: vedi il [setup del simulatore Wokwi](../A.01-introduzione_alla_programmazione_concorrente/esempi/WOKWI_SETUP.md) e il [confronto tra i quattro approcci](../A.01-introduzione_alla_programmazione_concorrente/esempi/README.md).

## Come svolgere l’esercitazione

1. Leggi il capitolo e prova gli esempi.
2. Svolgi gli esercizi in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato.
3. Rispondi al quiz senza guardare il testo, poi controlla le soluzioni in fondo al capitolo.
4. Realizza l’**approccio 3** (interrupt hardware) dell’esercitazione [ES01 – Sistema di controllo LED](../A.01-introduzione_alla_programmazione_concorrente/esercizi/ES01-SistemaControlloLED/README.md).

---

[⬅ A.02 – Super-loop e polling](../A.02-polling_e_super_loop/README.md) · [Indice del corso](../README.md) · [A.04 – Macchine a stati e multitasking cooperativo ➡](../A.04-FSM_e_multitasking_cooperativo/README.md)
