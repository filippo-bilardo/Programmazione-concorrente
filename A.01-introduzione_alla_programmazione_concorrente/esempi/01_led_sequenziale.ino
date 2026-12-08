/**
 * Esempio 01: Lampeggio 3 LED - CODICE SEQUENZIALE (approccio 1 di 4)
 * https://wokwi.com/projects/445614989333189633
 * 
 * Questo esempio usa delay() per temporizzare il lampeggio.
 * PROBLEMA: durante i delay il loop() è fermo e il programma
 * non può fare altro (polling sensori, rispondere a eventi, etc.)
 * 
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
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

// Intervalli di lampeggio (millisecondi)
const int LED1_INTERVAL = 1000;
const int LED2_INTERVAL = 500;
const int LED3_INTERVAL = 200;

void setup() {
  // Inizializza i pin come output
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  pinMode(LED3_PIN, OUTPUT);
  
  // Inizializza la comunicazione seriale per debug
  Serial.begin(115200);
  Serial.println("=== Esempio 01: LED Sequenziale ===");
  Serial.println("ATTENZIONE: Il codice è BLOCCANTE durante i delay!");
  Serial.println();
}

void loop() {
  // Lampeggio LED1 (1000ms)
  digitalWrite(LED1_PIN, HIGH);
  Serial.println("LED1 ON");
  delay(LED1_INTERVAL / 2);
  digitalWrite(LED1_PIN, LOW);
  Serial.println("LED1 OFF");
  delay(LED1_INTERVAL / 2);
  
  // Lampeggio LED2 (500ms)
  digitalWrite(LED2_PIN, HIGH);
  Serial.println("LED2 ON");
  delay(LED2_INTERVAL / 2);
  digitalWrite(LED2_PIN, LOW);
  Serial.println("LED2 OFF");
  delay(LED2_INTERVAL / 2);
  
  // Lampeggio LED3 (200ms)
  digitalWrite(LED3_PIN, HIGH);
  Serial.println("LED3 ON");
  delay(LED3_INTERVAL / 2);
  digitalWrite(LED3_PIN, LOW);
  Serial.println("LED3 OFF");
  delay(LED3_INTERVAL / 2);
  
  // PROBLEMA: Durante ogni delay(), il microcontrollore è BLOCCATO
  // Non può eseguire altre operazioni!
  // I LED non lampeggiano veramente in modo indipendente.
}

/**
 * SVANTAGGI APPROCCIO SEQUENZIALE:
 * 
 * 1. LOOP BLOCCATO: durante delay() il loop() è fermo e non può fare altro
 *    (sull'ESP32 delay() sospende il task del loop: la CPU è libera, ma il
 *    resto del programma aspetta lo stesso)
 * 2. NESSUN PARALLELISMO: I LED non lampeggiano contemporaneamente
 * 3. TIMING RIGIDO: Impossibile avere intervalli diversi simultanei
 * 4. NON REATTIVO: Non può rispondere a eventi esterni (pulsanti, sensori)
 * 5. SCALABILITÀ ZERO: Aggiungere più task blocca ulteriormente il sistema
 * 
 * QUANDO USARLO:
 * - Solo per sketch molto semplici
 * - Quando NON serve reattività
 * - Per prototipi veloci
 * 
 * OUTPUT SERIALE ATTESO:
 * LED1 ON
 * LED1 OFF
 * LED2 ON
 * LED2 OFF
 * LED3 ON
 * LED3 OFF
 * [ciclo ripete]
 */
