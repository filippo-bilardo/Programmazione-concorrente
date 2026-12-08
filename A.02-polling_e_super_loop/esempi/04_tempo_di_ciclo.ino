/*
 * Esempio 04 – Misurare il tempo di ciclo del super-loop
 * Capitolo 4, paragrafo 4.5
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Ogni secondo lo sketch stampa la durata minima, media e massima di un
 * giro del loop() e il numero di giri al secondo. La durata massima è la
 * latenza peggiore con cui il pulsante può essere servito.
 *
 * Con ATTIVITA_LENTA = 1 si aggiunge un'attività che ogni 100 ms impiega
 * 5 ms (come l'aggiornamento di un display lento): guarda come cambiano il
 * massimo e la media, mentre il minimo resta lo stesso.
 *
 * Il GPIO 27 (LED3) cambia stato a ogni giro: con un oscilloscopio o un
 * analizzatore logico vedi la durata dei giri e il loro jitter.
 */

#define ATTIVITA_LENTA 0       // 1 = aggiunge un'attività da 5 ms ogni 100 ms

const int LED_LAMPEGGIO = 25;
const int BTN = 18;
const int PIN_DEBUG = 27;

uint32_t giri = 0;
uint32_t durataMin = UINT32_MAX, durataMax = 0;
uint64_t durataTotale = 0;

void setup() {
  Serial.begin(115200);
  pinMode(LED_LAMPEGGIO, OUTPUT);
  pinMode(PIN_DEBUG, OUTPUT);
  pinMode(BTN, INPUT_PULLUP);
}

void loop() {
  static bool livelloDebug = false;
  static uint32_t tLed = 0, tLenta = 0, tResoconto = 0;
  static bool ledAcceso = false;

  uint32_t inizio = micros();
  livelloDebug = !livelloDebug;
  digitalWrite(PIN_DEBUG, livelloDebug);       // un fronte a ogni giro

  // --- le attività del super-loop ---
  uint32_t ora = millis();
  if (ora - tLed >= 500) {                      // lampeggio
    tLed = ora;
    ledAcceso = !ledAcceso;
    digitalWrite(LED_LAMPEGGIO, ledAcceso);
  }
  if (digitalRead(BTN) == LOW) {                // pulsante, a ogni giro
    // qui reagiremmo alla pressione
  }
#if ATTIVITA_LENTA
  if (ora - tLenta >= 100) {                    // attività lenta
    tLenta = ora;
    delayMicroseconds(5000);                    // simula 5 ms di lavoro
  }
#endif

  // --- misura del giro (esclusa la stampa del resoconto) ---
  uint32_t durata = micros() - inizio;
  giri++;
  durataTotale += durata;
  if (durata < durataMin) durataMin = durata;
  if (durata > durataMax) durataMax = durata;

  // --- resoconto ogni secondo ---
  if (ora - tResoconto >= 1000) {
    tResoconto = ora;
    Serial.printf("giri/s: %7lu | durata min %5lu us, media %5lu us, max %5lu us\n",
                  giri, durataMin, (uint32_t)(durataTotale / giri), durataMax);
    giri = 0;
    durataTotale = 0;
    durataMin = UINT32_MAX;
    durataMax = 0;
  }
}

/*
 * Nota: tra un giro e il successivo il core Arduino-ESP32 esegue anche un po'
 * di lavoro suo (per esempio controlla gli eventi della seriale). Per questo
 * i giri al secondo sono un po' meno di 1 000 000 / durata media.
 */
