/*
 * Esempio 05 – Comandi dalla seriale senza bloccare
 * Capitolo 4, paragrafo 4.2 (istruzioni bloccanti "nascoste")
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Il LED1 (GPIO 25) e il LED2 (GPIO 26) lampeggiano di continuo.
 * Dal monitor seriale (115200 baud, terminatore "a capo" / newline) puoi
 * inviare questi comandi:
 *   periodo <ms>   cambia il periodo del LED1 (da 50 a 5000 ms)
 *   led on         accende il LED3 (GPIO 27)
 *   led off        spegne il LED3
 *   stato          stampa lo stato attuale
 *
 * Con USA_READSTRING = 0 i caratteri si leggono uno alla volta: il lampeggio
 * non si ferma mai. Con USA_READSTRING = 1 si usa Serial.readString(), che
 * aspetta fino a 1 s dopo l'ultimo carattere: a ogni comando i LED si
 * bloccano per circa un secondo.
 */

#define USA_READSTRING 0       // 1 = versione bloccante con readString()

const int LED1 = 25, LED2 = 26, LED3 = 27;

unsigned long periodoLed1 = 500;
const unsigned long PERIODO_LED2 = 300;

// ---------- Esecuzione di un comando ----------
void esegui(const char *cmd) {
  int valore;
  if (sscanf(cmd, "periodo %d", &valore) == 1) {
    if (valore >= 50 && valore <= 5000) {
      periodoLed1 = valore;
      Serial.printf("Periodo del LED1: %lu ms\n", periodoLed1);
    } else {
      Serial.println("Periodo fuori intervallo (50-5000 ms)");
    }
  } else if (strcmp(cmd, "led on") == 0) {
    digitalWrite(LED3, HIGH);
    Serial.println("LED3 acceso");
  } else if (strcmp(cmd, "led off") == 0) {
    digitalWrite(LED3, LOW);
    Serial.println("LED3 spento");
  } else if (strcmp(cmd, "stato") == 0) {
    Serial.printf("LED1 ogni %lu ms, LED2 ogni %lu ms, LED3 %s\n",
                  periodoLed1, PERIODO_LED2, digitalRead(LED3) ? "acceso" : "spento");
  } else if (cmd[0] != '\0') {
    Serial.printf("Comando sconosciuto: '%s'\n", cmd);
  }
}

#if USA_READSTRING

// ---------- Versione bloccante ----------
void controllaSeriale() {
  if (Serial.available()) {
    String s = Serial.readString();    // aspetta fino a 1 s (Serial.setTimeout)
    s.trim();
    esegui(s.c_str());
  }
}

#else

// ---------- Versione non bloccante ----------
// Accumula i caratteri disponibili; restituisce true quando la riga è completa.
char riga[32];
uint8_t lunghezza = 0;

bool rigaCompleta() {
  while (Serial.available()) {         // solo i caratteri già arrivati: nessuna attesa
    char c = Serial.read();
    if (c == '\r') continue;           // ignora il ritorno carrello
    if (c == '\n') {
      riga[lunghezza] = '\0';
      lunghezza = 0;
      return true;
    }
    if (lunghezza < sizeof(riga) - 1) riga[lunghezza++] = c;   // i caratteri in eccesso si scartano
  }
  return false;
}

void controllaSeriale() {
  if (rigaCompleta()) esegui(riga);
}

#endif

void setup() {
  Serial.begin(115200);
  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);
  pinMode(LED3, OUTPUT);
  Serial.println("Comandi: periodo <ms> | led on | led off | stato");
}

void loop() {
  static unsigned long t1 = 0, t2 = 0;
  unsigned long ora = millis();

  if (ora - t1 >= periodoLed1) {
    t1 = ora;
    digitalWrite(LED1, !digitalRead(LED1));
  }
  if (ora - t2 >= PERIODO_LED2) {
    t2 = ora;
    digitalWrite(LED2, !digitalRead(LED2));
  }
  controllaSeriale();
}
