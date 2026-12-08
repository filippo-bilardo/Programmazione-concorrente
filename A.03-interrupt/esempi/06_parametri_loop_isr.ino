/*
 * Esempio 06 – Dal loop() all'ISR: parametri che devono restare coerenti
 * Capitolo 6, paragrafi 6.4 e 6.6
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Collegamenti (circuito comune della parte A)
 *   Potenziometro GPIO 34: luminosità del LED1
 *   LED1 GPIO 25: PWM "software" generato dall'ISR del timer
 *   LED2 GPIO 26: lampeggia a ogni anomalia rilevata dall'ISR
 *
 * Un timer genera un interrupt ogni 100 us (10 kHz). L'ISR conta da 0 a 99
 * e tiene acceso LED1 per tOn tick e spento per tOff tick: un PWM a 100 Hz.
 * Il loop() legge il potenziometro e calcola i due parametri, che devono
 * sempre rispettare tOn + tOff == 100. L'ISR controlla questa regola a ogni
 * tick e conta le volte in cui la trova violata (anomalie).
 *
 * Il loop() scrive tOn e tOff in due istruzioni separate. Tra le due c'è
 * una pausa di 300 us che simula un calcolo e ALLARGA APPOSTA la finestra:
 * senza protezione l'ISR (ogni 100 us) cade quasi sempre lì in mezzo.
 *
 *   - Versione normale: il loop() copia i due valori in una sezione critica,
 *     l'ISR li legge in una sezione critica. Anomalie: sempre zero.
 *   - Con SENZA_SEZIONE_CRITICA: muovi il potenziometro e guarda crescere
 *     le anomalie (e il LED2 che lampeggia).
 *
 * Domanda: togliendo la pausa le anomalie diventano rarissime. Il programma
 * è diventato corretto? (No: l'ISR può ancora cadere tra le due scritture,
 * solo più di rado. L'errore è diventato più difficile da trovare, non è sparito.)
 */

// #define SENZA_SEZIONE_CRITICA

const uint8_t POT = 34, LED_PWM = 25, LED_ANOMALIA = 26;
const uint32_t PERIODO = 100;               // tick per periodo PWM (100 x 100 us = 10 ms)

hw_timer_t *timer = NULL;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// ---- parametri: scritti SOLO dal loop(), letti dall'ISR ----
volatile uint32_t tOn  = 50;
volatile uint32_t tOff = 50;

// ---- risultati: scritti SOLO dall'ISR, letti dal loop() ----
volatile uint32_t anomalie = 0;
volatile uint32_t tickTotali = 0;

void IRAM_ATTR isrTimer() {
  static uint32_t conteggio = 0;
  uint32_t on, off;
#ifdef SENZA_SEZIONE_CRITICA
  on = tOn;
  off = tOff;
#else
  portENTER_CRITICAL_ISR(&mux);
  on = tOn;                                 // le due letture sono coerenti
  off = tOff;
  portEXIT_CRITICAL_ISR(&mux);
#endif
  if (on + off != PERIODO) anomalie++;      // coppia che non è mai esistita

  digitalWrite(LED_PWM, conteggio < on ? HIGH : LOW);
  conteggio = (conteggio + 1) % PERIODO;
  tickTotali++;
}

void aggiornaParametri(uint32_t nuovoOn) {
  uint32_t nuovoOff = PERIODO - nuovoOn;
#ifdef SENZA_SEZIONE_CRITICA
  tOn = nuovoOn;
  delayMicroseconds(300);                   // "calcolo": finestra allargata apposta
  tOff = nuovoOff;
#else
  delayMicroseconds(300);                   // stesso "calcolo", ma FUORI dalla sezione critica
  portENTER_CRITICAL(&mux);
  tOn = nuovoOn;                            // la sezione critica dura pochi cicli di clock
  tOff = nuovoOff;
  portEXIT_CRITICAL(&mux);
#endif
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PWM, OUTPUT);
  pinMode(LED_ANOMALIA, OUTPUT);
  timer = timerBegin(1000000);              // 1 MHz: 1 tick del contatore = 1 us
  timerAttachInterrupt(timer, &isrTimer);
  timerAlarm(timer, 100, true, 0);          // interrupt ogni 100 us
#ifdef SENZA_SEZIONE_CRITICA
  Serial.println("Versione SENZA sezione critica: muovi il potenziometro");
#else
  Serial.println("Versione CON sezione critica: muovi il potenziometro");
#endif
}

void loop() {
  static unsigned long tPot = 0, tStampa = 0, tLampo = 0;
  static uint32_t ultimoOn = 0, anomalieViste = 0;
  unsigned long ora = millis();

  if (ora - tPot >= 20) {                   // 50 letture al secondo
    tPot = ora;
    uint32_t nuovoOn = map(analogRead(POT), 0, 4095, 0, PERIODO);
    if (nuovoOn != ultimoOn) {              // si scrive solo quando cambia
      ultimoOn = nuovoOn;
      aggiornaParametri(nuovoOn);
    }
  }

  uint32_t a = anomalie;                    // lettura a 32 bit: atomica
  if (a != anomalieViste) { anomalieViste = a; tLampo = ora; }
  digitalWrite(LED_ANOMALIA, a > 0 && ora - tLampo < 100);

  if (ora - tStampa >= 1000) {
    tStampa = ora;
    Serial.printf("luminosita %3lu%% | tick dell'ISR %lu | anomalie %lu\n",
                  ultimoOn, tickTotali, a);
  }
}
