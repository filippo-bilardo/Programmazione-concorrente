/*
 * Esempio 04 – Due pulsanti gestiti con gli interrupt
 * Capitolo 6, paragrafi 6.2–6.4
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Collegamenti (circuito comune della parte A)
 *   BTN1 GPIO 18 verso GND (INPUT_PULLUP)  -> interrupt sul fronte di discesa (FALLING)
 *   BTN2 GPIO 19 verso GND (INPUT_PULLUP)  -> interrupt su ogni cambio (CHANGE)
 *   LED1 GPIO 25: cambia stato a ogni pressione di BTN1
 *   LED2 GPIO 26: acceso mentre BTN2 è premuto
 *   LED3 GPIO 27: lampeggio di "battito" fatto dal loop()
 *
 * Che cosa mostra
 *   1. BTN1: l'ISR non alza un flag ma incrementa un CONTATORE. Il loop()
 *      confronta il contatore con l'ultimo valore visto: se è rimasto indietro
 *      di più pressioni, le elabora tutte. Con un flag booleano due pressioni
 *      arrivate durante un loop() lento diventerebbero una sola.
 *   2. Il debounce nell'ISR: si contano a parte tutti gli interrupt ricevuti
 *      ("grezzi") e quelli accettati. La differenza sono i rimbalzi.
 *   3. BTN2: con CHANGE l'ISR vede sia la pressione sia il rilascio e misura
 *      quanto è durata la pressione. Durata e numero della pressione sono
 *      letti insieme in una sezione critica (paragrafo 6.4).
 *
 * Esperimento: togli il commento a LOOP_LENTO. Il loop() resta bloccato per
 * 2 secondi a ogni giro, eppure nessuna pressione va persa: gli interrupt le
 * registrano comunque e il loop() le recupera appena può. Confronta con
 * l'esempio 02 del modulo A.02, dove il polling le perdeva.
 */

// #define LOOP_LENTO

const uint8_t BTN1 = 18, BTN2 = 19;
const uint8_t LED1 = 25, LED2 = 26, LED3 = 27;
const unsigned long DEBOUNCE_MS = 30;

portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;

// ---- dati condivisi con le ISR: tutti volatile ----
volatile uint32_t pressioniBtn1 = 0;     // pressioni accettate
volatile uint32_t irqGrezziBtn1 = 0;     // tutti gli interrupt, rimbalzi compresi
volatile uint32_t tUltimoBtn1 = 0;

volatile bool     btn2Premuto = false;   // stato visto dall'ISR (dopo il debounce)
volatile uint32_t tInizioBtn2 = 0;
volatile uint32_t durataBtn2 = 0;        // durata dell'ultima pressione completa
volatile uint32_t numeroBtn2 = 0;        // quante pressioni complete
volatile uint32_t tUltimoBtn2 = 0;

// ---- ISR: brevi, senza Serial, senza delay ----
void IRAM_ATTR isrBtn1() {
  uint32_t ora = millis();
  portENTER_CRITICAL_ISR(&mux);
  irqGrezziBtn1++;
  if (ora - tUltimoBtn1 >= DEBOUNCE_MS) {   // fronte "vero": è passato abbastanza tempo
    pressioniBtn1++;
    tUltimoBtn1 = ora;
  }
  portEXIT_CRITICAL_ISR(&mux);
}

void IRAM_ATTR isrBtn2() {
  uint32_t ora = millis();
  bool premuto = digitalRead(BTN2) == LOW;
  portENTER_CRITICAL_ISR(&mux);
  // si accetta solo un cambio di stato vero, lontano dal precedente
  if (premuto != btn2Premuto && ora - tUltimoBtn2 >= DEBOUNCE_MS) {
    btn2Premuto = premuto;
    tUltimoBtn2 = ora;
    if (premuto) {
      tInizioBtn2 = ora;                   // inizio della pressione
    } else {
      durataBtn2 = ora - tInizioBtn2;      // rilascio: pressione completa
      numeroBtn2++;
    }
  }
  portEXIT_CRITICAL_ISR(&mux);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN1), isrBtn1, FALLING);
  attachInterrupt(digitalPinToInterrupt(BTN2), isrBtn2, CHANGE);
  Serial.println("BTN1: conta le pressioni e commuta LED1 | BTN2: misura la durata della pressione");
}

void loop() {
  static uint32_t pressioniViste = 0, numeroBtn2Visto = 0;
  static unsigned long tBattito = 0;

  // 1. copia coerente di tutti i dati condivisi, in un'unica sezione critica
  uint32_t pressioni, grezzi, numero, durata;
  bool premuto;
  portENTER_CRITICAL(&mux);
  pressioni = pressioniBtn1;
  grezzi    = irqGrezziBtn1;
  premuto   = btn2Premuto;
  numero    = numeroBtn2;
  durata    = durataBtn2;
  portEXIT_CRITICAL(&mux);

  // 2. elaborazione differita, fuori dalle ISR
  while (pressioniViste < pressioni) {     // recupera TUTTE le pressioni arretrate
    pressioniViste++;
    digitalWrite(LED1, !digitalRead(LED1));
    Serial.printf("BTN1: pressione n. %lu (interrupt ricevuti %lu, rimbalzi scartati %lu)\n",
                  pressioniViste, grezzi, grezzi - pressioni);
  }

  digitalWrite(LED2, premuto);             // LED2 segue lo stato di BTN2

  if (numero != numeroBtn2Visto) {
    if (numero - numeroBtn2Visto > 1)
      Serial.printf("BTN2: %lu pressioni nel frattempo, si conosce solo l'ultima\n", numero - numeroBtn2Visto);
    numeroBtn2Visto = numero;
    Serial.printf("BTN2: pressione n. %lu durata %lu ms (%s)\n", numero, durata,
                  durata >= 1000 ? "lunga" : "breve");
  }

  // 3. un'attività periodica qualunque, per vedere che il loop() gira
  if (millis() - tBattito >= 250) {
    tBattito = millis();
    digitalWrite(LED3, !digitalRead(LED3));
  }

#ifdef LOOP_LENTO
  delay(2000);                             // un'attività lenta che blocca il loop()
#endif
}
