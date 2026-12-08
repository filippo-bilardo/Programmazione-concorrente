/*
 * Esempio 08 – Comunicare nel super-loop: l'ultimo valore e gli eventi
 * Capitolo 5, paragrafo 5.8
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Collegamenti (circuito comune della parte A)
 *   Potenziometro GPIO 34 (simula il sensore di umidità)
 *   BTN1 GPIO 18 verso GND (INPUT_PULLUP): cambia modalità
 *   LED1 GPIO 25: acceso in modalità manuale
 *   LED3 GPIO 27: lampeggia quando arriva una nuova misura
 *
 * I task e i canali che li collegano
 *   taskSensore()  --ultimaMisura (struct, un solo scrittore)-->  taskDisplay()
 *   taskPulsante() --flag oppure contatore di eventi-->           taskModalita()
 *
 * taskModalita() controlla gli eventi solo una volta al secondo, apposta:
 * è un consumatore lento. Premi BTN1 due volte di seguito, velocemente.
 *   - con il FLAG la seconda pressione si perde: la modalità cambia una volta;
 *   - con il CONTATORE (togli il commento a USA_CONTATORE) le pressioni sono
 *     elaborate entrambe e la modalità torna quella di partenza.
 */

// #define USA_CONTATORE

const uint8_t POT = 34, BTN1 = 18, LED_MANUALE = 25, LED_MISURA = 27;
const unsigned long T_SENSORE = 1000, T_DISPLAY = 2500, T_MODALITA = 1000;

// ---------------- canale 1: l'ultimo valore ----------------
struct Misura {
  int umidita;              // %
  float temperatura;        // °C, simulata
  unsigned long istante;    // millis() della lettura
  unsigned long numero;     // progressivo della misura
};
Misura ultimaMisura = { 0, 0, 0, 0 };   // scritta SOLO da taskSensore()

// ---------------- canale 2: l'evento del pulsante ----------------
#ifdef USA_CONTATORE
unsigned int eventiInAttesa = 0;         // ++ da taskPulsante(), -- da taskModalita()
#else
bool richiestaCambioModo = false;        // alzato da taskPulsante(), abbassato da taskModalita()
#endif
unsigned int pressioniTotali = 0;        // solo per il confronto finale
bool modoManuale = false;                // scritta SOLO da taskModalita()

// ---------------- i task ----------------
void taskSensore() {
  Misura m;
  m.umidita = map(analogRead(POT), 0, 4095, 0, 100);
  m.temperatura = 20.0 + (millis() / 1000 % 60) / 10.0;   // sale lentamente
  m.istante = millis();
  m.numero = ultimaMisura.numero + 1;
  ultimaMisura = m;                      // tutta la struct in una volta: sempre coerente
  digitalWrite(LED_MISURA, HIGH);        // segnale visivo breve (spento da loop())
}

void taskDisplay() {                     // legge, non modifica
  Serial.printf("[display] misura n.%lu: umidita %3d%%  T %.1f C  (letta %lu ms fa)\n",
                ultimaMisura.numero, ultimaMisura.umidita, ultimaMisura.temperatura,
                millis() - ultimaMisura.istante);
}

bool pulsantePremuto() {                 // debounce del paragrafo 4.4
  static bool stabile = HIGH, ultima = HIGH;
  static unsigned long tCambio = 0;
  bool l = digitalRead(BTN1);
  if (l != ultima) { ultima = l; tCambio = millis(); }
  if (millis() - tCambio >= 30 && l != stabile) { stabile = l; return l == LOW; }
  return false;
}

void taskPulsante() {                    // a ogni giro: produttore di eventi
  if (pulsantePremuto()) {
    pressioniTotali++;
#ifdef USA_CONTATORE
    eventiInAttesa++;
#else
    richiestaCambioModo = true;          // se era già alzato, questa pressione si perde
#endif
    Serial.printf("[pulsante] pressione n.%u a %lu ms\n", pressioniTotali, millis());
  }
}

unsigned int cambiDiModo = 0;            // per il confronto con pressioniTotali

unsigned int eventiPendenti() {          // eventi registrati ma non ancora elaborati
#ifdef USA_CONTATORE
  return eventiInAttesa;
#else
  return richiestaCambioModo ? 1 : 0;
#endif
}

void cambiaModo() {
  modoManuale = !modoManuale;
  cambiDiModo++;
  digitalWrite(LED_MANUALE, modoManuale);
  Serial.printf("[modalita] ora %s | pressioni %u, cambi di modo %u%s\n",
                modoManuale ? "MANUALE" : "AUTOMATICA", pressioniTotali, cambiDiModo,
                cambiDiModo + eventiPendenti() < pressioniTotali ? "  <-- eventi persi!" : "");
}

void taskModalita() {                    // ogni secondo: consumatore lento
#ifdef USA_CONTATORE
  while (eventiInAttesa > 0) {           // elabora TUTTI gli eventi arretrati
    eventiInAttesa--;
    cambiaModo();
  }
#else
  if (richiestaCambioModo) {
    richiestaCambioModo = false;         // l'evento è consumato
    cambiaModo();
  }
#endif
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(LED_MANUALE, OUTPUT);
  pinMode(LED_MISURA, OUTPUT);
#ifdef USA_CONTATORE
  Serial.println("Eventi gestiti con un CONTATORE");
#else
  Serial.println("Eventi gestiti con un FLAG");
#endif
}

void loop() {
  static unsigned long tSens = 0, tDisp = 0, tMod = 0;
  unsigned long ora = millis();

  taskPulsante();
  if (ora - tSens >= T_SENSORE)  { tSens = ora; taskSensore(); }
  if (ora - tDisp >= T_DISPLAY)  { tDisp = ora; taskDisplay(); }
  if (ora - tMod  >= T_MODALITA) { tMod  = ora; taskModalita(); }

  if (ora - ultimaMisura.istante >= 50) digitalWrite(LED_MISURA, LOW);
}
