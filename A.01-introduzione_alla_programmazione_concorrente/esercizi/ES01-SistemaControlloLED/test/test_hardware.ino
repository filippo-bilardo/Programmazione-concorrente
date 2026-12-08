/**
 * Test Hardware - Verifica Collegamenti
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Questo sketch testa LED e pulsanti per verificare collegamenti corretti.
 * Carica questo PRIMA di iniziare l'esercitazione!
 *
 * Collegamenti:
 * - GPIO 18: BTN1 verso GND (pull-up interno)
 * - GPIO 19: BTN2 verso GND (pull-up interno)
 * - GPIO 25: LED1 rosso con resistenza 220Ω
 * - GPIO 26: LED2 verde con resistenza 220Ω
 */

const int BTN1_PIN = 18;
const int BTN2_PIN = 19;
const int LED1_PIN = 25;
const int LED2_PIN = 26;

void setup() {
  Serial.begin(115200);
  Serial.println("=== TEST HARDWARE ES01 ===\n");

  pinMode(BTN1_PIN, INPUT_PULLUP);   // a riposo HIGH, premuto LOW
  pinMode(BTN2_PIN, INPUT_PULLUP);
  pinMode(LED1_PIN, OUTPUT);
  pinMode(LED2_PIN, OUTPUT);

  Serial.println("Test LED...");

  // Test LED1
  digitalWrite(LED1_PIN, HIGH);
  Serial.println("LED1 (rosso) dovrebbe essere ACCESO");
  delay(2000);
  digitalWrite(LED1_PIN, LOW);
  Serial.println("LED1 spento\n");
  delay(500);

  // Test LED2
  digitalWrite(LED2_PIN, HIGH);
  Serial.println("LED2 (verde) dovrebbe essere ACCESO");
  delay(2000);
  digitalWrite(LED2_PIN, LOW);
  Serial.println("LED2 spento\n");
  delay(500);

  Serial.println("Test LED completato!");
  Serial.println("Se LED non si accendono, verifica:");
  Serial.println("- Polarità LED (gamba lunga = anodo)");
  Serial.println("- Resistenze 220 ohm in serie");
  Serial.println("- Collegamenti GPIO 25 e 26\n");

  Serial.println("Test Pulsanti...");
  Serial.println("Premi BTN1 e BTN2 per testarli");
  Serial.println("(Premuto = 1, rilasciato = 0)\n");
}

void loop() {
  // Con INPUT_PULLUP il pulsante premuto legge LOW: invertiamo la lettura
  int btn1 = (digitalRead(BTN1_PIN) == LOW);
  int btn2 = (digitalRead(BTN2_PIN) == LOW);

  Serial.print("BTN1: ");
  Serial.print(btn1);
  Serial.print(" | BTN2: ");
  Serial.println(btn2);

  // LED seguono pulsanti (test visivo)
  digitalWrite(LED1_PIN, btn1);
  digitalWrite(LED2_PIN, btn2);

  delay(200);
}

/**
 * DIAGNOSTICA:
 *
 * PROBLEMA: LED non si accendono
 * - Verifica pin corretti (GPIO 25 e 26)
 * - Controlla polarità LED
 * - Misura tensione LED con multimetro (~2V rosso, ~3V verde; l'ESP32
 *   lavora a 3,3 V)
 *
 * PROBLEMA: Pulsanti sempre 0 o sempre 1
 * - Il pulsante deve collegare il GPIO a GND (non a 3V3)
 * - Verifica pinMode(..., INPUT_PULLUP)
 * - Non usare i GPIO 34-39: sono solo ingressi e non hanno pull-up interno
 *
 * PROBLEMA: Valori pulsanti instabili (0-1-0-1...)
 * - Bounce meccanico pulsante
 * - Aggiungi condensatore 0.1µF tra pin e GND
 */
