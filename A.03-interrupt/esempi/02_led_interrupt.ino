/**
 * Esempio 02: Lampeggio 3 LED - INTERRUPT HARDWARE (TIMER) (approccio 3 di 4)
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Questo esempio usa un interrupt da timer per temporizzare in modo PRECISO.
 * Uno dei quattro timer hardware dell'ESP32 genera un interrupt ogni 1 ms;
 * la ISR conta i tick e cambia lo stato dei LED.
 * Non servono librerie: il timer si configura con le funzioni del core
 * (timerBegin, timerAttachInterrupt, timerAlarm).
 *
 * Hardware:
 * - LED1 (rosso) collegato al GPIO 25 (lampeggia ogni 1000ms)
 * - LED2 (verde) collegato al GPIO 26 (lampeggia ogni 500ms)
 * - LED3 (blu) collegato al GPIO 27 (lampeggia ogni 200ms)
 * - Resistenze da 220Ω in serie ad ogni LED
 */

// Pin dei LED
const int LED1_PIN = 25;
const int LED2_PIN = 26;
const int LED3_PIN = 27;

// Timer hardware e spinlock che protegge i dati condivisi con la ISR
hw_timer_t *timer = NULL;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// Intervalli di lampeggio (millisecondi)
const unsigned long LED1_INTERVAL = 1000;
const unsigned long LED2_INTERVAL = 500;
const unsigned long LED3_INTERVAL = 200;

// Contatori per divisione frequenza
volatile unsigned long led1_counter = 0;
volatile unsigned long led2_counter = 0;
volatile unsigned long led3_counter = 0;

// Stati LED (volatile perché modificati in ISR)
volatile int led1_state = LOW;
volatile int led2_state = LOW;
volatile int led3_state = LOW;

// Periodo base dell'interrupt (microscondi)
// Usiamo 1ms (1000us) come base comune
const unsigned long ISR_PERIOD_US = 1000;  // 1ms = 1000us

// Calcola quanti tick servono per ogni LED
const unsigned long LED1_TICKS = LED1_INTERVAL;      // 1000ms / 1ms = 1000 tick
const unsigned long LED2_TICKS = LED2_INTERVAL;      // 500ms / 1ms = 500 tick
const unsigned long LED3_TICKS = LED3_INTERVAL;      // 200ms / 1ms = 200 tick

// Statistiche (volatile per accesso da ISR)
volatile unsigned long led1_toggles = 0;
volatile unsigned long led2_toggles = 0;
volatile unsigned long led3_toggles = 0;
volatile unsigned long isr_count = 0;

void setup() {
  // Inizializza i pin come output
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(LED3_PIN, OUTPUT);
  
  // Inizializza la comunicazione seriale
  Serial.begin(115200);
  Serial.println("=== Esempio 02: LED con Timer Interrupt ===");
  Serial.println("Timer Hardware controlla i LED!");
  Serial.println("Il periodo non dipende da quanto dura il loop().\n");
  
  // Mostra configurazione
  Serial.print("ISR period: ");
  Serial.print(ISR_PERIOD_US);
  Serial.println(" us (1ms)");
  Serial.print("LED1 toggle ogni ");
  Serial.print(LED1_TICKS);
  Serial.println(" tick");
  Serial.print("LED2 toggle ogni ");
  Serial.print(LED2_TICKS);
  Serial.println(" tick");
  Serial.print("LED3 toggle ogni ");
  Serial.print(LED3_TICKS);
  Serial.println(" tick\n");
  
  // Configura il timer hardware
  timer = timerBegin(1000000);               // contatore a 1 MHz: 1 tick = 1 µs
  timerAttachInterrupt(timer, &timerISR);    // ISR da chiamare
  timerAlarm(timer, ISR_PERIOD_US, true, 0); // allarme ogni 1000 µs, ripetuto per sempre
  
  Serial.println("Timer interrupt attivo!\n");
}

/**
 * ISR (Interrupt Service Routine)
 * 
 * Chiamata automaticamente ogni 1ms dal Timer Hardware.
 * ATTENZIONE: Deve essere VELOCE! No delay(), no Serial.print() (lento).
 * ARDUINO_ISR_ATTR la mette nella RAM interna (IRAM), come richiesto
 * dall'ESP32 per le routine di interrupt.
 */
void ARDUINO_ISR_ATTR timerISR() {
  portENTER_CRITICAL_ISR(&mux);
  isr_count++;
  
  // ========== GESTIONE LED1 ==========
  led1_counter++;
  if (led1_counter >= LED1_TICKS) {
    led1_counter = 0;
    led1_state = !led1_state;
    digitalWrite(LED1_PIN, led1_state);
    led1_toggles++;
  }
  
  // ========== GESTIONE LED2 ==========
  led2_counter++;
  if (led2_counter >= LED2_TICKS) {
    led2_counter = 0;
    led2_state = !led2_state;
    digitalWrite(LED2_PIN, led2_state);
    led2_toggles++;
  }
  
  // ========== GESTIONE LED3 ==========
  led3_counter++;
  if (led3_counter >= LED3_TICKS) {
    led3_counter = 0;
    led3_state = !led3_state;
    digitalWrite(LED3_PIN, led3_state);
    led3_toggles++;
  }
  portEXIT_CRITICAL_ISR(&mux);
}

void loop() {
  // Il loop() è LIBERO di fare altro!
  // I LED sono gestiti completamente dall'interrupt hardware.
  
  // Mostra statistiche ogni 10 secondi
  static unsigned long lastStatsTime = 0;
  unsigned long currentMillis = millis();
  
  if (currentMillis - lastStatsTime >= 10000) {
    lastStatsTime = currentMillis;
    
    // Copia i contatori in una sezione critica: i quattro valori
    // devono riferirsi allo stesso istante
    portENTER_CRITICAL(&mux);
    unsigned long isr_copy = isr_count;
    unsigned long led1_copy = led1_toggles;
    unsigned long led2_copy = led2_toggles;
    unsigned long led3_copy = led3_toggles;
    portEXIT_CRITICAL(&mux);
    
    Serial.println("\n=== STATISTICHE (10s) ===");
    Serial.print("ISR chiamate: ");
    Serial.println(isr_copy);
    Serial.print("LED1 toggle: ");
    Serial.println(led1_copy);
    Serial.print("LED2 toggle: ");
    Serial.println(led2_copy);
    Serial.print("LED3 toggle: ");
    Serial.println(led3_copy);
    Serial.println("Loop: CPU LIBERA per altri task!\n");
  }
  
  // Simula altro lavoro
  simulaAltroLavoro();
}

void simulaAltroLavoro() {
  // La CPU può fare lavoro complesso qui.
  // I LED continuano a lampeggiare PERFETTAMENTE grazie all'interrupt!
  
  static unsigned long counter = 0;
  counter++;
  
  // Ogni 500.000 iterazioni, simula operazione lenta
  if (counter % 500000 == 0) {
    Serial.println("[INFO] Loop sta facendo lavoro pesante...");
    
    // Simula operazione che richiede tempo
    // (I LED continuano a lampeggiare SENZA PROBLEMI!)
    unsigned long sum = 0;
    for (int i = 0; i < 10000; i++) {
      sum += i;
    }
    
    Serial.print("[INFO] Calcolo completato: ");
    Serial.println(sum);
  }
  
  // Piccolo delay per non saturare seriale
  delay(10);  // I LED NON sono influenzati da questo delay!
}

/**
 * VANTAGGI INTERRUPT:
 * 
 * 1. PRECISIONE MASSIMA: Timer hardware è preciso al microsecondo
 * 2. NON BLOCCANTE: ISR esegue indipendentemente dal loop()
 * 3. LOOP LIBERO: il loop() può fare lavoro lento senza alterare i tempi
 * 4. DETERMINISMO: Timing garantito anche con loop() lento
 * 5. PRIORITÀ: Interrupt ha priorità su codice normale
 * 
 * SVANTAGGI:
 * 
 * 1. COMPLESSITÀ: Richiede comprensione interrupt e ISR
 * 2. DEBUGGING: Difficile debug codice ISR
 * 3. RISORSE: Usa timer hardware (risorsa limitata)
 * 4. VINCOLI ISR: ISR deve essere veloce, no blocking calls
 * 5. RACE CONDITION: Serve sincronizzazione variabili condivise
 * 
 * QUANDO USARLO:
 * - Quando serve timing PRECISO
 * - Per applicazioni real-time hard
 * - Per sistemi embedded professionali
 * - Quando il polling non basta
 * 
 * BEST PRACTICES ISR:
 * 
 * 1. ISR deve essere VELOCE (< 50us idealmente)
 * 2. NO delay() in ISR
 * 3. NO Serial.print() in ISR (troppo lento)
 * 4. Variabili condivise DEVONO essere volatile
 * 5. Usa portENTER_CRITICAL()/portEXIT_CRITICAL() per i dati condivisi
 * 6. Dichiara la ISR con ARDUINO_ISR_ATTR (o IRAM_ATTR)
 * 7. Minimizza operazioni in ISR (solo essenziale)
 * 
 * TIMER DISPONIBILI (ESP32):
 * - 4 timer hardware a 64 bit, con divisore programmabile
 * - timerBegin(frequenza) ne prende uno libero e restituisce un puntatore
 * - millis() e delay() NON usano questi timer: si possono usare tutti
 *
 * ALTERNATIVE:
 * - Ticker (libreria inclusa nel core): timer software, esegue la funzione
 *   in un task, non in una ISR; più semplice ma meno preciso
 * - esp_timer (API di ESP-IDF): timer ad alta risoluzione
 *
 * NOTA ARCHITETTURALE:
 * Questo esempio dimostra programmazione INTERRUPT-DRIVEN,
 * paradigma fondamentale nei sistemi embedded real-time.
 * La CPU risponde a EVENTI (interrupt) invece di fare polling continuo.
 */

/**
 * CONFRONTO TRE APPROCCI:
 * 
 * | Aspetto          | Sequenziale | Polling    | Interrupt    |
 * |------------------|-------------|------------|--------------|
 * | Precisione       | Bassa       | Media      | Alta         |
 * | CPU Libera       | NO          | Parziale   | SI           |
 * | Complessità      | Bassa       | Media      | Alta         |
 * | Scalabilità      | Pessima     | Buona      | Ottima       |
 * | Debug            | Facile      | Medio      | Difficile    |
 * | Uso Risorse      | Minimo      | Minimo     | Timer HW     |
 * 
 * SCELTA APPROCCIO:
 * - Sequenziale: Solo per sketch semplicissimi
 * - Polling: Per la maggior parte delle applicazioni hobbistiche
 * - Interrupt: Per applicazioni professionali e real-time
 */
