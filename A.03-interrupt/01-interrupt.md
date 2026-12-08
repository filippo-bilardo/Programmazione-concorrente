# Capitolo 6 – Interrupt

> [← La comunicazione tra task](../A.02-polling_e_super_loop/02-comunicazione-tra-task.md) · [Indice del modulo](README.md) · [Multitasking cooperativo e macchine a stati →](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md)

## Obiettivi

- Spiegare come funziona un interrupt a livello hardware e software.
- Scrivere ISR corrette e brevi.
- Condividere dati tra ISR e programma principale senza errori.
- Far comunicare ISR e `loop()` in entrambe le direzioni: contatori di eventi, coda circolare senza sezioni critiche, parametri coerenti.

## 6.1 Il meccanismo

Un **interrupt** è un segnale hardware che chiede alla CPU di sospendere ciò che sta facendo per eseguire subito una routine di servizio (ISR). Al termine la CPU riprende dal punto in cui era stata interrotta.

Sequenza tipica:

1. Si verifica l’evento (fronte su un pin, overflow di un timer, byte ricevuto, conversione ADC completata).
2. La periferica alza una **richiesta di interrupt**.
3. La CPU termina l’istruzione in corso e **salva il contesto** (program counter, flag, registri).
4. Salta all’indirizzo indicato dalla **tabella dei vettori**.
5. Esegue l’ISR.
6. Ripristina il contesto e prosegue il programma.

Il tempo tra i punti 1 e 5 è la **latenza di interrupt**: di norma da pochi cicli di clock a qualche microsecondo, molto meno del polling.

Il controller degli interrupt gestisce priorità e annidamento (*nesting*): un interrupt a priorità più alta può interrompere un’ISR a priorità più bassa. Sull’ESP32 ogni core ha il proprio controller, con sette livelli di priorità; gli interrupt che configuriamo con le funzioni di Arduino (pin e timer) usano il livello più basso. Nei core ARM Cortex-M lo stesso compito è svolto dall’**NVIC**, mentre su microcontrollori semplici come l’ATmega328P dell’Arduino Uno durante un’ISR gli altri interrupt sono disabilitati.

```
Programma principale  ███████████▌          ▐████████████
                                 │          │
ISR                              ▐██████████▌
                                 ↑          ↑
                     evento: salva contesto  ripristina contesto e riprende
```

### Sorgenti di interrupt sull’ESP32

| Sorgente | Quando scatta | Uso tipico |
| --- | --- | --- |
| **GPIO** (qualsiasi pin) | Fronte o livello sul pin | Pulsanti, encoder, sensori con uscita digitale |
| **Timer hardware** (4, a 64 bit) | Il contatore raggiunge il valore di allarme | Attività periodiche precise, misura di tempi |
| **UART** | Byte ricevuti, buffer di trasmissione vuoto | La `Serial` di Arduino li usa internamente |
| **Touch** | Un pin capacitivo viene toccato | Tasti a sfioramento (`touchAttachInterrupt()`) |
| **Periferiche** (I²C, SPI, ADC, PWM) | Fine di un trasferimento o di una conversione | Driver di sistema, DMA ([capitolo 12](../A.09-parallelismo_reale/01-parallelismo-reale.md)) |
| **Tick di FreeRTOS** | Ogni millisecondo | Lo scheduler ([capitolo 8](../A.05-rtos/01-rtos-freertos.md)) |
| **Watchdog** | Scadenza del watchdog | Reset di sicurezza ([capitolo 13](../A.10-progettazione_test_e_debug/01-progettazione-test-debug.md)) |

A differenza dell’Arduino Uno, che ha solo due pin con interrupt esterno dedicato (2 e 3), sull’ESP32 **ogni GPIO** può generare un interrupt.

Con `attachInterrupt(digitalPinToInterrupt(pin), isr, modo)` si sceglie **quando** scatta un interrupt esterno:

| Modo | Scatta quando il pin… |
| --- | --- |
| `LOW` | è a livello basso (continua a scattare finché resta basso) |
| `CHANGE` | cambia, in entrambe le direzioni |
| `RISING` | passa da LOW a HIGH |
| `FALLING` | passa da HIGH a LOW (pressione di un pulsante con `INPUT_PULLUP`) |

## 6.2 Primo esempio: pulsante con interrupt

```cpp
const uint8_t LED = 25;
const uint8_t BTN = 18;          // sull'ESP32 qualunque GPIO può generare un interrupt

volatile bool pulsanteSegnalato = false;
volatile unsigned long ultimoIrq = 0;

void IRAM_ATTR isrPulsante() {   // ISR: brevissima! IRAM_ATTR la mette nella RAM interna
  unsigned long t = millis();
  if (t - ultimoIrq > 50) {      // debounce software
    pulsanteSegnalato = true;
    ultimoIrq = t;
  }
}

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(BTN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN), isrPulsante, FALLING);
}

void loop() {
  if (pulsanteSegnalato) {       // elaborazione "differita" nel loop
    pulsanteSegnalato = false;
    digitalWrite(LED, !digitalRead(LED));
  }
  // altre attività non bloccanti...
}
```

Nota il pattern **ISR breve + elaborazione differita**: l’ISR si limita a segnalare l’evento, il lavoro vero si fa fuori.

> 💻 Prova: [`esempi/04_interrupt_pulsanti.ino`](esempi/04_interrupt_pulsanti.ino) gestisce due pulsanti con gli interrupt. BTN1 usa `FALLING` e un **contatore** al posto del flag, così il `loop()` recupera anche le pressioni arrivate mentre era occupato; conta inoltre i rimbalzi scartati dal debounce. BTN2 usa `CHANGE` per misurare quanto dura la pressione. Con un `#define` il `loop()` si blocca per 2 s a ogni giro, eppure nessuna pressione va persa.

## 6.3 Regole d’oro per scrivere ISR

1. **Breve e veloce**: pochi microsecondi, niente cicli lunghi.
2. **Niente `delay()`**, niente `Serial.print()` lunghi, niente allocazione dinamica, niente funzioni bloccanti.
3. **`volatile`** per ogni variabile condivisa con il resto del programma, perché il compilatore non la ottimizzi tenendola in un registro.
4. **Atomicità**: l’ESP32 legge e scrive una variabile a 32 bit con una sola istruzione, ma le operazioni come `x++` (leggi, somma, scrivi), le variabili a 64 bit e le copie di **più variabili** richiedono più istruzioni: un’ISR può intervenire a metà ([paragrafo 6.4](#64-sezioni-critiche-e-dati-condivisi)).
5. **`IRAM_ATTR`**: sull’ESP32 il codice sta nella memoria flash, che a volte non è leggibile (per esempio mentre si scrive nella flash). Le ISR vanno quindi messe nella RAM interna con `IRAM_ATTR` (nel core Arduino esiste l’equivalente `ARDUINO_ISR_ATTR`) e non devono chiamare funzioni lente o che usano la seriale.

## 6.4 Sezioni critiche e dati condivisi

Un sensore genera impulsi; l’ISR conta gli impulsi e registra l’istante dell’ultimo. Il `loop()` vuole leggere **entrambi i valori**, riferiti allo stesso impulso.

```cpp
volatile uint32_t impulsi = 0;
volatile uint32_t tUltimo = 0;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;   // lo "spinlock" della sezione critica

void IRAM_ATTR isrContatore() {
  portENTER_CRITICAL_ISR(&mux);
  impulsi++;
  tUltimo = micros();
  portEXIT_CRITICAL_ISR(&mux);
}

void leggiImpulsi(uint32_t &n, uint32_t &t) {
  portENTER_CRITICAL(&mux);       // inizio sezione critica
  n = impulsi;                    // le due copie sono coerenti:
  t = tUltimo;                    // l'ISR non può intervenire in mezzo
  portEXIT_CRITICAL(&mux);        // fine sezione critica
}
```

Senza la sezione critica l’ISR potrebbe scattare **tra** le due letture: il `loop()` otterrebbe il numero di impulsi aggiornato e l’istante dell’impulso precedente, una coppia di valori che non è mai esistita.

`portENTER_CRITICAL()` disabilita gli interrupt sul core corrente e prende uno **spinlock** (`portMUX_TYPE`), così nemmeno l’altro core può entrare nella stessa sezione critica. Per questo sull’ESP32 si preferisce a `noInterrupts()`, che agisce su un solo core. Dentro un’ISR si usano le versioni con suffisso `_ISR`.

> Lo stesso problema compare con **una sola** variabile quando è più larga del dato che la CPU legge in un’istruzione. Su un microcontrollore a 8 bit, come l’ATmega328P dell’Arduino Uno, un contatore a 16 bit si legge un byte alla volta: se passa da 255 (`0x00FF`) a 256 (`0x0100`) proprio durante la lettura, il programma può leggere **511** (`0x01FF`) oppure **0**. Sull’ESP32 succede con le variabili a 64 bit (`uint64_t`, `double`).

Il problema dell’atomicità è approfondito nel [capitolo 10](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md#102-atomicità).

## 6.5 Interrupt da timer: attività periodiche precise

Per ottenere periodi esatti si usa un **timer hardware** che genera un interrupt a intervalli regolari (ad esempio 1 ms). L’ISR incrementa un contatore o segnala al loop che è scaduto un “tick”; il programma principale esegue l’attività.

```cpp
hw_timer_t *timer = NULL;
volatile bool tick1ms = false;

void IRAM_ATTR isrTimer() { tick1ms = true; }

void setup() {
  timer = timerBegin(1000000);              // contatore a 1 MHz: 1 tick = 1 µs
  timerAttachInterrupt(timer, &isrTimer);   // ISR da chiamare
  timerAlarm(timer, 1000, true, 0);         // allarme ogni 1000 µs, ripetuto per sempre
}

void loop() {
  if (tick1ms) {
    tick1ms = false;
    // attività da eseguire ogni millisecondo
  }
}
```

Le tre funzioni `timerBegin()`, `timerAttachInterrupt()` e `timerAlarm()` fanno parte del core Arduino-ESP32 3.x: non servono librerie. Le versioni 2.x del core usavano parametri diversi.

Il tick periodico è anche la base di funzionamento dello scheduler di un RTOS ([capitolo 8](../A.05-rtos/01-rtos-freertos.md)).

> 💻 Prova:
> - [`esempi/01_led_interrupt_essenziale.ino`](esempi/01_led_interrupt_essenziale.ino): un solo interrupt da timer ogni 100 ms, un contatore di tick decide quali LED commutare (200, 500 e 1000 ms). Il `loop()` è vuoto.
> - [`esempi/02_led_interrupt.ino`](esempi/02_led_interrupt.ino): la stessa idea, commentata in dettaglio, con un tick di 1 ms e le statistiche lette in una sezione critica.
> - [`esempi/03_interrupt_task_separati.ino`](esempi/03_interrupt_task_separati.ino): **due** ISR (timer e pulsante) che si limitano ad alzare un flag; il `loop()` copia e azzera i flag in una sezione critica e poi esegue i task. È il pattern “ISR breve + elaborazione differita” completo, con debounce non bloccante.

Nell’esempio essenziale il lavoro (commutare i LED) è fatto direttamente nell’ISR: va bene perché è brevissimo. Appena il lavoro cresce, si passa al modello del terzo esempio.

## 6.6 La comunicazione tra ISR e `loop()`

Nel [paragrafo 5.8](../A.02-polling_e_super_loop/02-comunicazione-tra-task.md#58-la-comunicazione-nel-super-loop) i task del super-loop si passavano dati con semplici variabili globali, senza rischi: nessuna funzione poteva interrompere un’altra a metà. Con gli interrupt questa garanzia **non vale più**. L’ISR può partire tra due istruzioni qualsiasi del `loop()`, anche a metà di un aggiornamento. I canali restano gli stessi del [capitolo 5](../A.02-polling_e_super_loop/02-comunicazione-tra-task.md), ma vanno costruiti con più attenzione.

La comunicazione va in due direzioni:

- **dall’ISR al `loop()`**: eventi (“il pulsante è stato premuto”) e dati (l’istante dell’evento, un valore letto);
- **dal `loop()` all’ISR**: parametri e comandi (il nuovo periodo di un timer, la luminosità di un LED, “ferma il conteggio”).

La regola che rende tutto più semplice è la stessa del capitolo 5: **ogni variabile ha un solo scrittore**. Se una variabile è scritta solo dall’ISR e solo letta dal `loop()`, o viceversa, molti problemi spariscono da soli.

| Canale | Nel super-loop (cap. 5) | Tra ISR e `loop()` |
| --- | --- | --- |
| Evento | Flag o contatore | Contatore `volatile` incrementato **solo** dall’ISR; il `loop()` ricorda l’ultimo valore visto e non lo modifica mai |
| Ultimo valore | Variabile o `struct` | Una variabile fino a 32 bit si legge e si scrive in un’istruzione; per più variabili, o per una a 64 bit, serve una **sezione critica** ([paragrafo 6.4](#64-sezioni-critiche-e-dati-condivisi)) |
| Sequenza di dati | Coda circolare con un contatore `quanti` | Coda circolare **senza** contatore condiviso: l’ISR scrive solo l’indice di scrittura, il `loop()` solo quello di lettura |
| Parametri dal `loop()` all’ISR | – | Un solo valore: variabile `volatile`. Più valori che devono restare coerenti: scritti dal `loop()` in una sezione critica |

### Eventi: perché un contatore e non un flag

Con un flag l’ISR scrive `true` e il `loop()` scrive `false`: gli scrittori sono **due**. Se l’ISR scatta proprio tra la lettura del flag e il suo azzeramento, il secondo evento si perde. Con un contatore che solo l’ISR incrementa, il `loop()` confronta il valore attuale con l’ultimo che ha visto ed elabora la differenza. Nessun evento va perso, nemmeno se il `loop()` è rimasto occupato a lungo. È il metodo dell’esempio [`04_interrupt_pulsanti.ino`](esempi/04_interrupt_pulsanti.ino).

### Dati in sequenza: la coda circolare tra ISR e `loop()`

La coda del [paragrafo 5.8](../A.02-polling_e_super_loop/02-comunicazione-tra-task.md#58-la-comunicazione-nel-super-loop) usava un contatore `quanti`, incrementato dal produttore e decrementato dal consumatore. Tra ISR e `loop()` sarebbe una race condition: `quanti--` nel `loop()` è una lettura, una sottrazione e una scrittura, e l’ISR può intervenire in mezzo. La soluzione è eliminare il contatore e lasciare **un posto sempre vuoto**: la coda è vuota quando i due indici coincidono, piena quando quello di scrittura sta per raggiungere quello di lettura.

```cpp
const uint32_t N = 32;                       // la coda contiene al massimo N-1 eventi
volatile uint32_t evIstante[N];              // i dati di ogni evento
volatile uint8_t  evLivello[N];
volatile uint32_t iScrivi = 0;               // scritto SOLO dall'ISR
volatile uint32_t iLeggi  = 0;               // scritto SOLO dal loop()
volatile uint32_t persi   = 0;               // scritto SOLO dall'ISR

void IRAM_ATTR isrPulsante() {               // produttore
  uint32_t i = iScrivi;
  uint32_t prossimo = (i + 1) % N;
  if (prossimo == iLeggi) { persi++; return; }   // piena: l'ISR non aspetta mai
  evIstante[i] = micros();                   // 1. scrive i dati...
  evLivello[i] = digitalRead(BTN1);
  iScrivi = prossimo;                        // 2. ...e solo alla fine "pubblica" l'evento
}

void loop() {                                // consumatore
  while (iLeggi != iScrivi) {                // c'è almeno un evento
    uint32_t i = iLeggi;
    Serial.printf("%s a %lu us\n", evLivello[i] == LOW ? "premuto" : "rilasciato", evIstante[i]);
    iLeggi = (i + 1) % N;                    // libera il posto
  }
  // ... altre attività
}
```

L’ordine delle operazioni è essenziale. L’ISR **prima** scrive i dati e **poi** aggiorna `iScrivi`: il `loop()` vede l’evento solo quando è completo. Il `loop()` **prima** legge i dati e **poi** aggiorna `iLeggi`: l’ISR riusa il posto solo quando è stato letto. Ogni indice ha un solo scrittore e si aggiorna con una sola istruzione, quindi non servono sezioni critiche.

> ⚠️ Qui ISR e `loop()` girano sullo **stesso core**. Se produttore e consumatore stanno su core diversi, i due core possono vedere le scritture in memoria in un ordine diverso, e servono barriere di memoria o le primitive del [capitolo 12](../A.09-parallelismo_reale/01-parallelismo-reale.md). Per la stessa ragione, più ISR possono scrivere nella stessa coda solo se non si interrompono a vicenda: sull’ESP32 è il caso degli interrupt dei GPIO, che sono serviti uno alla volta dallo stesso gestore.

### Parametri dal `loop()` all’ISR

Un solo parametro, per esempio il periodo di lampeggio letto dal potenziometro, si passa con una variabile `volatile` scritta dal `loop()` e letta dall’ISR. Quando i parametri sono più di uno e devono restare coerenti tra loro, come il tempo di accensione e quello di spegnimento di un LED, il `loop()` li calcola in variabili locali e li copia **tutti insieme** in una sezione critica. L’ISR li legge con `portENTER_CRITICAL_ISR()`. Senza sezione critica l’ISR può leggere il nuovo tempo di accensione insieme al vecchio tempo di spegnimento: una coppia che non è mai esistita.

> 💻 Prova:
> - [`esempi/05_coda_eventi_isr.ino`](esempi/05_coda_eventi_isr.ino): la coda circolare di questo paragrafo. Ogni fronte dei due pulsanti, rimbalzi compresi, diventa un evento con il suo istante in microsecondi. Con un `#define` il `loop()` si ferma per un secondo a ogni giro: gli eventi aspettano nella coda e non si perdono finché c’è posto.
> - [`esempi/06_parametri_loop_isr.ino`](esempi/06_parametri_loop_isr.ino): il `loop()` regola con il potenziometro la luminosità di un LED comandato da un timer. Due parametri, accensione e spegnimento, passati con e senza sezione critica: l’ISR conta quante volte li trova incoerenti.

## 6.7 Polling o interrupt?

| Criterio | Polling | Interrupt |
| --- | --- | --- |
| Latenza | Dipende dal ciclo | Molto bassa e prevedibile |
| Uso della CPU | Continuo, anche senza eventi | Solo quando serve; la CPU può dormire |
| Complessità | Bassa | Maggiore: dati condivisi, priorità |
| Debug | Semplice | Più difficile (comportamento asincrono) |
| Adatto a | Eventi lenti e non critici | Eventi rapidi, urgenti o rari |

Analogie utili: il polling è come aprire la cassetta delle lettere ogni ora per vedere se c’è posta, l’interrupt è il postino che suona il campanello. Il cuoco che controlla la carne ogni 5 minuti fa polling, il timer del forno che suona è un interrupt.

Spesso la soluzione migliore è **ibrida**: interrupt per catturare l’evento, polling/loop o task per elaborarlo.

## Best practice

- ISR corte; il lavoro pesante in `loop()` o in un task.
- Dichiara `volatile` e proteggi con sezioni critiche brevi ogni variabile condivisa.
- Preferisci passare **eventi** (flag, code, notifiche) piuttosto che condividere molte variabili.
- Ogni variabile condivisa tra ISR e `loop()` ha **un solo scrittore**: contatori incrementati solo dall’ISR, indici della coda scritti ciascuno da una sola parte.
- L’ISR non aspetta mai il `loop()`: se la coda è piena scarta il dato e lo conta.
- Documenta per ogni ISR: sorgente, priorità, tempo massimo di esecuzione, dati condivisi.

## Tip & trick

- Per misurare la durata di un’ISR, alza un pin all’ingresso e abbassalo all’uscita, poi osservalo con l’oscilloscopio.
- Dentro un’ISR non si aspetta: niente cicli che controllano `millis()` o `micros()` in attesa che passi del tempo.
- Le sezioni critiche lunghe peggiorano la latenza di *tutti* gli altri interrupt: rendile più brevi possibile.

## Esercizi

1. ★ Cambia l’esempio del [paragrafo 6.2](#62-primo-esempio-pulsante-con-interrupt) in modo che ogni pressione commuti un LED e incrementi un contatore stampato sulla seriale dal `loop()`.
2. ★★ Misura con un pin di debug la durata dell’ISR del contatore e confrontala con quella di un’ISR che esegue un ciclo di 1000 iterazioni. Spiega perché sull’ESP32 un’ISR non deve chiamare `Serial.println()`.
3. ★★ Usa l’interrupt per contare gli impulsi di un sensore a effetto Hall e calcola i giri al minuto nel `loop()` ogni secondo.
4. ★★ In [`esempi/06_parametri_loop_isr.ino`](esempi/06_parametri_loop_isr.ino) muovi il potenziometro prima con la sezione critica e poi attivando `#define SENZA_SEZIONE_CRITICA`, e annota le anomalie contate in 30 secondi. Poi togli la pausa che allarga apposta la finestra tra le due scritture: le anomalie spariscono? Il programma è diventato corretto?
5. ★★★ Un timer a 1 kHz registra lo stato dei due pulsanti (un byte per campione) in una coda circolare come quella del [paragrafo 6.6](#66-la-comunicazione-tra-isr-e-loop). Il `loop()` stampa i campioni in righe da 50 caratteri. Quanti posti deve avere almeno la coda, sapendo che a 115200 baud una riga richiede circa 5 ms e che ogni 2 s il `loop()` resta occupato per 30 ms? Perché non servono sezioni critiche?

## Quiz di autovalutazione 6

**6.1** Come va dichiarata una variabile condivisa tra ISR e programma principale?

- A) `static`
- B) `volatile`
- C) `const`
- D) `register`

**6.2** Quale operazione va evitata dentro un’ISR?

- A) Chiamare `delay()` o stampare lunghe stringhe sulla seriale
- B) Impostare un flag
- C) Incrementare un contatore
- D) Registrare l’istante dell’evento

**6.3** Sull’ESP32 un’ISR aggiorna due variabili, il numero di impulsi e l’istante dell’ultimo impulso. Perché il `loop()` deve copiarle in una sezione critica?

- A) Perché `volatile` non funziona sull’ESP32
- B) Perché le variabili potrebbero superare 32 bit
- C) Perché l’ISR potrebbe intervenire tra le due letture e le copie non sarebbero coerenti
- D) Perché gli interrupt non possono modificare variabili globali

**6.4** Che cosa significa “elaborazione differita” (*deferred processing*)?

- A) Ritardare l’avvio del programma
- B) Eseguire l’ISR dopo un `delay()`
- C) Disabilitare gli interrupt fino alla fine del ciclo
- D) L’ISR segnala l’evento e il lavoro pesante è svolto fuori dall’ISR, nel loop o in un task

**6.5** Una coda circolare tra un’ISR e il `loop()` usa due indici: `iScrivi`, aggiornato solo dall’ISR, e `iLeggi`, aggiornato solo dal `loop()`. Perché non serve una sezione critica?

- A) Perché gli indici sono dichiarati `const`
- B) Perché ogni indice ha un solo scrittore e l’ISR pubblica l’evento solo dopo averne scritto i dati
- C) Perché sull’ESP32 gli interrupt sono disabilitati durante il `loop()`
- D) Perché la coda non può mai riempirsi

<details>
<summary>Soluzioni del quiz</summary>

- **6.1 – B)** `volatile`.
- **6.2 – A)** Chiamare `delay()` o stampare lunghe stringhe sulla seriale.
- **6.3 – C)** Perché l’ISR potrebbe intervenire tra le due letture e le copie non sarebbero coerenti.
- **6.4 – D)** L’ISR segnala l’evento e il lavoro pesante è svolto fuori dall’ISR, nel loop o in un task.
- **6.5 – B)** Ogni indice ha un solo scrittore e si aggiorna con una sola istruzione; l’ISR aggiorna `iScrivi` solo dopo aver scritto i dati, e il `loop()` aggiorna `iLeggi` solo dopo averli letti.

</details>

---

[← La comunicazione tra task](../A.02-polling_e_super_loop/02-comunicazione-tra-task.md) · [Indice del modulo](README.md) · [Multitasking cooperativo e macchine a stati →](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md)
