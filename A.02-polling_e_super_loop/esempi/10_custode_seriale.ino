/*
 * Esempio 10 – Una risorsa condivisa nel super-loop: il custode della seriale
 * Capitolo 5, paragrafo 5.8
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Collegamenti (circuito comune della parte A)
 *   Potenziometro GPIO 34, BTN1 GPIO 18 verso GND (INPUT_PULLUP)
 *   LED1 GPIO 25: battito, lampeggia ogni 250 ms
 *   LED2 GPIO 26: acceso se la coda del registro ha perso messaggi
 *
 * Tre task producono messaggi di log:
 *   taskSensore()  ogni 200 ms, una raffica di 3 righe (misura, media, soglia)
 *   taskPulsante() a ogni pressione di BTN1
 *   taskBattito()  ogni 250 ms, fa lampeggiare LED1 e ogni 4 s scrive una riga
 *
 * Con STAMPA_DIRETTA ogni task chiama Serial.printf() da sé. Quando il buffer
 * di trasmissione è pieno, printf() ASPETTA che si svuoti (a 115200 baud circa
 * 87 us per carattere): il giro del loop() si allunga di molti millisecondi.
 *
 * Senza STAMPA_DIRETTA i task chiamano registra(), che copia la riga in una
 * coda circolare e ritorna subito. Il custode taskRegistro() è l'unico che
 * tocca la seriale: stampa al massimo una riga per giro, e solo se
 * Serial.availableForWrite() dice che c'è posto, quindi non aspetta mai.
 *
 * Ogni 2 s viene stampato il tempo di ciclo massimo: confronta le due versioni.
 */

// #define STAMPA_DIRETTA

#include <stdarg.h>

const uint8_t POT = 34, BTN1 = 18, LED_BATTITO = 25, LED_PERSI = 26;

// ---------------- la coda del registro ----------------
const int N_RIGHE = 16, LUNG_RIGA = 72;
char righe[N_RIGHE][LUNG_RIGA];
int iScrivi = 0, iLeggi = 0, quante = 0;
unsigned long righePerse = 0;

// Uso: registra("formato printf", valori...). Non si blocca mai.
void registra(const char *formato, ...) {
  char riga[LUNG_RIGA];
  va_list arg;
  va_start(arg, formato);
  vsnprintf(riga, sizeof riga, formato, arg);
  va_end(arg);
#ifdef STAMPA_DIRETTA
  Serial.print(riga);                          // può aspettare la UART
#else
  if (quante == N_RIGHE) { righePerse++; return; }   // coda piena: si scarta e si conta
  strcpy(righe[iScrivi], riga);
  iScrivi = (iScrivi + 1) % N_RIGHE;
  quante++;
#endif
}

// Il custode: l'unico task che usa la seriale
void taskRegistro() {
  if (quante == 0) return;
  size_t lung = strlen(righe[iLeggi]);
  if ((size_t)Serial.availableForWrite() < lung) return;   // niente posto: riprova al prossimo giro
  Serial.print(righe[iLeggi]);                // entra tutta nel buffer: non aspetta
  iLeggi = (iLeggi + 1) % N_RIGHE;
  quante--;
}

// ---------------- i task produttori ----------------
void taskSensore() {                          // ogni 200 ms
  static long somma = 0;
  static unsigned long n = 0;
  int v = analogRead(POT);
  somma += v;
  n++;
  registra("[sensore] misura n.%lu: valore grezzo %4d su 4095\n", n, v);
  registra("[sensore] media di tutte le misure finora: %ld\n", somma / (long)n);
  registra("[sensore] soglia 2048 %s\n", v > 2048 ? "SUPERATA" : "non superata");
}

bool pulsantePremuto() {                      // debounce del paragrafo 4.4
  static bool stabile = HIGH, ultima = HIGH;
  static unsigned long tCambio = 0;
  bool l = digitalRead(BTN1);
  if (l != ultima) { ultima = l; tCambio = millis(); }
  if (millis() - tCambio >= 30 && l != stabile) { stabile = l; return l == LOW; }
  return false;
}

void taskPulsante() {                         // a ogni giro
  static unsigned int pressioni = 0;
  if (pulsantePremuto()) registra("[pulsante] pressione n.%u a %lu ms\n", ++pressioni, millis());
}

void taskBattito() {                          // ogni 250 ms
  static unsigned int conta = 0;
  digitalWrite(LED_BATTITO, !digitalRead(LED_BATTITO));
  if (++conta % 16 == 0) registra("[battito] il sistema e' vivo da %lu s\n", millis() / 1000);
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(LED_BATTITO, OUTPUT);
  pinMode(LED_PERSI, OUTPUT);
#ifdef STAMPA_DIRETTA
  Serial.println("Versione con STAMPA DIRETTA: ogni task scrive sulla seriale");
#else
  Serial.println("Versione con CUSTODE: solo taskRegistro() scrive sulla seriale");
#endif
}

void loop() {
  static unsigned long tSens = 0, tBatt = 0, tStat = 0;
  static uint32_t cicloMax = 0;
  uint32_t inizio = micros();
  unsigned long ora = millis();

  taskPulsante();
  if (ora - tSens >= 200) { tSens = ora; taskSensore(); }
  if (ora - tBatt >= 250) { tBatt = ora; taskBattito(); }
  taskRegistro();
  digitalWrite(LED_PERSI, righePerse > 0);

  uint32_t durata = micros() - inizio;
  if (durata > cicloMax) cicloMax = durata;
  if (ora - tStat >= 2000) {                  // la statistica passa anch'essa dal registro
    tStat = ora;
    registra("[stat] ciclo max %lu us | righe in coda %d, perse %lu\n", cicloMax, quante, righePerse);
    cicloMax = 0;
  }
}
