/**
 * ============================================================================
 * ES01 - Sistema Controllo LED con Pulsanti
 * Approccio 3: INTERRUPT HARDWARE
 * ============================================================================
 * 
 * OBIETTIVO:
 * Usare interrupt hardware per rilevare pressione pulsanti.
 * Usare Timer interrupt per gestire lampeggio LED.
 * 
 * SPECIFICHE:
 * - External interrupt sui GPIO 18 e 19 (BTN1, BTN2)
 * - Timer interrupt ogni 100ms per lampeggio
 * - Variabili condivise dichiarate volatile
 * - ISR veloci e non bloccanti
 * 
 * SCHEDA: ESP32 DevKit V1 (core Arduino-ESP32 3.x)
 * BTN1 GPIO 18, BTN2 GPIO 19 (verso GND), LED1 GPIO 25, LED2 GPIO 26
 * Nessuna libreria: il timer hardware si usa con timerBegin(),
 * timerAttachInterrupt() e timerAlarm(), che fanno parte del core.
 * 
 * VANTAGGI ATTESI:
 * - Risposta immediata ai pulsanti (interrupt)
 * - Timing preciso lampeggio (hardware timer)
 * - loop() libero per altro lavoro
 * 
 * TEMPO STIMATO: 60 minuti
 * ============================================================================
 */

// ========== DEFINIZIONE PIN ==========
const int BTN1_PIN = 18;  // Pulsante 1 (verso GND, INPUT_PULLUP)
const int BTN2_PIN = 19;  // Pulsante 2 (verso GND, INPUT_PULLUP)
const int LED1_PIN = 25;  // LED rosso
const int LED2_PIN = 26;  // LED verde

// ========== COSTANTI ==========
const unsigned long TIMER_PERIOD_US = 100000;  // 100ms in microsecondi

// ========== TIMER E SEZIONE CRITICA ==========
hw_timer_t *timer = NULL;                         // timer hardware dell'ESP32
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;  // protegge i dati condivisi

// ========== VARIABILI INTERRUPT (VOLATILE!) ==========
// TODO 1: Dichiara variabili condivise tra ISR e main loop
// IMPORTANTE: DEVONO essere volatile!
// SUGGERIMENTO:
// - volatile bool btn1_active
// - volatile bool btn2_active
// - volatile int led1_state
// - volatile int led2_state

/* SCRIVI IL TUO CODICE QUI */






// ========== STATISTICHE ==========
volatile unsigned long led1_toggles = 0;
volatile unsigned long led2_toggles = 0;
volatile unsigned long timer_isr_count = 0;

void setup() {
  Serial.begin(115200);
  Serial.println("=== ES01 - Approccio 3: Interrupt Hardware ===");
  Serial.println("Timer interrupt + External interrupt");
  Serial.println();
  
  // Configura pin
  pinMode(BTN1_PIN, INPUT_PULLUP);  // premuto = LOW
  pinMode(BTN2_PIN, INPUT_PULLUP);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  
  digitalWrite(LED1_PIN, LOW);
  digitalWrite(LED2_PIN, LOW);
  
  // ========== CONFIGURA EXTERNAL INTERRUPT ==========
  // TODO 2: Associa ISR ai pulsanti
  // SUGGERIMENTO:
  // attachInterrupt(digitalPinToInterrupt(BTN1_PIN), btn1ISR, CHANGE);
  // attachInterrupt(digitalPinToInterrupt(BTN2_PIN), btn2ISR, CHANGE);
  //
  // Modalità CHANGE: interrupt su RISING e FALLING edge
  
  /* SCRIVI IL TUO CODICE QUI */
  
  
  
  
  // ========== CONFIGURA TIMER INTERRUPT ==========
  // TODO 3: Configura il timer hardware
  // SUGGERIMENTO:
  // timer = timerBegin(1000000);              // contatore a 1 MHz (1 tick = 1 µs)
  // timerAttachInterrupt(timer, &timerISR);   // ISR da chiamare
  // timerAlarm(timer, TIMER_PERIOD_US, true, 0);  // ogni 100 ms, per sempre
  
  /* SCRIVI IL TUO CODICE QUI */
  
  
  
  Serial.println("Interrupt configurati!");
  Serial.println("Sistema pronto.\n");
}

// ========== ISR PULSANTE 1 ==========
// TODO 4: Implementa ISR per BTN1
// REGOLE ISR:
// - Deve essere VELOCE (<50us idealmente)
// - NO delay()
// - NO Serial.print() (troppo lento)
// - Solo operazioni essenziali
// - Sull'ESP32 la ISR va dichiarata con ARDUINO_ISR_ATTR (la mette in IRAM)
//
// COSA FARE:
// - Leggi stato BTN1 (premuto = LOW)
// - Aggiorna btn1_active

/* SCRIVI IL TUO CODICE QUI */
void ARDUINO_ISR_ATTR btn1ISR() {
  
  
  
}

// ========== ISR PULSANTE 2 ==========
// TODO 5: Implementa ISR per BTN2 (analogo a BTN1)

/* SCRIVI IL TUO CODICE QUI */
void ARDUINO_ISR_ATTR btn2ISR() {
  
  
  
}

// ========== ISR TIMER ==========
// TODO 6: Implementa ISR Timer (chiamata ogni 100ms)
// COSA FARE:
// - Se btn1_active: toggle LED1, incrementa contatori
// - Altrimenti: spegni LED1
// - Stesso per btn2/LED2
// - Incrementa timer_isr_count
// - Racchiudi il tutto tra portENTER_CRITICAL_ISR(&mux) e
//   portEXIT_CRITICAL_ISR(&mux)

/* SCRIVI IL TUO CODICE QUI */
void ARDUINO_ISR_ATTR timerISR() {
  timer_isr_count++;
  
  // Gestione LED1
  
  
  
  
  
  
  
  // Gestione LED2
  
  
  
  
  
  
  
}

void loop() {
  // Il loop() è LIBERO di fare altro!
  // I LED sono gestiti completamente dagli interrupt.
  
  // ========== STATISTICHE OGNI 10 SECONDI ==========
  // TODO 7: Stampa statistiche ogni 10 secondi
  // ATTENZIONE: Accesso a variabili volatile richiede protezione!
  //
  // SUGGERIMENTO:
  // static unsigned long lastStatsTime = 0;
  // unsigned long currentMillis = millis();
  //
  // if (currentMillis - lastStatsTime >= 10000) {
  //   lastStatsTime = currentMillis;
  //
  //   // Copia coerente delle variabili condivise
  //   portENTER_CRITICAL(&mux);   // entra nella sezione critica
  //   unsigned long isr_copy = timer_isr_count;
  //   unsigned long led1_copy = led1_toggles;
  //   unsigned long led2_copy = led2_toggles;
  //   portEXIT_CRITICAL(&mux);    // esce dalla sezione critica
  //
  //   // Stampa
  //   Serial.println("\n=== STATISTICHE (10s) ===");
  //   Serial.print("Timer ISR: ");
  //   Serial.println(isr_copy);
  //   // ...
  // }
  
  /* SCRIVI IL TUO CODICE QUI */
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  // ========== ALTRE OPERAZIONI ==========
  // TODO 8 (BONUS): Simula altro lavoro pesante
  // Anche con delay() qui, i LED continuano lampeggiare!
  
  /* SCRIVI IL TUO CODICE QUI */
  
  
  
}

/**
 * ============================================================================
 * DOMANDE DI VERIFICA
 * ============================================================================
 * 
 * D1: Perché serve la keyword 'volatile' per variabili condivise?
 * R1: ___________________________________________________________________
 * 
 * D2: Cosa fa attachInterrupt(digitalPinToInterrupt(18), btn1ISR, CHANGE)?
 * R2: ___________________________________________________________________
 * 
 * D3: Quali operazioni NON si possono fare in ISR?
 * R3: ___________________________________________________________________
 * 
 * D4: Perché usiamo portENTER_CRITICAL()/portEXIT_CRITICAL() per leggere
 *     le statistiche?
 * R4: ___________________________________________________________________
 * 
 * D5: Che differenza c'è tra CHANGE, RISING, FALLING in attachInterrupt?
 * R5: ___________________________________________________________________
 * 
 * ============================================================================
 * TEST
 * ============================================================================
 * 
 * Test 1: Premi BTN1, osserva LED1
 * Risultato atteso: LED1 lampeggia con timing preciso
 * Risultato ottenuto: ___________________________________________________
 * 
 * Test 2: Nel loop(), aggiungi delay(1000)
 * Risultato atteso: LED continuano lampeggiare normalmente (interrupt!)
 * Risultato ottenuto: ___________________________________________________
 * 
 * Test 3: Misura precisione timing
 * Procedura: Usa oscilloscopio o logic analyzer su LED1
 * Frequenza teorica: 5Hz (periodo 200ms: 100ms ON + 100ms OFF)
 * Frequenza misurata: ____________ Hz
 * Errore: ____________ %
 * 
 * ============================================================================
 * ESERCIZIO BONUS
 * ============================================================================
 * 
 * BONUS 1: Debouncing Hardware
 * Aggiungi condensatore 0.1µF tra pin pulsante e GND.
 * Questo filtra rumore elettrico riducendo bounce.
 * 
 * BONUS 2: Lavoro pesante nel loop()
 * Aggiungi nel loop() un calcolo lungo (per esempio un ciclo da 1 milione
 * di iterazioni) e verifica che il lampeggio resti regolare.
 * 
 * BONUS 3: Misura ISR Execution Time
 * Aggiungi pin debug che vai HIGH all'inizio ISR, LOW alla fine.
 * Misura con oscilloscopio:
 * 
 * void ARDUINO_ISR_ATTR timerISR() {
 *   digitalWrite(DEBUG_PIN, HIGH);  // Start
 *   
 *   // ... codice ISR ...
 *   
 *   digitalWrite(DEBUG_PIN, LOW);   // End
 * }
 * 
 * Tempo esecuzione ISR tipico: _______ us
 * 
 * ============================================================================
 * NOTE IMPLEMENTATIVE
 * ============================================================================
 * 
 * VOLATILE KEYWORD:
 * 
 * Variabili modificate in ISR DEVONO essere 'volatile'.
 * Questo dice al compilatore: "Non ottimizzare accesso a questa variabile,
 * può cambiare in qualsiasi momento (da interrupt)".
 * 
 * Senza volatile, il compilatore potrebbe:
 * - Cachare valore in registro
 * - Riordinare istruzioni
 * - Ottimizzare via accessi ripetuti
 * 
 * Risultato: main loop legge valore STALE (non aggiornato)!
 * 
 * ACCESSO CONDIVISO:
 * 
 * L'ESP32 legge e scrive le variabili a 32 bit in un'unica istruzione, ma
 * le operazioni come "x++" (leggi, somma, scrivi) o la copia di PIÙ
 * variabili non sono atomiche. Se la ISR interviene a metà, il loop()
 * vede dati incoerenti (per esempio isr_copy e led1_copy di istanti diversi).
 * 
 * Soluzione: sezione critica con uno spinlock (portMUX)
 * 
 * portENTER_CRITICAL(&mux);          // nel loop()
 * unsigned long copy = led1_toggles;
 * portEXIT_CRITICAL(&mux);
 * 
 * portENTER_CRITICAL_ISR(&mux);      // nella ISR
 * led1_toggles++;
 * portEXIT_CRITICAL_ISR(&mux);
 * 
 * Sull'ESP32 si preferisce portMUX a noInterrupts(): i core sono due e
 * disabilitare gli interrupt su un core non ferma l'altro.
 * 
 * TIMER DISPONIBILI (ESP32):
 * 
 * - 4 timer hardware a 64 bit con divisore programmabile
 * - timerBegin(frequenza) ne assegna uno libero
 * - millis() e delay() NON li usano: sono tutti disponibili
 * 
 * INTERRUPT SUI PIN (ESP32):
 * 
 * Qualunque GPIO può generare un interrupt con attachInterrupt().
 * I GPIO 34-39 sono solo ingressi e senza pull-up interno: per i
 * pulsanti con INPUT_PULLUP usa altri pin (qui 18 e 19).
 * 
 * ============================================================================
 */
