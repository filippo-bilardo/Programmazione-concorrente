/**
 * ============================================================================
 * ES01 - Sistema Controllo LED con Pulsanti
 * SOLUZIONE - Approccio 3: Interrupt
 * ============================================================================
 * 
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x)
 * BTN1 GPIO 18, BTN2 GPIO 19 (verso GND, INPUT_PULLUP: premuto = LOW)
 * LED1 GPIO 25, LED2 GPIO 26
 * 
 * Implementazione completa con interrupt esterni + timer hardware dell'ESP32
 */

const int BTN1_PIN = 18;  // Pulsante 1 (verso GND, INPUT_PULLUP)
const int BTN2_PIN = 19;  // Pulsante 2 (verso GND, INPUT_PULLUP)
const int LED1_PIN = 25;  // LED rosso
const int LED2_PIN = 26;  // LED verde

const unsigned long BLINK_INTERVAL = 100000;  // 100ms in microsecondi

hw_timer_t *timer = NULL;                         // timer hardware
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;  // protegge i dati condivisi

// Variabili condivise (volatile!)
volatile bool led1_blinking = false;
volatile bool led1_state = LOW;

volatile bool led2_blinking = false;
volatile bool led2_state = LOW;

// Statistiche (accesso atomico!)
volatile unsigned long btn1_pressCount = 0;
volatile unsigned long btn2_pressCount = 0;
volatile unsigned long timer_ticks = 0;

// Debouncing interrupt
volatile unsigned long btn1_lastInterruptTime = 0;
volatile unsigned long btn2_lastInterruptTime = 0;
const unsigned long DEBOUNCE_DELAY = 50;  // ms

void setup() {
  Serial.begin(115200);
  Serial.println("=== ES01 - Approccio 3: Interrupt ===\n");
  
  pinMode(BTN1_PIN, INPUT_PULLUP);  // premuto = LOW
  pinMode(BTN2_PIN, INPUT_PULLUP);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  
  // Configura interrupt esterni (CHANGE = pressione e rilascio)
  attachInterrupt(digitalPinToInterrupt(BTN1_PIN), btn1_ISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(BTN2_PIN), btn2_ISR, CHANGE);
  
  // Configura timer interrupt
  timer = timerBegin(1000000);               // 1 MHz: 1 tick = 1 µs
  timerAttachInterrupt(timer, &timerISR);
  timerAlarm(timer, BLINK_INTERVAL, true, 0);  // ogni 100 ms, per sempre
  
  Serial.println("Interrupt configurati!");
  Serial.println("- GPIO 18 → BTN1");
  Serial.println("- GPIO 19 → BTN2");
  Serial.println("- Timer hardware @ 100ms → LED blink\n");
}

// ISR Pulsante 1
void ARDUINO_ISR_ATTR btn1_ISR() {
  unsigned long currentTime = millis();
  
  // Debouncing software
  if (currentTime - btn1_lastInterruptTime > DEBOUNCE_DELAY) {
    bool btn_state = digitalRead(BTN1_PIN);
    
    portENTER_CRITICAL_ISR(&mux);
    if (btn_state == LOW) {
      // Premuto
      led1_blinking = true;
      btn1_pressCount++;
    } else {
      // Rilasciato
      led1_blinking = false;
      digitalWrite(LED1_PIN, LOW);
      led1_state = LOW;
    }
    portEXIT_CRITICAL_ISR(&mux);
    
    btn1_lastInterruptTime = currentTime;
  }
}

// ISR Pulsante 2
void ARDUINO_ISR_ATTR btn2_ISR() {
  unsigned long currentTime = millis();
  
  // Debouncing software
  if (currentTime - btn2_lastInterruptTime > DEBOUNCE_DELAY) {
    bool btn_state = digitalRead(BTN2_PIN);
    
    portENTER_CRITICAL_ISR(&mux);
    if (btn_state == LOW) {
      // Premuto
      led2_blinking = true;
      btn2_pressCount++;
    } else {
      // Rilasciato
      led2_blinking = false;
      digitalWrite(LED2_PIN, LOW);
      led2_state = LOW;
    }
    portEXIT_CRITICAL_ISR(&mux);
    
    btn2_lastInterruptTime = currentTime;
  }
}

// ISR Timer
void ARDUINO_ISR_ATTR timerISR() {
  portENTER_CRITICAL_ISR(&mux);
  timer_ticks++;
  
  // Toggle LED1 se blinking attivo
  if (led1_blinking) {
    led1_state = !led1_state;
    digitalWrite(LED1_PIN, led1_state);
  }
  
  // Toggle LED2 se blinking attivo
  if (led2_blinking) {
    led2_state = !led2_state;
    digitalWrite(LED2_PIN, led2_state);
  }
  portEXIT_CRITICAL_ISR(&mux);
}

void loop() {
  // loop() libero! Può fare altro...
  
  static unsigned long lastStatsTime = 0;
  unsigned long currentMillis = millis();
  
  if (currentMillis - lastStatsTime >= 10000) {
    lastStatsTime = currentMillis;
    
    // Copia coerente delle variabili condivise
    portENTER_CRITICAL(&mux);
    unsigned long count1 = btn1_pressCount;
    unsigned long count2 = btn2_pressCount;
    unsigned long ticks = timer_ticks;
    portEXIT_CRITICAL(&mux);
    
    Serial.println("\n--- Statistiche ---");
    Serial.print("BTN1 premuto: ");
    Serial.print(count1);
    Serial.println(" volte");
    Serial.print("BTN2 premuto: ");
    Serial.print(count2);
    Serial.println(" volte");
    Serial.print("Timer ticks: ");
    Serial.println(ticks);
    Serial.print("Uptime: ");
    Serial.print(currentMillis / 1000);
    Serial.println(" secondi\n");
  }
  
  // Simula task pesante
  // delay(100);  // LED continuano lampeggiare!
}

/**
 * RISPOSTE DOMANDE VERIFICA:
 * 
 * D1: Perché variabili volatile?
 * R1: volatile indica al compilatore che variabile può cambiare
 *     "fuori dal flusso normale" (tramite ISR). Senza volatile,
 *     compilatore potrebbe ottimizzare (cache in registro) e
 *     perdere aggiornamenti fatti da ISR.
 * 
 * D2: Cosa fa attachInterrupt()?
 * R2: Registra funzione ISR da chiamare quando interrupt si attiva.
 *     CHANGE = chiama ISR sia su RISING che su FALLING (pressione+rilascio).
 *     Alternativa: RISING (solo pressione), FALLING (solo rilascio).
 * 
 * D3: Differenza tra interrupt esterni e timer?
 * R3: - Interrupt esterni: generati da evento esterno (pulsante)
 *     - Timer interrupt: generati da hardware timer a intervalli precisi
 *     Entrambi interrompono loop() e chiamano ISR.
 * 
 * D4: Perché portENTER_CRITICAL() / portEXIT_CRITICAL()?
 * R4: Creano una "sezione critica": sul core corrente gli interrupt sono
 *     disabilitati e lo spinlock impedisce all'altro core di entrare.
 *     Le tre copie (count1, count2, ticks) si riferiscono così allo stesso
 *     istante, e gli aggiornamenti "leggi-modifica-scrivi" come x++ non
 *     si sovrappongono. Sull'ESP32 una singola variabile a 32 bit si legge
 *     in un'istruzione, ma più variabili insieme no.
 * 
 * D5: Debouncing in ISR?
 * R5: Controllo tempo dall'ultimo interrupt. Se < DEBOUNCE_DELAY, ignoriamo.
 *     ISR deve essere VELOCE, quindi debouncing software minimale.
 *     Per debouncing robusto → condensatore hardware (0.1µF).
 */
