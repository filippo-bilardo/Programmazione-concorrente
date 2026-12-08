// Esempio 01 – Tre LED comandati da un interrupt da timer: la versione minima.
// Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
// LED1 su GPIO 25 (1000 ms), LED2 su GPIO 26 (500 ms), LED3 su GPIO 27 (200 ms).

const int LED1 = 25;
const int LED2 = 26;
const int LED3 = 27;

hw_timer_t *timer = NULL;

// ARDUINO_ISR_ATTR mette la ISR nella RAM interna (IRAM): deve poter
// girare anche quando la memoria flash è occupata.
void ARDUINO_ISR_ATTR aggiornaLed() {
  static int tick = 0;
  ++tick;

  if (tick % 2 == 0) {  // Ogni 200 ms
    digitalWrite(LED3, !digitalRead(LED3));
  }
  if (tick % 5 == 0) {  // Ogni 500 ms
    digitalWrite(LED2, !digitalRead(LED2));
  }
  if (tick == 10) {     // Ogni 1000 ms, riparte il conteggio
    digitalWrite(LED1, !digitalRead(LED1));
    tick = 0;
  }
}

void setup() {
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);

  timer = timerBegin(1000000);                // contatore a 1 MHz: un tick ogni 1 µs
  timerAttachInterrupt(timer, &aggiornaLed);  // ISR da chiamare
  timerAlarm(timer, 100000, true, 0);         // allarme ogni 100000 µs = 100 ms, ripetuto per sempre
}

void loop() {
  // I LED sono gestiti dall'interrupt.
}
