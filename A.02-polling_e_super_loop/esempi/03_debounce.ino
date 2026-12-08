/*
 * Esempio 03 – Il debounce del pulsante
 * Capitolo 4, paragrafo 4.4
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Lo stesso pulsante (BTN1, GPIO 18) viene letto in due modi:
 *   - "grezzo": ogni passaggio da HIGH a LOW conta come una pressione;
 *     a ogni pressione cambia stato il LED1 (GPIO 25);
 *   - "con debounce": la lettura deve restare stabile per 30 ms;
 *     a ogni pressione cambia stato il LED2 (GPIO 26).
 *
 * Premi il pulsante una decina di volte e confronta i due contatori sul
 * monitor seriale (115200 baud). I contatti meccanici rimbalzano: il
 * contatore grezzo cresce più del dovuto e il LED1 a volte "non cambia"
 * (ha cambiato stato due volte). In Wokwi il pulsante simula i rimbalzi.
 */

const int BTN = 18;
const int LED_GREZZO = 25;
const int LED_FILTRATO = 26;
const unsigned long T_DEBOUNCE = 30;   // ms

uint32_t contaGrezze = 0, contaFiltrate = 0;

// Lettura grezza: rileva il fronte HIGH -> LOW, senza filtro
bool premutoGrezzo() {
  static bool prima = HIGH;
  bool ora = digitalRead(BTN);
  bool fronte = (prima == HIGH && ora == LOW);
  prima = ora;
  return fronte;
}

// Lettura con debounce: accetta un nuovo livello solo se è stabile da 30 ms
bool premutoFiltrato() {
  static bool statoStabile = HIGH, ultimaLettura = HIGH;
  static unsigned long tCambio = 0;
  bool lettura = digitalRead(BTN);
  if (lettura != ultimaLettura) {      // è cambiato qualcosa: riparte l'attesa
    tCambio = millis();
    ultimaLettura = lettura;
  }
  if (millis() - tCambio >= T_DEBOUNCE && lettura != statoStabile) {
    statoStabile = lettura;
    return statoStabile == LOW;        // true solo alla pressione
  }
  return false;
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
  pinMode(LED_GREZZO, OUTPUT);
  pinMode(LED_FILTRATO, OUTPUT);
  Serial.println("Premi BTN1 e confronta i contatori");
}

void loop() {
  bool cambiato = false;

  if (premutoGrezzo()) {
    contaGrezze++;
    digitalWrite(LED_GREZZO, !digitalRead(LED_GREZZO));
    cambiato = true;
  }
  if (premutoFiltrato()) {
    contaFiltrate++;
    digitalWrite(LED_FILTRATO, !digitalRead(LED_FILTRATO));
    cambiato = true;
  }
  if (cambiato) {
    Serial.printf("grezze: %3lu   con debounce: %3lu   rimbalzi contati in piu': %lu\n",
                  contaGrezze, contaFiltrate, contaGrezze - contaFiltrate);
  }
}

/*
 * Prova anche:
 * - porta T_DEBOUNCE a 1 ms e poi a 300 ms: che cosa succede nei due casi?
 * - tieni premuto il pulsante: perché il contatore con debounce aumenta
 *   una sola volta?
 */
