// Arduino Uno/Mega con libreria TimerOne.
#include <TimerOne.h>

const int LED1 = 8;
const int LED2 = 9;
const int LED3 = 10;

void aggiornaLed() {
  static int tick = 0;
  ++tick;

  if (tick % 2 == 0) {  // Ogni 200 ms
    digitalWrite(LED3, !digitalRead(LED3));
  }
  if (tick % 5 == 0) {  // Ogni 500 ms
    digitalWrite(LED2, !digitalRead(LED2));
  }
  if (tick == 10) {    // Ogni 1000 ms, riparte il conteggio
    digitalWrite(LED1, !digitalRead(LED1));
    tick = 0;
  }
}

void setup() {
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);

  Timer1.initialize(100000);  // Un interrupt ogni 100 ms
  Timer1.attachInterrupt(aggiornaLed);
}

void loop() {
  // I LED sono gestiti dall'interrupt.
}
