/*
 * Esempio 06 – Un super-loop con quattro attività indipendenti
 * Capitolo 4, paragrafo 4.6
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Attività                         Periodo        Collegamento
 *   1. pulsante con debounce       a ogni giro    BTN1, GPIO 18
 *   2. "temperatura"               5 s            potenziometro, GPIO 34
 *   3. LED di stato (heartbeat)    500 ms         LED1, GPIO 25
 *   4. messaggio periodico         10 s           monitor seriale
 *
 * La temperatura è simulata con il potenziometro (0–4095 diventa 0–50 °C).
 * Con un sensore LM35 sul GPIO 35 useresti invece:
 *   float gradi = analogReadMilliVolts(35) / 10.0;   // 10 mV per grado
 *
 * Ogni attività ha: una costante per il periodo, una variabile per
 * l'ultimo istante e un blocco if. Prova ad aggiungere una quinta attività
 * (per esempio il LED2 che lampeggia ogni 300 ms) e nota quante righe
 * devi toccare: nel capitolo 7 la stessa idea diventa uno scheduler a tabella.
 */

const int BTN = 18;
const int POT = 34;
const int LED_STATO = 25;
const int LED_PULSANTE = 26;

const unsigned long T_TEMP = 5000, T_STATO = 500, T_TIMER = 10000;
unsigned long tTemp = 0, tStato = 0, tTimer = 0;
uint32_t pressioni = 0;

bool pulsantePremuto() {               // funzione del paragrafo 4.4
  static bool statoStabile = HIGH, ultimaLettura = HIGH;
  static unsigned long tCambio = 0;
  bool lettura = digitalRead(BTN);
  if (lettura != ultimaLettura) tCambio = millis();
  ultimaLettura = lettura;
  if (millis() - tCambio > 30 && lettura != statoStabile) {
    statoStabile = lettura;
    return statoStabile == LOW;
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  pinMode(LED_STATO, OUTPUT);
  pinMode(LED_PULSANTE, OUTPUT);
}

void loop() {
  unsigned long ora = millis();

  if (pulsantePremuto()) {                       // 1: a ogni giro
    pressioni++;
    digitalWrite(LED_PULSANTE, !digitalRead(LED_PULSANTE));
    Serial.printf("[%6lu ms] Pulsante premuto (%lu)\n", ora, pressioni);
  }
  if (ora - tTemp >= T_TEMP) {                   // 2: temperatura ogni 5 s
    tTemp = ora;
    float gradi = analogRead(POT) * 50.0 / 4095;
    Serial.printf("[%6lu ms] Temperatura: %.1f C\n", ora, gradi);
  }
  if (ora - tStato >= T_STATO) {                 // 3: heartbeat ogni 500 ms
    tStato = ora;
    digitalWrite(LED_STATO, !digitalRead(LED_STATO));
  }
  if (ora - tTimer >= T_TIMER) {                 // 4: messaggio ogni 10 s
    tTimer = ora;
    Serial.printf("[%6lu ms] Sistema attivo da %lu s, %lu pressioni\n", ora, ora / 1000, pressioni);
  }
}
