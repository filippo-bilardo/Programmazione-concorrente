/*
 * Esempio 02 – Codice bloccante e codice non bloccante a confronto
 * Capitolo 4, paragrafi 4.2 e 4.3
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Tre attività:
 *   1. il LED1 (GPIO 25) cambia stato ogni 500 ms;
 *   2. ogni 2 s si legge il potenziometro (GPIO 34) e si stampa un resoconto;
 *   3. ogni pressione di BTN1 (GPIO 18) accende o spegne il LED2 (GPIO 26).
 *
 * Con VERSIONE_BLOCCANTE = 1 le attività sono scritte con delay(),
 * con VERSIONE_BLOCCANTE = 0 con millis(). Prova le due versioni e confronta
 * il resoconto sul monitor seriale (115200 baud):
 *   - quanto resta davvero acceso e spento il LED1;
 *   - quante pressioni del pulsante il loop() ha visto, rispetto a quelle reali.
 *
 * Le pressioni "reali" sono contate da un interrupt, usato qui solo come
 * strumento di misura: gli interrupt li studierai nel capitolo 6.
 */

#define VERSIONE_BLOCCANTE 1   // 1 = con delay(), 0 = con millis()

const int LED_LAMPEGGIO = 25;
const int LED_ALLARME = 26;
const int BTN = 18;
const int POT = 34;

// ---------- Strumento di misura: le pressioni reali (interrupt) ----------
volatile uint32_t pressioniReali = 0;
volatile uint32_t tUltimoFronte = 0;

void IRAM_ATTR fronteSulPulsante() {
  uint32_t t = millis();
  // Conta una pressione solo se il pin è basso e il fronte precedente è
  // lontano più di 30 ms: così i rimbalzi dei contatti non vengono contati.
  if (digitalRead(BTN) == LOW && t - tUltimoFronte > 30) {
    pressioniReali++;
  }
  tUltimoFronte = t;
}

// ---------- Attività 1: lampeggio, con misura dei tempi reali ----------
bool ledAcceso = false;
uint32_t tUltimoCambio = 0;
uint32_t durataAcceso = 0, durataSpento = 0;   // ultime durate misurate

void cambiaLed(bool acceso) {
  uint32_t ora = millis();
  if (ledAcceso) durataAcceso = ora - tUltimoCambio;   // stava acceso fino a ora
  else           durataSpento = ora - tUltimoCambio;
  tUltimoCambio = ora;
  ledAcceso = acceso;
  digitalWrite(LED_LAMPEGGIO, acceso);
}

// ---------- Attività 2: sensore e resoconto ----------
uint32_t pressioniViste = 0;

void leggiSensore() {
  int valore = analogRead(POT);          // da 0 a 4095 (ADC a 12 bit)
  Serial.printf("[%6lu ms] pot=%4d | LED1 acceso %4lu ms, spento %4lu ms | pressioni viste %lu su %lu\n",
                millis(), valore, durataAcceso, durataSpento,
                pressioniViste, pressioniReali);   // lettura di 32 bit: atomica sull'ESP32
}

// ---------- Attività 3: pulsante con debounce (paragrafo 4.4) ----------
bool pulsantePremuto() {                // true una sola volta per pressione
  static bool statoStabile = HIGH, ultimaLettura = HIGH;
  static uint32_t tCambio = 0;
  bool lettura = digitalRead(BTN);
  if (lettura != ultimaLettura) tCambio = millis();
  ultimaLettura = lettura;
  if (millis() - tCambio > 30 && lettura != statoStabile) {
    statoStabile = lettura;
    return statoStabile == LOW;         // premuto = LOW (INPUT_PULLUP)
  }
  return false;
}

void controllaPulsante() {
  if (pulsantePremuto()) {
    pressioniViste++;
    digitalWrite(LED_ALLARME, !digitalRead(LED_ALLARME));
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_LAMPEGGIO, OUTPUT);
  pinMode(LED_ALLARME, OUTPUT);
  pinMode(BTN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN), fronteSulPulsante, CHANGE);
#if VERSIONE_BLOCCANTE
  Serial.println("Versione BLOCCANTE (delay): premi BTN1 piu' volte e guarda il resoconto");
#else
  Serial.println("Versione NON BLOCCANTE (millis): premi BTN1 piu' volte e guarda il resoconto");
#endif
}

#if VERSIONE_BLOCCANTE

void loop() {
  cambiaLed(true);
  delay(500);
  cambiaLed(false);
  delay(500);
  leggiSensore();
  delay(2000);
  controllaPulsante();     // letto una volta ogni 3 s!
}

#else

void loop() {
  static uint32_t tLed = 0, tSensore = 0;
  uint32_t ora = millis();

  if (ora - tLed >= 500) {             // attività 1
    tLed = ora;
    cambiaLed(!ledAcceso);
  }
  if (ora - tSensore >= 2000) {        // attività 2
    tSensore = ora;
    leggiSensore();
  }
  controllaPulsante();                 // attività 3: a ogni giro
}

#endif

/*
 * Che cosa osservare
 * - Versione bloccante: il LED1 resta acceso 500 ms e spento 2500 ms; il
 *   resoconto arriva ogni 3 s; molte pressioni brevi non vengono viste.
 * - Versione non bloccante: il LED1 resta acceso e spento 500 ms; il
 *   resoconto arriva ogni 2 s; le pressioni viste sono uguali a quelle reali.
 */
