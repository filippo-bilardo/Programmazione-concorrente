/*
 * Esempio 03 – Due task attivati da interrupt.
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Il timer scandisce il lampeggio del LED integrato (GPIO 2). Il pulsante
 * controlla un secondo LED, che resta acceso finché lo tieni premuto.
 * Le routine di interrupt (ISR) segnalano gli eventi. Il loop()
 * esegue i task, uno alla volta, quando ricevono il loro evento.
 *
 * Collega il pulsante tra GPIO 18 e GND. Per il LED esterno collega
 * l'anodo a GPIO 25 attraverso una resistenza da 220 ohm e il catodo a GND.
 */

const int PULSANTE = 18;
const int LED_PULSANTE = 25;
const unsigned long ANTIRIMBALZO_MS = 30;

hw_timer_t *timer = NULL;

// Protegge i flag condivisi tra ISR e loop(). Sull'ESP32 la sezione
// critica si ottiene con un "portMUX" (uno spinlock) invece che con
// noInterrupts(): funziona anche quando i core sono due.
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// Le ISR scrivono questi flag e il loop() li legge. Con volatile il
// compilatore accede alla variabile ogni volta. Più eventi prima
// della lettura possono confluire in una sola segnalazione.
volatile bool timerScattato = false;
volatile bool pulsanteCambiato = false;

// Le ISR tornano subito al codice interrotto dopo aver alzato un flag.
void ARDUINO_ISR_ATTR segnalaTimer() {
  portENTER_CRITICAL_ISR(&mux);
  timerScattato = true;
  portEXIT_CRITICAL_ISR(&mux);
}

void ARDUINO_ISR_ATTR segnalaPulsante() {
  portENTER_CRITICAL_ISR(&mux);
  pulsanteCambiato = true;
  portEXIT_CRITICAL_ISR(&mux);
}

void taskLampeggio() {
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void taskPulsante(int livelloPulsante) {
  // Con INPUT_PULLUP, il pulsante premuto porta GPIO 18 a LOW.
  digitalWrite(LED_PULSANTE, livelloPulsante == LOW ? HIGH : LOW);
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);   // sul DevKit V1 il LED integrato è sul GPIO 2
  pinMode(LED_PULSANTE, OUTPUT);
  pinMode(PULSANTE, INPUT_PULLUP);

  // Il primo loop() acquisisce lo stato iniziale. CHANGE attiva poi
  // la ISR sia alla pressione sia al rilascio del pulsante.
  pulsanteCambiato = true;
  attachInterrupt(digitalPinToInterrupt(PULSANTE), segnalaPulsante, CHANGE);

  timer = timerBegin(1000000);                 // contatore a 1 MHz (1 tick = 1 µs)
  timerAttachInterrupt(timer, &segnalaTimer);
  timerAlarm(timer, 500000, true, 0);          // ogni 500 ms, per sempre
}

void loop() {
  // Queste variabili conservano lo stato dell'antirimbalzo tra i giri del loop().
  static bool attesaAntirimbalzo = false;
  static unsigned long ultimoCambio = 0;
  static int livelloPulsante = HIGH;

  // Sezione critica il più breve possibile: copia e azzera i flag.
  // Una ISR tra la lettura e l'azzeramento perderebbe il suo segnale.
  portENTER_CRITICAL(&mux);
  bool eseguiLampeggio = timerScattato;
  bool rilevatoCambio = pulsanteCambiato;
  timerScattato = false;
  pulsanteCambiato = false;
  portEXIT_CRITICAL(&mux);

  if (rilevatoCambio) {
    // Acquisisci il livello da confermare dopo l'attesa antirimbalzo.
    livelloPulsante = digitalRead(PULSANTE);
  }

  // Il lampeggio può proseguire anche mentre il pulsante si stabilizza.
  if (eseguiLampeggio) {
    taskLampeggio();
  }

  // I contatti meccanici possono produrre più transizioni per un solo gesto.
  // Ogni cambiamento rilevato fa ripartire l'attesa. Il loop() usa millis()
  // per verificare quando sono trascorsi 30 ms e poi aggiorna il LED.
  unsigned long adesso = millis();
  if (rilevatoCambio) {
    ultimoCambio = adesso;
    attesaAntirimbalzo = true;
  }
  if (attesaAntirimbalzo && adesso - ultimoCambio >= ANTIRIMBALZO_MS) {
    taskPulsante(livelloPulsante);
    attesaAntirimbalzo = false;
  }
}
