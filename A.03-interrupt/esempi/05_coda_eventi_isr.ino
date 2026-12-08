/*
 * Esempio 05 – Dall'ISR al loop(): una coda circolare di eventi
 * Capitolo 6, paragrafo 6.6
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Collegamenti (circuito comune della parte A)
 *   BTN1 GPIO 18, BTN2 GPIO 19 verso GND (INPUT_PULLUP), interrupt su CHANGE
 *   LED1 GPIO 25: acceso se la coda contiene eventi non ancora letti
 *   LED2 GPIO 26: acceso se almeno un evento è andato perso (coda piena)
 *   LED3 GPIO 27: battito del loop()
 *
 * Ogni fronte dei pulsanti (pressione, rilascio e anche ogni rimbalzo)
 * diventa un evento con pulsante, livello e istante in microsecondi.
 * Le ISR (produttori) mettono gli eventi in una coda circolare; il loop()
 * (consumatore) li stampa con il tempo trascorso dal precedente: i rimbalzi
 * si riconoscono perché distano pochi microsecondi o millisecondi.
 *
 * La coda NON usa un contatore condiviso e NON usa sezioni critiche:
 *   - iScrivi è scritto solo dalle ISR, iLeggi solo dal loop();
 *   - un posto resta sempre vuoto per distinguere "piena" da "vuota";
 *   - l'ISR scrive i dati PRIMA di aggiornare iScrivi.
 * Le due ISR non si interrompono a vicenda: sull'ESP32 tutti gli interrupt
 * dei GPIO passano dallo stesso gestore, uno alla volta, sullo stesso core.
 *
 * Esperimento: togli il commento a LOOP_LENTO. Il loop() si ferma per
 * un secondo a ogni giro: premi più volte i pulsanti e osserva che gli
 * eventi arrivano tutti, in ritardo, finché la coda non si riempie.
 */

// #define LOOP_LENTO

const uint8_t BTN1 = 18, BTN2 = 19;
const uint8_t LED_IN_CODA = 25, LED_PERSI = 26, LED_BATTITO = 27;

// ---------------- la coda circolare ----------------
const uint32_t N = 32;                      // al massimo N-1 eventi in attesa
volatile uint32_t evIstante[N];             // dati degli eventi (array paralleli)
volatile uint8_t  evPulsante[N];
volatile uint8_t  evLivello[N];
volatile uint32_t iScrivi = 0;              // scritto SOLO dalle ISR
volatile uint32_t iLeggi  = 0;              // scritto SOLO dal loop()
volatile uint32_t persi   = 0;              // scritto SOLO dalle ISR

// Chiamata solo dalle ISR: aggiunge un evento o lo conta come perso
void IRAM_ATTR accoda(uint8_t pulsante, uint8_t pin) {
  uint32_t i = iScrivi;
  uint32_t prossimo = (i + 1) % N;
  if (prossimo == iLeggi) {                 // piena: si scarta, non si aspetta
    persi++;
    return;
  }
  evIstante[i]  = micros();                 // 1. scrive tutti i dati...
  evPulsante[i] = pulsante;
  evLivello[i]  = digitalRead(pin);
  iScrivi = prossimo;                       // 2. ...poi "pubblica" l'evento
}

void IRAM_ATTR isrBtn1() { accoda(1, BTN1); }
void IRAM_ATTR isrBtn2() { accoda(2, BTN2); }

uint32_t eventiInCoda() {                   // letto dal loop(): solo per le statistiche
  return (iScrivi + N - iLeggi) % N;
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(LED_IN_CODA, OUTPUT);
  pinMode(LED_PERSI, OUTPUT);
  pinMode(LED_BATTITO, OUTPUT);
  attachInterrupt(digitalPinToInterrupt(BTN1), isrBtn1, CHANGE);
  attachInterrupt(digitalPinToInterrupt(BTN2), isrBtn2, CHANGE);
  Serial.printf("Coda di %lu posti (%lu eventi al massimo). Premi BTN1 e BTN2.\n", N, N - 1);
}

void loop() {
  static uint32_t tPrecedente = 0, occupazioneMax = 0, persiVisti = 0;
  static unsigned long tBattito = 0;

  uint32_t occupazione = eventiInCoda();
  if (occupazione > occupazioneMax) occupazioneMax = occupazione;

  // ---- consumatore: svuota la coda ----
  while (iLeggi != iScrivi) {
    uint32_t i = iLeggi;
    uint32_t t = evIstante[i];              // 1. legge i dati...
    uint8_t  p = evPulsante[i];
    uint8_t  l = evLivello[i];
    iLeggi = (i + 1) % N;                   // 2. ...poi libera il posto

    uint32_t delta = t - tPrecedente;
    tPrecedente = t;
    Serial.printf("BTN%u %-10s a %10lu us  (+%lu us)%s\n", p,
                  l == LOW ? "premuto" : "rilasciato", t, delta,
                  delta < 20000 ? "  <- rimbalzo?" : "");
  }

  uint32_t p = persi;                       // una lettura a 32 bit: atomica
  if (p != persiVisti) {
    Serial.printf("!! eventi persi finora: %lu (occupazione massima %lu su %lu)\n",
                  p, occupazioneMax, N - 1);
    persiVisti = p;
  }

  // ---- LED di stato ----
  digitalWrite(LED_IN_CODA, iLeggi != iScrivi);
  digitalWrite(LED_PERSI, p > 0);
  if (millis() - tBattito >= 250) {
    tBattito = millis();
    digitalWrite(LED_BATTITO, !digitalRead(LED_BATTITO));
  }

#ifdef LOOP_LENTO
  Serial.printf("(loop lento: %lu eventi in attesa nella coda)\n", eventiInCoda());
  delay(1000);                              // nel frattempo le ISR continuano a riempire la coda
#endif
}
