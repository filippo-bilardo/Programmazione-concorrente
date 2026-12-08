/*
 * Esempio 07 – Caso di studio: un sistema di irrigazione intelligente
 * Capitolo 4, paragrafo 4.8
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 * Libreria: "LiquidCrystal I2C" (Library Manager; in Wokwi: Library Manager → aggiungi).
 *
 * Collegamenti (il circuito per Wokwi è in 07_irrigazione_diagram.json)
 *   Sensore di umidità (o potenziometro)  GPIO 34
 *   Pompa (relè, qui simulata con un LED) GPIO 4
 *   Buzzer                                GPIO 23
 *   Pulsante modalità (verso GND)         GPIO 18
 *   LCD 16x2 I2C (indirizzo 0x27)         SDA 21, SCL 22
 *
 * Il sistema:
 *   1. legge l'umidità ogni secondo;
 *   2. accende la pompa sotto il 30% e la spegne sopra il 40% (isteresi);
 *   3. mostra umidità, pompa e modalità sull'LCD;
 *   4. suona il buzzer se l'umidità scende sotto il 20%;
 *   5. con il pulsante passa da automatico a manuale (pompa sempre accesa).
 * In più stampa un resoconto sul monitor seriale ogni 5 secondi.
 */

#include <LiquidCrystal_I2C.h>

const uint8_t PIN_UMIDITA  = 34;
const uint8_t PIN_POMPA    = 4;
const uint8_t PIN_BUZZER   = 23;
const uint8_t PIN_PULSANTE = 18;
LiquidCrystal_I2C lcd(0x27, 16, 2);

const unsigned long T_SENSORE = 1000, T_LCD = 1000, T_BUZZER = 2000, T_SERIALE = 5000, T_DEBOUNCE = 30;
const int SOGLIA_ON = 30, SOGLIA_OFF = 40, SOGLIA_CRITICA = 20;   // percentuali

// Stato condiviso: ogni variabile ha UN SOLO "scrittore"
int  umidita     = 100;     // scritta solo da taskSensore()
bool pompaAccesa = false;   // scritta solo da comandaPompa()
bool modoManuale = false;   // scritta solo da taskPulsante()

void comandaPompa(bool accesa) {
  pompaAccesa = accesa;
  digitalWrite(PIN_POMPA, accesa ? HIGH : LOW);
}

void taskSensore() {                          // ogni secondo
  // Sensore capacitivo: valore alto = terreno secco, quindi la scala è invertita
  umidita = map(analogRead(PIN_UMIDITA), 0, 4095, 100, 0);
  if (!modoManuale) {
    if (umidita < SOGLIA_ON)       comandaPompa(true);
    else if (umidita > SOGLIA_OFF) comandaPompa(false);   // tra 30 e 40: nessun cambio
  }
}

void taskLcd() {                              // ogni secondo, senza lcd.clear()
  char riga[17];
  snprintf(riga, sizeof riga, "Umidita: %3d%%   ", umidita);   // solo ASCII: niente "à"
  lcd.setCursor(0, 0);
  lcd.print(riga);
  snprintf(riga, sizeof riga, "Pompa:%-3s %s  ", pompaAccesa ? "ON" : "OFF",
           modoManuale ? "MAN " : "AUTO");
  lcd.setCursor(0, 1);
  lcd.print(riga);
}

void taskBuzzer() {                           // ogni 2 secondi
  if (umidita < SOGLIA_CRITICA) tone(PIN_BUZZER, 1000, 500);   // tone() non blocca
}

void taskSeriale() {                          // ogni 5 secondi
  Serial.printf("[%6lu ms] umidita %3d%% | pompa %-3s | modo %s\n",
                millis(), umidita, pompaAccesa ? "ON" : "OFF", modoManuale ? "manuale" : "automatico");
}

void taskPulsante() {                         // a ogni giro: debounce + fronte
  static bool stabile = HIGH, ultima = HIGH;
  static unsigned long tCambio = 0;
  bool lettura = digitalRead(PIN_PULSANTE);
  if (lettura != ultima) { tCambio = millis(); ultima = lettura; }
  if (millis() - tCambio >= T_DEBOUNCE && lettura != stabile) {
    stabile = lettura;
    if (stabile == LOW) {                     // pressione (fronte HIGH -> LOW)
      modoManuale = !modoManuale;
      comandaPompa(modoManuale);              // manuale: accesa; ritorno in auto: spenta
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_POMPA, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_PULSANTE, INPUT_PULLUP);
  lcd.init();
  lcd.backlight();
}

void loop() {
  static unsigned long tSens = 0, tLcd = 0, tBuz = 0, tSer = 0;
  unsigned long ora = millis();

  taskPulsante();
  if (ora - tSens >= T_SENSORE) { tSens = ora; taskSensore(); }
  if (ora - tLcd  >= T_LCD)     { tLcd  = ora; taskLcd(); }
  if (ora - tBuz  >= T_BUZZER)  { tBuz  = ora; taskBuzzer(); }
  if (ora - tSer  >= T_SERIALE) { tSer  = ora; taskSeriale(); }
}
