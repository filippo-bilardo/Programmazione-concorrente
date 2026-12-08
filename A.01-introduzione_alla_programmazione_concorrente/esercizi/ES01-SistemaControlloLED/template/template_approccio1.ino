/**
 * ============================================================================
 * ES01 - Sistema Controllo LED con Pulsanti
 * Approccio 1: CODICE SEQUENZIALE (BLOCCANTE)
 * ============================================================================
 * 
 * OBIETTIVO:
 * Implementare controllo di 2 LED tramite 2 pulsanti usando delay().
 * 
 * SPECIFICHE:
 * - BTN1 (GPIO 18) controlla LED1 (GPIO 25 - rosso)
 * - BTN2 (GPIO 19) controlla LED2 (GPIO 26 - verde)
 * - Quando pulsante premuto: LED lampeggia (100ms ON, 100ms OFF)
 * - Quando pulsante rilasciato: LED spento
 * 
 * HARDWARE:
 * - Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x)
 * - GPIO 18: BTN1 verso GND (pull-up interno: premuto = LOW)
 * - GPIO 19: BTN2 verso GND (pull-up interno: premuto = LOW)
 * - GPIO 25: LED1 rosso (con resistenza 220Ω)
 * - GPIO 26: LED2 verde (con resistenza 220Ω)
 * 
 * LIMITAZIONI ATTESE:
 * - loop() fermo durante delay
 * - Se BTN1 premuto, BTN2 non risponde
 * - LED non lampeggiano contemporaneamente
 * 
 * TEMPO STIMATO: 30 minuti
 * ============================================================================
 */

// ========== DEFINIZIONE PIN ==========
const int BTN1_PIN = 18;  // Pulsante 1 (verso GND, INPUT_PULLUP)
const int BTN2_PIN = 19;  // Pulsante 2 (verso GND, INPUT_PULLUP)
const int LED1_PIN = 25;  // LED rosso
const int LED2_PIN = 26;  // LED verde

// ========== COSTANTI ==========
const int BLINK_INTERVAL = 100;   // Intervallo lampeggio (ms)
const int DEBOUNCE_DELAY = 50;    // Delay debouncing (ms)

void setup() {
  // Inizializza Serial Monitor
  Serial.begin(115200);
  Serial.println("=== ES01 - Approccio 1: Sequenziale ===");
  Serial.println("ATTENZIONE: Codice BLOCCANTE!");
  Serial.println();
  
  // Configura pin pulsanti come INPUT
  pinMode(BTN1_PIN, INPUT_PULLUP);  // premuto = LOW
  pinMode(BTN2_PIN, INPUT_PULLUP);
  
  // Configura pin LED come OUTPUT
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);
  
  // Spegni LED inizialmente
  digitalWrite(LED1_PIN, LOW);
  digitalWrite(LED2_PIN, LOW);
  
  Serial.println("Sistema inizializzato.");
  Serial.println("Premi BTN1 o BTN2 per controllare i LED.\n");
}

void loop() {
  // ========== GESTIONE BTN1 e LED1 ==========
  
  // TODO 1: Leggi stato BTN1
  // SUGGERIMENTO: usa digitalRead(BTN1_PIN). Con INPUT_PULLUP il pulsante
  // premuto legge LOW, quindi: digitalRead(BTN1_PIN) == LOW
  bool btn1_pressed = /* COMPLETA QUI */;
  
  if (btn1_pressed) {
    Serial.println("[BTN1] Premuto -> LED1 lampeggia");
    
    // TODO 2: Lampeggio LED1
    // - Accendi LED1
    // - Aspetta 100ms
    // - Spegni LED1
    // - Aspetta 100ms
    
    /* SCRIVI IL TUO CODICE QUI */
    
    
    
    
    
  } else {
    // TODO 3: Spegni LED1 quando BTN1 non premuto
    
    /* SCRIVI IL TUO CODICE QUI */
    
  }
  
  // ========== GESTIONE BTN2 e LED2 ==========
  
  // TODO 4: Implementa gestione BTN2 e LED2
  // (analogo a BTN1/LED1)
  
  /* SCRIVI IL TUO CODICE QUI */
  
  
  
  
  
  
  
  
  
  
  
}

/**
 * ============================================================================
 * DOMANDE DI VERIFICA (rispondi nei commenti)
 * ============================================================================
 * 
 * D1: Cosa succede se premi BTN1 e poi BTN2 rapidamente?
 * R1: ___________________________________________________________________
 *     ___________________________________________________________________
 * 
 * D2: Perché LED2 non risponde mentre LED1 lampeggia?
 * R2: ___________________________________________________________________
 *     ___________________________________________________________________
 * 
 * D3: Come migliorare la reattività senza cambiare approccio?
 * R3: ___________________________________________________________________
 *     ___________________________________________________________________
 * 
 * ============================================================================
 * TEST
 * ============================================================================
 * 
 * Test 1: Premi solo BTN1
 * Risultato atteso: LED1 lampeggia, LED2 spento
 * Risultato ottenuto: ___________________________________________________
 * 
 * Test 2: Premi solo BTN2
 * Risultato atteso: LED2 lampeggia, LED1 spento
 * Risultato ottenuto: ___________________________________________________
 * 
 * Test 3: Premi BTN1, poi BTN2 mentre BTN1 ancora premuto
 * Risultato atteso: LED1 continua lampeggiare, LED2 non risponde
 * Risultato ottenuto: ___________________________________________________
 * 
 * Test 4: Rilascia entrambi pulsanti
 * Risultato atteso: Entrambi LED spenti
 * Risultato ottenuto: ___________________________________________________
 * 
 * ============================================================================
 * NOTE IMPLEMENTATIVE
 * ============================================================================
 * 
 * PROBLEMA PRINCIPALE: LOOP BLOCCATO
 * 
 * Durante delay(), il loop() NON PUÒ:
 * - Leggere altri pulsanti
 * - Rispondere a eventi
 * - Eseguire altre operazioni
 * 
 * Questo approccio è adatto SOLO per:
 * - Sketch semplicissimi
 * - Prototipi veloci
 * - Dimostrazioni didattiche
 * 
 * Per applicazioni reali → Approccio 2 (polling) o superiore!
 * 
 * ============================================================================
 * ESERCIZIO BONUS
 * ============================================================================
 * 
 * Implementa debouncing semplice:
 * 
 * bool btn1_pressed = (digitalRead(BTN1_PIN) == LOW);
 * if (btn1_pressed) {
 *   delay(50);  // Attendi stabilizzazione
 *   if (digitalRead(BTN1_PIN) == LOW) {  // Ricontrolla
 *     // Pulsante veramente premuto
 *   }
 * }
 * 
 * ============================================================================
 */
