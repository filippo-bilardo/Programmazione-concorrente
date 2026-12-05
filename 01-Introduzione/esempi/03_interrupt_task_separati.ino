/*
 * Due task attivati da interrupt su Arduino Uno/Mega con TimerOne.
 * Il timer scandisce il lampeggio del LED integrato. Il pulsante
 * controlla un secondo LED, che resta acceso finché lo tieni premuto.
 * Le routine di interrupt (ISR) segnalano gli eventi. Il loop()
 * esegue i task, uno alla volta, quando ricevono il loro evento.
 *
 * Collega il pulsante tra D2 e GND. Per il LED esterno collega
 * l'anodo a D8 attraverso una resistenza da 220 ohm e il catodo a GND.
 */
#include <TimerOne.h>

const int PULSANTE = 2;
const int LED_PULSANTE = 8;
const unsigned long ANTIRIMBALZO_MS = 30;

// Le ISR scrivono questi flag e il loop() li legge. Con volatile il
// compilatore accede alla variabile ogni volta. Più eventi prima
// della lettura possono confluire in una sola segnalazione.
volatile bool timerScattato = false;
volatile bool pulsanteCambiato = false;

// Le ISR tornano subito al codice interrotto dopo aver alzato un flag.
void segnalaTimer() {
  timerScattato = true;
}

void segnalaPulsante() {
  pulsanteCambiato = true;
}

void taskLampeggio() {
  digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
}

void taskPulsante(int livelloPulsante) {
  // Con INPUT_PULLUP, il pulsante premuto porta D2 a LOW.
  digitalWrite(LED_PULSANTE, livelloPulsante == LOW ? HIGH : LOW);
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(LED_PULSANTE, OUTPUT);
  pinMode(PULSANTE, INPUT_PULLUP);

  // Il primo loop() acquisisce lo stato iniziale. CHANGE attiva poi
  // la ISR sia alla pressione sia al rilascio del pulsante.
  pulsanteCambiato = true;
  attachInterrupt(digitalPinToInterrupt(PULSANTE), segnalaPulsante, CHANGE);
  Timer1.initialize(500000);  // Il periodo è in microsecondi (500 ms).
  Timer1.attachInterrupt(segnalaTimer);
}

void loop() {
  // Queste variabili conservano lo stato dell'antirimbalzo tra i giri del loop().
  static bool attesaAntirimbalzo = false;
  static unsigned long ultimoCambio = 0;
  static int livelloPulsante = HIGH;

  // Disattiva gli interrupt per il tempo necessario a copiare e azzerare
  // i flag. Una ISR tra la lettura e l'azzeramento perderebbe il suo segnale.
  noInterrupts();
  bool eseguiLampeggio = timerScattato;
  bool rilevatoCambio = pulsanteCambiato;
  timerScattato = false;
  pulsanteCambiato = false;
  if (rilevatoCambio) {
    // Acquisisci il livello da confermare dopo l'attesa antirimbalzo.
    livelloPulsante = digitalRead(PULSANTE);
  }
  interrupts();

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
