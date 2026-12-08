/*
 * Materiale per l'esercizio 03 – Trova le istruzioni bloccanti
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Lo sketch FUNZIONA, ma è lento e poco reattivo. Le attività sono:
 *   - lampeggio del LED1 (GPIO 25) ogni 500 ms;
 *   - lettura del potenziometro (GPIO 34) e stampa ogni 2 s;
 *   - pulsante BTN1 (GPIO 18): a ogni pressione cambia stato il LED2 (GPIO 26);
 *   - comando seriale "reset": azzera il contatore delle pressioni;
 *   - attesa che il pulsante venga rilasciato prima di proseguire.
 *
 * Il loop() misura e stampa la propria durata. Il tuo compito è descritto
 * nel testo dell'esercizio: NON modificare la parte che misura il tempo.
 */

const int LED1 = 25, LED2 = 26, BTN = 18, POT = 34;
int pressioni = 0;

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(1000);
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(BTN, INPUT_PULLUP);
}

void loop() {
  unsigned long inizio = millis();      // --- misura: non modificare ---

  // Attività 1: lampeggio
  digitalWrite(LED1, HIGH);
  delay(250);
  digitalWrite(LED1, LOW);
  delay(250);

  // Attività 2: sensore
  static unsigned long tSensore = 0;
  if (millis() - tSensore >= 2000) {
    tSensore = millis();
    Serial.print("Potenziometro: ");
    Serial.println(analogRead(POT));
  }

  // Attività 3: pulsante
  if (digitalRead(BTN) == LOW) {
    pressioni++;
    digitalWrite(LED2, !digitalRead(LED2));
    Serial.print("Pressioni: ");
    Serial.println(pressioni);
    delay(50);                           // "anti-rimbalzo"
    while (digitalRead(BTN) == LOW) { }  // aspetta il rilascio
  }

  // Attività 4: comandi seriali
  if (Serial.available()) {
    String comando = Serial.readString();
    comando.trim();
    if (comando == "reset") {
      pressioni = 0;
      Serial.println("Contatore azzerato");
    }
  }

  // --- misura: non modificare ---
  unsigned long durata = millis() - inizio;
  static unsigned long tStampa = 0;
  if (millis() - tStampa >= 1000) {
    tStampa = millis();
    Serial.print("Durata dell'ultimo giro: ");
    Serial.print(durata);
    Serial.println(" ms");
  }
}
