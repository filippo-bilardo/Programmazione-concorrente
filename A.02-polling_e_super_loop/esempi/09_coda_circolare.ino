/*
 * Esempio 09 – Produttore e consumatore nel super-loop: la coda circolare
 * Capitolo 5, paragrafi 5.4 e 5.8
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Collegamenti (circuito comune della parte A)
 *   Potenziometro GPIO 34: il valore misurato
 *   LED1 GPIO 25: acceso mentre il consumatore è occupato
 *   LED2 GPIO 26: lampeggia a ogni dato perso (buffer pieno)
 *   LED3 GPIO 27: acceso se il buffer contiene almeno un dato
 *
 * È il dimensionamento del paragrafo 5.4, da provare:
 *   - il produttore mette una misura nel buffer ogni 100 ms;
 *   - il consumatore elabora una misura in 20 ms, ma ogni 3 s "scrive su SD"
 *     e resta occupato per 350 ms.
 * Il consumatore non si ferma mai davvero: è una piccola macchina a stati
 * (LIBERO / OCCUPATO fino a un certo istante) controllata con millis().
 *
 * Esperimenti
 *   1. Cambia DIM_BUFFER (2, 3, 4, 5) e guarda il resoconto ogni 5 s:
 *      qual è la dimensione minima senza dati persi?
 *   2. Togli il commento a CONSUMATORE_LENTO: ogni misura richiede 120 ms,
 *      più del periodo del produttore. Perché nessuna dimensione basta più?
 */

#define DIM_BUFFER 5
// #define CONSUMATORE_LENTO

const uint8_t POT = 34, LED_OCCUPATO = 25, LED_PERSO = 26, LED_NON_VUOTO = 27;
const unsigned long T_PRODUTTORE = 100;       // una misura ogni 100 ms
#ifdef CONSUMATORE_LENTO
const unsigned long T_ELABORAZIONE = 120;
#else
const unsigned long T_ELABORAZIONE = 20;
#endif
const unsigned long T_TRA_SCRITTURE_SD = 3000, T_SCRITTURA_SD = 350;
const unsigned long T_RESOCONTO = 5000;

// ---------------- la coda circolare ----------------
struct Campione {
  unsigned long numero;
  int valore;
};
Campione buffer[DIM_BUFFER];
int iScrivi = 0, iLeggi = 0, quanti = 0;

bool inserisci(const Campione &c) {           // non si blocca mai
  if (quanti == DIM_BUFFER) return false;     // pieno: il dato nuovo è scartato
  buffer[iScrivi] = c;
  iScrivi = (iScrivi + 1) % DIM_BUFFER;
  quanti++;
  return true;
}

bool estrai(Campione &c) {                    // non si blocca mai
  if (quanti == 0) return false;              // vuoto: nulla da fare
  c = buffer[iLeggi];
  iLeggi = (iLeggi + 1) % DIM_BUFFER;
  quanti--;
  return true;
}

// ---------------- statistiche ----------------
unsigned long prodotti = 0, consumati = 0, persi = 0;
unsigned long tUltimoPerso = 0;
int occupazioneMax = 0;

// ---------------- produttore ----------------
void taskProduttore() {
  Campione c = { prodotti + 1, analogRead(POT) };
  prodotti++;
  if (inserisci(c)) {
    if (quanti > occupazioneMax) occupazioneMax = quanti;
  } else {
    persi++;
    tUltimoPerso = millis();
    Serial.printf("  !! buffer pieno: persa la misura n.%lu\n", c.numero);
  }
}

// ---------------- consumatore: macchina a stati non bloccante ----------------
enum StatoConsumatore { LIBERO, ELABORA, SCRIVE_SD };
StatoConsumatore stato = LIBERO;
unsigned long occupatoFino = 0, tUltimaSD = 0;
long somma = 0;                               // un'elaborazione qualsiasi: la media

void taskConsumatore() {
  unsigned long ora = millis();
  if (stato != LIBERO) {
    if ((long)(ora - occupatoFino) < 0) return;   // ancora occupato: si torna subito al loop()
    stato = LIBERO;
  }
  // libero: ogni tanto parte una scrittura su SD...
  if (ora - tUltimaSD >= T_TRA_SCRITTURE_SD) {
    tUltimaSD = ora;
    stato = SCRIVE_SD;
    occupatoFino = ora + T_SCRITTURA_SD;
    Serial.printf("[%6lu ms] consumatore: scrittura su SD per %lu ms (nel buffer: %d)\n",
                  ora, T_SCRITTURA_SD, quanti);
    return;
  }
  // ...altrimenti elabora il prossimo dato, se c'è
  Campione c;
  if (estrai(c)) {
    consumati++;
    somma += c.valore;
    stato = ELABORA;
    occupatoFino = ora + T_ELABORAZIONE;
  }
}

void resoconto() {
  Serial.printf("[%6lu ms] DIM_BUFFER %d | prodotti %lu  consumati %lu  persi %lu | "
                "nel buffer %d  occupazione max %d | media %ld\n",
                millis(), DIM_BUFFER, prodotti, consumati, persi, quanti, occupazioneMax,
                consumati ? somma / (long)consumati : 0L);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_OCCUPATO, OUTPUT);
  pinMode(LED_PERSO, OUTPUT);
  pinMode(LED_NON_VUOTO, OUTPUT);
  Serial.printf("Buffer da %d posti, elaborazione %lu ms, scrittura SD %lu ms ogni %lu ms\n",
                DIM_BUFFER, T_ELABORAZIONE, T_SCRITTURA_SD, T_TRA_SCRITTURE_SD);
}

void loop() {
  static unsigned long tProd = 0, tRes = 0;
  unsigned long ora = millis();

  if (ora - tProd >= T_PRODUTTORE) { tProd = ora; taskProduttore(); }
  taskConsumatore();                             // a ogni giro: decide da solo se è libero
  if (ora - tRes >= T_RESOCONTO) { tRes = ora; resoconto(); }

  // LED di stato
  digitalWrite(LED_OCCUPATO, stato != LIBERO);
  digitalWrite(LED_NON_VUOTO, quanti > 0);
  digitalWrite(LED_PERSO, persi > 0 && ora - tUltimoPerso < 100);   // lampo di 100 ms
}
