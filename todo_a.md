# Parte A – Suggerimenti per migliorarla

Analisi della parte A (moduli A.01–A.11) dopo il passaggio all’ESP32 DevKit V1. Il criterio di riferimento è quello del corso: **ogni modulo è un’esercitazione di laboratorio** con teoria, esempi ed esercizi, né troppo carica né troppo leggera.

Le voci sono ordinate per priorità:

- **P1**: errori da correggere subito.
- **P2**: materiale mancante per fare laboratorio.
- **P3**: equilibrio tra i moduli.
- **P4**: coerenza e stile.
- **P5**: strumenti.

---

## Quadro d’insieme

| Modulo | Capitoli | Parole di teoria | Paragrafi | Blocchi di codice | Esempi `.ino` | Esercizi | Quiz | Valutazione |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| A.01 | 1–3 | ~7 200 | 20 | 1 | 1 | 15 + ES01 | 13 | Ancora carico e quasi senza codice |
| A.02 | 4–5 | ~8 200 | 16 | 12 | 10 | 15 + 8 di laboratorio | 11 | Completo, ma ora vale **due** esercitazioni: polling (cap. 4) e comunicazione (cap. 5) |
| A.03 | 6 | ~3 100 | 7 | 4 | 6 | 5 | 5 | Buono, con la comunicazione ISR ↔ `loop()` (par. 6.6); mancano esercizi di laboratorio |
| A.04 | 7 | ~1 500 | 6 | 5 | **0** | 5 | 4 | Teoria giusta, nessuno sketch |
| A.05 | 8 | ~1 800 | 6 | 2 | 1 | 4 | 4 | Un solo esempio per l’argomento più nuovo per gli studenti |
| A.06 | 9 | ~1 300 | 6 | 4 | **0** | 4 | 4 | **Troppo leggero**: cinque strumenti in poche pagine |
| A.07 | 10 | ~3 500 | 8 | 6 | **0** | 5 | 4 | **Troppo carico**: sei problemi diversi e le primitive hardware |
| A.08 | 11 | ~1 800 | 4 | 4 | **0** | 4 | 4 | Quattro problemi classici solo sulla carta |
| A.09 | 12 | ~1 500 | 7 | 1 | **0** | 4 | 4 | Poco codice per un modulo che si presta alle misure |
| A.10 | 13 | ~1 600 | 7 | 1 | **0** | 4 | 4 | Metodo valido, nessuno strumento concreto dell’ESP32 |
| A.11 | 14 + riepilogo | ~1 100 + ~4 900 | 5 | 0 | **0** | – | 4 | Il progetto parte da zero; il riepilogo è fuori formato |

Solo A.02 rispetta già lo schema «teoria + esempi + esercitazione con soluzioni». Gli altri moduli hanno in comune due problemi: gli esempi esistono solo come frammenti nel testo, e gli esercizi sono elenchi di una riga senza materiale di partenza né soluzioni.

---

## P1 – Errori da correggere subito

- [ ] **Riferimenti sbagliati negli esercizi**: i rinvii senza link non sono stati aggiornati con la rinumerazione dei capitoli.
  - ~~Cap. 6, esercizio 1: «esempio 5.2» → **6.2**~~ (corretto).
  - Cap. 7, esercizio 1: «esempio 6.2» → **7.2** (`A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md:189`).
  - Cap. 9, esercizio 1: «esempio 8.2» → **9.2** (`A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md:163`).
  - Cap. 12, esercizio 1: «esempio 10.2» → **12.2** (`A.09-parallelismo_reale/01-parallelismo-reale.md:128`).
  - Conviene trasformarli in link, così il controllo automatico li verifica.
- [ ] **Codice incompleto nel paragrafo 9.3**: lo sketch del semaforo binario non ha `loop()` e non compila. Manca anche il debounce, che invece il capitolo 6 richiede. Aggiungere `void loop() { vTaskDelete(NULL); }` e un debounce nell’ISR.
- [ ] **Frase sgrammaticata** nel cap. 9, esercizio 3: «conta le pressioni e **le accende** su un display» → «e le **mostra** sul monitor seriale (o su un LCD)».
- [ ] **Watchdog nel paragrafo 13.3**: `alimentaWatchdog()` e `registraGuasto()` sono funzioni astratte. Sull’ESP32 esistono API precise:
  - task watchdog: `esp_task_wdt_add()` e `esp_task_wdt_reset()`; nel core 3.x `esp_task_wdt_init()` vuole una `esp_task_wdt_config_t`;
  - causa del riavvio: `esp_reset_reason()`.

  Senza queste API lo studente non può svolgere gli esercizi.
- [ ] **`vTaskGetRunTimeStats()` nel paragrafo 13.4**: verificare che sia attiva nel core Arduino-ESP32 3.x, dove le statistiche di runtime possono essere disattivate. Se non lo è, proporre l’alternativa: misurare con `micros()` o portare un pin a livello alto e osservarlo con l’analizzatore logico.

---

## P2 – Materiale mancante per fare laboratorio

### Esempi `.ino` per ogni modulo

Seguire lo schema di A.02:

- numerazione da 01 a partire dal codice del capitolo;
- un `#define` per confrontare la versione sbagliata con quella corretta;
- output sul monitor seriale che rende visibile il fenomeno;
- circuito comune della parte A;
- un rimando «💻 Prova» nel paragrafo corrispondente.

| Modulo | Esempi proposti |
| --- | --- |
| A.04 | `01_semaforo_fsm` (FSM con `switch` ed `enum`, par. 7.2) · `02_scheduler_tabella` (par. 7.3) · `03_task_come_oggetti` (classi `Lampeggiatore` e `Pulsante`, par. 7.4) · `04_taskscheduler` (par. 7.5) · `05_task_lento` (un task che dura troppo ritarda tutti gli altri: misura il jitter) |
| A.05 | `02_due_task` (par. 8.3) · `03_vtaskdelayuntil` (`vTaskDelay` e `vTaskDelayUntil` a confronto: deriva del periodo misurata con `micros()`) · `04_priorita_e_starvation` (un task ad alta priorità che non si blocca mai) · `05_stack_watermark` (stack dimensionato misurando) |
| A.06 | `01_coda_sensore_display` · `02_semaforo_da_isr` (BTN1, riprende `04_interrupt_pulsanti` di A.03) · `03_mutex_seriale` (output mescolato con e senza mutex) · `04_gatekeeper` · `05_notifiche` · `06_event_group` |
| A.07 | `01_race_condition` (due task su **due core** incrementano lo stesso contatore: il risultato è sbagliato e si vede subito) · `02_atomic_e_critical` (la stessa cosa corretta con `std::atomic` e con `portENTER_CRITICAL`) · `03_deadlock` (due mutex presi in ordine opposto, rilevato con un timeout) · `04_inversione_di_priorita` (semaforo binario contro mutex con ereditarietà di priorità) |
| A.08 | Un sketch per ciascun problema classico: `01_produttore_consumatore` (semafori contatori e mutex, par. 11.1) · `02_lettori_scrittori` · `03_filosofi` (prima con deadlock, poi con ordinamento delle risorse) · `04_barbiere` |
| A.09 | `01_due_core` (par. 12.2, con `xPortGetCoreID()`) · `02_amdahl` (lo stesso calcolo su un core e su due, con lo speedup misurato e confrontato con la legge di Amdahl) · `03_periferiche_autonome` (LEDC e RMT che lavorano mentre la CPU dorme, o un trasferimento DMA) |
| A.10 | `01_task_watchdog` (un task bloccato provoca il reset; al riavvio si stampa `esp_reset_reason()`) · `02_supervisore` (par. 13.3 completo) · `03_pin_di_debug` (tracciare i task con i GPIO e l’analizzatore logico di Wokwi) · `04_light_sleep` (par. 13.6) |
| A.11 | `00_scheletro_progetto`: i task, le code e i mutex dell’architettura del par. 14.2 già dichiarati e vuoti, più un `diagram.json` Wokwi con SD, LCD, sensore e pulsante. Così la valutazione si concentra sulla concorrenza e non sul cablaggio. |

### Esercitazioni di laboratorio

- [ ] Creare `esercizi/README.md` in ogni modulo da A.03 ad A.10, con **6–8 esercizi** numerati da 01 su tre livelli, come in A.02.
- [ ] Mettere il materiale di partenza in `esercizi/materiale/` e le soluzioni in `esercizi/soluzioni/`, che resta fuori dal repository.
- [ ] Inserire in ogni modulo almeno un esercizio del tipo «trova l’errore»: uno sketch che funziona male e va diagnosticato. È il formato che rende meglio sui temi da A.06 a A.08 (race condition, deadlock, inversione di priorità).
- [ ] Inserire in ogni modulo almeno un esercizio di **misura**, che chiede di produrre una tabella di numeri: tempo di ciclo, jitter, latenza, speedup, stack libero. Oggi le misure ci sono solo in A.02.
- [ ] Dare a ogni esercizio un titolo, come in A.02 e nella parte B («Esercizio 01 – Titolo»). Gli elenchi in fondo ai capitoli restano come esercizi di ripasso, oppure vengono assorbiti dalle esercitazioni.

### ES01 – Sistema di controllo LED

- [ ] ES01 si trova in A.01, ma i suoi quattro approcci richiedono A.02, A.03 e A.05: in A.01 lo studente può svolgere solo l’approccio 1. Due possibilità:
  - **(a)** lasciarlo in A.01 come «filo conduttore» e dichiarare nel README di A.01 che ogni approccio si svolge nel modulo corrispondente;
  - **(b)** spostare ogni approccio nell’esercitazione del proprio modulo, con il template nella cartella `materiale/`.

  La (b) è più coerente con «un modulo, un’esercitazione».
- [ ] Le soluzioni degli approcci (`ES01-SistemaControlloLED/soluzione/`) sono **tracciate in git**, mentre tutte le altre soluzioni del corso sono escluse. Decidere se toglierle dal repository: la cartella si chiama `soluzione/`, non `soluzioni/`, quindi `.gitignore` non la esclude.

---

## P3 – Equilibrio tra i moduli

- [x] ~~Spostare il capitolo sulla comunicazione tra task fuori da A.01~~: ora è il capitolo 5, in A.02, con il paragrafo 5.8 e gli esempi 08–10 sul super-loop.
- [ ] **A.01 è ancora carico**: tre capitoli e circa 7 200 parole, quasi senza codice. Proposte:
  - accorciare il cap. 2 (multitasking nella vita quotidiana) e farne un’attività in classe;
  - in alternativa dividere A.01 in due esercitazioni: «concetti» (cap. 1–2) e «concorrenza sull’ESP32» (cap. 3 con ES01, approccio 1).
- [ ] **A.02 contiene due esercitazioni**: il polling (cap. 4, esempi 01–07, esercizi di laboratorio 01–08) e la comunicazione (cap. 5, esempi 08–10). Indicarlo nel README del modulo con due sessioni distinte, e preparare un’esercitazione di laboratorio anche per il cap. 5 (per esempio sul gatekeeper e sulla coda circolare).
- [ ] **A.07 è troppo carico**: race condition, atomicità con TAS/FAA/CAS, deadlock con le condizioni di Coffman, inversione di priorità, starvation e livelock, insidie, prevenzione, diagnosi. Proposte:
  - dividere in due esercitazioni: «race condition e atomicità» e «deadlock, inversione di priorità, starvation»;
  - in alternativa spostare le primitive hardware TAS/FAA/CAS in A.09, dove si parla di due core.
- [ ] **A.06 è troppo leggero**: event group e software timer sono solo nominati. Aggiungere un paragrafo con codice per ciascuno, che riprenda lo schema del paragrafo 5.7 realizzato questa volta con FreeRTOS.
- [ ] **A.08**: i problemi classici sono quattro in poco più di 1 800 parole. Va bene come quantità, ma in laboratorio regge solo con gli sketch eseguibili (vedi P2). Si può valutare di lasciare il barbiere come esercizio ★★★.
- [ ] **A.11, riepilogo** (`02-riepilogo-tecniche-embedded.md`, circa 4 900 parole) è fuori formato rispetto al resto:
  - ha una riga d’autore datata;
  - le sezioni sono numerate «1.», «2.» e non «14.x»;
  - le «Domande di autovalutazione» hanno un altro formato;
  - usa FreeRTOS «vanilla» per Cortex-M (`vTaskStartScheduler()`);
  - ripete tutta la parte A.

  Proposte: farne un’**appendice** di ripasso fuori dalla numerazione dei capitoli, togliere la riga d’autore, accorciarlo in una scheda di sintesi con rimandi ai capitoli, oppure convertire gli esempi all’ESP32.
- [ ] Indicare in ogni README di modulo la **durata stimata** (per esempio 2 × 2 ore) e i **prerequisiti**. Aiuta a vedere a colpo d’occhio i moduli fuori misura.

---

## P4 – Coerenza e stile

- [ ] **`A.01/esempi/README.md`** ha uno stile diverso dal resto del corso:
  - titoli con emoji e in inglese («Hardware Setup», «Troubleshooting», «Livello Expert»);
  - affermazioni senza fonte («80% progetti hobbistici», «Anni ’70-’80», «Sistemi enterprise»);
  - tempi di esecuzione mai misurati («~5-20 μs per iterazione»).

  Riscriverlo con il tono dei capitoli, oppure sostituire i tempi con i valori misurati da `04_tempo_di_ciclo.ino` di A.02.
- [ ] **Materiale comune della parte A**: `WOKWI_SETUP.md`, `wokwi-diagram.json` e `wokwi.toml` stanno in `A.01/esempi/`, ma servono a tutti i moduli. Valutare una guida «00» in A.01 (per esempio `A.01/00-laboratorio-esp32-e-wokwi.md`) con la piedinatura, l’installazione del core e il circuito comune. Gli altri moduli la richiamerebbero invece di ripetere i collegamenti.
- [ ] **Diagrammi Wokwi per modulo**: oggi solo `07_irrigazione` ha il proprio `diagram.json`. Per gli esempi che usano componenti fuori dal circuito comune (LCD, SD, sensori) prevedere sempre un diagramma dedicato, con lo stesso nome dello sketch.
- [ ] **Nomi delle esercitazioni**: ES01 usa «ES01-NomeCartella» con template e soluzione in sottocartelle, A.02 usa `esercizi/README.md` con `materiale/` e `soluzioni/`. Scegliere un solo schema, preferibilmente quello di A.02, che è uguale alla parte B.
- [ ] **Esercizi in fondo ai capitoli**: alcuni sono troppo vaghi per il laboratorio (per esempio cap. 9, esercizio 4: «Quali priorità scegli e perché?»). Aggiungere sempre che cosa consegnare e come verificare il risultato, come in A.02.
- [ ] **Quiz**: quattro domande per capitolo, quasi tutte di definizione. Aggiungere almeno una domanda su codice («che cosa stampa?», «dove sta l’errore?») per capitolo.

---

## P5 – Strumenti

- [ ] **Compilazione automatica**: nessuno sketch è stato compilato. Una GitHub Action con `arduino-cli compile --fqbn esp32:esp32:esp32doit-devkit-v1` su tutti gli `.ino` della parte A troverebbe subito errori come quello del par. 9.3. Le librerie si installano nella stessa azione: `LiquidCrystal I2C`, `TaskScheduler`.
- [ ] **Estrarre il codice dei capitoli**: uno script che compila anche i blocchi `cpp` completi dei capitoli (quelli con `setup()`), per tenere allineati testo ed esempi.
- [ ] **Controllo dei link** nella stessa azione, includendo i riferimenti senza link «esempio N.M» e «paragrafo N.M», che oggi sfuggono (vedi P1).
- [ ] **Wokwi CI** (`wokwi-cli`) per gli esempi principali: si fa girare lo sketch per qualche secondo e si controlla l’output seriale atteso.

---

## Ordine di lavoro consigliato

1. Correzioni P1: richiedono pochi minuti.
2. Esempi ed esercitazione di **A.04, A.05, A.06**, che seguono A.03 e sono i prossimi moduli in calendario.
3. Riorganizzazione di A.01, A.06 e A.07 (P3): conviene deciderla **prima** di scrivere gli esempi di A.06 e A.07.
4. Esempi ed esercitazioni di A.07–A.10, poi scheletro e diagramma del progetto finale A.11.
5. Riepilogo, stile e strumenti (P3–P5).
