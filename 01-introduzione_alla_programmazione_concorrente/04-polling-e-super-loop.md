# Capitolo 4 – Super-loop e polling

> [← La concorrenza nei sistemi embedded: bare metal e RTOS](03-concorrenza-nei-sistemi-embedded.md) · [Indice](README.md) · [Interrupt →](05-interrupt.md)

## Obiettivi

- Descrivere l’architettura **super-loop** e il **polling**.
- Scrivere attività periodiche non bloccanti con `millis()`.
- Calcolare la latenza peggiore di un super-loop e riconoscerne i limiti.

## 4.1 L’architettura super-loop

È la struttura di base di quasi ogni firmware semplice: dopo l’inizializzazione, un ciclo infinito esegue ripetutamente tutte le attività.

```cpp
void main() {
  init_hardware();
  while (1) {
    leggi_sensori();
    aggiorna_logica();
    comanda_attuatori();
    aggiorna_display();
  }
}
```

Il **polling** consiste nell’interrogare ciclicamente lo stato di una periferica o di un ingresso (“è successo qualcosa?”), invece di essere avvisati dall’hardware.

## 4.2 Polling non bloccante con `millis()`

Per evitare `delay()` si memorizza *quando* un’attività ha girato l’ultima volta e a ogni giro si verifica se è trascorso il suo periodo.

```cpp
const uint8_t LED = 13;
const uint8_t BTN = 2;

unsigned long tLed  = 0;
unsigned long tSens = 0;
bool ledAcceso = false;

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(BTN, INPUT_PULLUP);
  Serial.begin(115200);
}

void loop() {
  unsigned long ora = millis();

  // Attività 1: lampeggio ogni 500 ms
  if (ora - tLed >= 500) {
    tLed = ora;
    ledAcceso = !ledAcceso;
    digitalWrite(LED, ledAcceso);
  }

  // Attività 2: lettura sensore ogni 2 s
  if (ora - tSens >= 2000) {
    tSens = ora;
    Serial.println(analogRead(A0));
  }

  // Attività 3: pulsante, interrogato a ogni giro
  if (digitalRead(BTN) == LOW) {
    // reazione immediata
  }
}
```

> 💻 Prova: [`esempi/02_led_polling.ino`](esempi/02_led_polling.ino) è la versione “blink without delay” dei tre LED: ognuno ha il proprio timer e lampeggia con il proprio periodo, indipendentemente dagli altri.

**Perché `ora - tLed >= 500` e non `ora >= tLed + 500`?** `millis()` è un contatore a 32 bit che dopo circa 49,7 giorni ritorna a zero. La sottrazione tra interi senza segno funziona correttamente anche attraverso l’overflow, il confronto con la somma no.

## 4.3 Il debounce del pulsante

I contatti meccanici rimbalzano per alcuni millisecondi producendo molte transizioni. In polling si risolve richiedendo che il valore sia stabile per un tempo minimo:

```cpp
bool statoStabile = HIGH, ultimaLettura = HIGH;
unsigned long tCambio = 0;

bool pulsantePremuto() {            // restituisce true una sola volta per pressione
  bool lettura = digitalRead(BTN);
  if (lettura != ultimaLettura) tCambio = millis();
  ultimaLettura = lettura;
  if (millis() - tCambio > 30 && lettura != statoStabile) {
    statoStabile = lettura;
    return statoStabile == LOW;
  }
  return false;
}
```

## 4.4 Quanto è reattivo un super-loop?

La **latenza peggiore** per un evento è circa la durata di un intero giro del ciclo: nel caso sfortunato l’evento arriva subito dopo che l’attività ha controllato l’ingresso e deve aspettare che tutte le altre finiscano.

> Esempio: se leggere i sensori richiede 5 ms, aggiornare il display 40 ms e il resto 5 ms, il ciclo dura 50 ms. Un pulsante può quindi essere servito con un ritardo fino a \~50 ms, e una pressione più breve di 50 ms potrebbe non essere vista.

Si nota che **una sola attività lenta degrada tutte le altre**.

## 4.5 Responsività: ogni attività deve durare poco

In un super-loop tutte le attività condividono la stessa CPU **senza che nessuno possa interromperle**. Il sistema resta reattivo solo se ogni attività termina in fretta e restituisce il controllo al `loop()`. Una durata massima prefissata per ogni attività serve a cinque cose.

1. **Risposta tempestiva.** Se la lettura di un sensore usa `delay(5000)`, per 5 secondi il pulsante di emergenza non viene letto.
2. **Evitare blocchi indefiniti.** Un’attesa senza limite blocca tutto per sempre se l’evento atteso non arriva:

   ```cpp
   void loop() {
     while (digitalRead(BTN) == HIGH) { }   // se nessuno preme, il programma è fermo qui
     Serial.println("Pulsante premuto!");
   }
   ```

   La versione corretta non aspetta: controlla e prosegue (`if (digitalRead(BTN) == LOW) { ... }`).
3. **Gestire più eventi.** In un sistema di irrigazione che legge l’umidità, aggiorna un display e gestisce un pulsante, un’attività lenta ritarda tutte le altre.
4. **Non sprecare risorse.** Durante un `delay()` la CPU è accesa ma non produce nulla.
5. **Restare sincronizzati con l’esterno.** Se un sensore produce un impulso ogni 100 ms e un giro del ciclo dura 150 ms, alcuni impulsi vanno persi. Il tempo di ciclo deve essere **minore** dell’intervallo più breve tra due eventi da osservare.

**Regole pratiche**

- Niente `delay()` e niente `while` di attesa: usa `millis()` e gli stati (capitolo 6).
- Spezza le attività lunghe in **passi brevi**, uno per giro (per esempio aggiorna il display una riga alla volta).
- Metti un **timeout** a tutto ciò che attende qualcosa dall’esterno (risposta di un modulo, fine corsa, byte seriale).
- Metti all’inizio del `loop()` le attività più urgenti e ricorda che il polling non ha priorità: se serve una risposta garantita, passa agli interrupt (capitolo 5).

## 4.6 Aggiungere attività al super-loop

Aggiungere un’attività periodica significa aggiungere **una variabile per l’ultimo istante**, **una costante per il periodo** e **un blocco `if`**. Ecco un sistema con quattro attività indipendenti:

```cpp
const uint8_t BTN = 2, TEMP = A0, LUCE = A1;
const unsigned long T_TEMP = 5000, T_LUCE = 2000, T_TIMER = 10000;
unsigned long tTemp = 0, tLuce = 0, tTimer = 0;

void setup() {
  Serial.begin(9600);
  pinMode(BTN, INPUT_PULLUP);
}

void loop() {
  unsigned long ora = millis();

  if (pulsantePremuto()) {                // 1: a ogni giro (funzione del par. 4.3)
    Serial.println("Pulsante premuto!");
  }
  if (ora - tTemp >= T_TEMP) {            // 2: temperatura (LM35) ogni 5 s
    tTemp = ora;
    Serial.print("Temperatura: ");
    Serial.println(analogRead(TEMP) * 0.48828125);
  }
  if (ora - tLuce >= T_LUCE) {            // 3: luminosità ogni 2 s
    tLuce = ora;
    Serial.print("Luce: ");
    Serial.println(analogRead(LUCE));
  }
  if (ora - tTimer >= T_TIMER) {          // 4: messaggio ogni 10 s
    tTimer = ora;
    Serial.println("Timer scattato!");
  }
}
```

Funziona, ma si vedono già i limiti: ogni attività aggiunge variabili globali e codice ripetuto, e il `loop()` cresce senza struttura. Nel capitolo 6 la stessa idea diventa uno **scheduler a tabella**, dove aggiungere un’attività significa aggiungere una riga.

## 4.7 Pro e contro

| Vantaggi | Svantaggi |
| --- | --- |
| Semplicissimo da capire e debuggare | Spreco di CPU: si controlla anche quando non succede nulla |
| Nessun sistema operativo, poca memoria | Latenza legata alla durata dell’intero ciclo |
| Comportamento deterministico | Difficile aggiungere nuove attività senza alterare le altre |
| Nessun problema di sincronizzazione | Impossibile dormire per risparmiare energia |

## 4.8 Caso di studio: un sistema di irrigazione intelligente

Il sistema deve:

1. leggere l’umidità del terreno ogni secondo;
2. accendere la pompa se l’umidità è bassa e spegnerla quando torna sufficiente;
3. mostrare umidità, stato della pompa e modalità su un LCD 16×2;
4. suonare un buzzer se l’umidità scende sotto una soglia critica;
5. passare con un pulsante dalla modalità automatica a quella manuale (pompa sempre accesa).

### Una prima versione con errori

Una prima stesura, scritta in fretta, usa `millis()` per le attività periodiche ma contiene errori tipici. Prova a trovarli prima di leggere l’elenco.

```cpp
const int BUTTON_PIN = 2;
const int LCD_RS = 12, LCD_EN = 11, LCD_D4 = 5, LCD_D5 = 4, LCD_D6 = 3, LCD_D7 = 2;
// ...
void loop() {
  // ... attività periodiche con millis(); ognuna chiama analogRead() per conto suo ...
  if (moistureLevel < 30) pumpOn = true; else pumpOn = false;

  if (digitalRead(BUTTON_PIN) == LOW) {   // pulsante
    manualMode = !manualMode;
    lcd.clear(); lcd.print("Manuale: ON");
    delay(200);                           // "anti-rimbalzo"
  }
}
```

| Errore | Conseguenza | Correzione |
| --- | --- | --- |
| Pulsante e `LCD_D7` sullo **stesso pin 2** | Il display scrive sul pin del pulsante e il pulsante disturba il display | Ogni segnale ha il suo pin |
| Si legge il **livello** del pulsante, non il fronte | Tenendolo premuto la modalità cambia ogni 200 ms | Rilevare la transizione da HIGH a LOW (par. 4.3) |
| `delay(200)` come anti-rimbalzo | Per 200 ms tutto il sistema è bloccato | Debounce non bloccante con `millis()` |
| Ogni attività rilegge il sensore | Display, pompa e buzzer possono vedere valori diversi nello stesso istante | Un’attività legge, le altre usano l’ultimo valore |
| Una sola soglia (30%) per accendere e spegnere | Vicino alla soglia la pompa si accende e spegne di continuo (*chattering*) | **Isteresi**: accendi sotto 30%, spegni sopra 40% |
| `lcd.clear()` a ogni aggiornamento e lettere accentate | Il display sfarfalla e “Umidità” mostra un simbolo strano (l’LCD non ha la à) | Sovrascrivere le righe a lunghezza fissa, solo ASCII |

### La versione corretta

```cpp
#include <LiquidCrystal.h>

const uint8_t PIN_UMIDITA  = A0;
const uint8_t PIN_POMPA    = 8;
const uint8_t PIN_BUZZER   = 9;
const uint8_t PIN_PULSANTE = 7;              // libero: non è usato dall'LCD
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);       // RS, EN, D4, D5, D6, D7

const unsigned long T_SENSORE = 1000, T_LCD = 1000, T_BUZZER = 2000, T_DEBOUNCE = 30;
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
  umidita = map(analogRead(PIN_UMIDITA), 0, 1023, 100, 0);
  if (!modoManuale) {
    if (umidita < SOGLIA_ON)       comandaPompa(true);
    else if (umidita > SOGLIA_OFF) comandaPompa(false);   // tra 30 e 40: nessun cambio
  }
}

void taskLcd() {                              // ogni secondo, senza lcd.clear()
  char riga[17];
  snprintf(riga, sizeof riga, "Umidita: %3d%%   ", umidita);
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
  pinMode(PIN_POMPA, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_PULSANTE, INPUT_PULLUP);
  lcd.begin(16, 2);
}

void loop() {
  static unsigned long tSens = 0, tLcd = 0, tBuz = 0;
  unsigned long ora = millis();

  taskPulsante();
  if (ora - tSens >= T_SENSORE) { tSens = ora; taskSensore(); }
  if (ora - tLcd  >= T_LCD)     { tLcd  = ora; taskLcd(); }
  if (ora - tBuz  >= T_BUZZER)  { tBuz  = ora; taskBuzzer(); }
}
```

Che cosa osservare:

- Il `loop()` è un **elenco di attività**: si capisce a colpo d’occhio che cosa fa il sistema e con quale periodo.
- Ogni attività è una funzione breve che **non attende mai**.
- Ogni variabile condivisa ha **un solo scrittore**: è una regola semplice che, con gli interrupt e con l’RTOS, eviterà molte race condition.
- Il giro più lungo è quello in cui l’LCD viene aggiornato (qualche millisecondo): è la latenza peggiore per il pulsante, ampiamente accettabile.

## Best practice

- Mantieni ogni attività **breve e non bloccante**: nessun `delay()`, nessun `while` di attesa.
- Usa un periodo per attività e *calcola* il tempo di ciclo massimo prima di aggiungere funzioni.
- Separa **lettura degli ingressi**, **elaborazione** e **scrittura delle uscite**: rende il ciclo più prevedibile.
- Usa sempre aritmetica senza segno per i tempi: `now - last >= period`.

## Tip & trick

- Misura il tempo di ciclo accendendo un pin all’inizio del `loop()` e spegnendolo alla fine: l’oscilloscopio mostra frequenza e jitter.
- Se un’attività è lenta (display, comunicazione), spezzala in **piccoli passi** eseguiti uno per giro.
- Il polling resta ottimo per eventi lenti e non critici (temperatura, pulsanti di interfaccia).

## Esercizi

1. ★ Fai lampeggiare tre LED con periodi 300 ms, 500 ms e 700 ms usando solo `millis()`.
2. ★ Aggiungi al programma un pulsante che inverte il lampeggio di uno dei LED, con debounce.
3. ★★ Scrivi una funzione `bool scaduto(unsigned long &ultimo, unsigned long periodo)` che incapsuli il controllo del periodo e riscrivi con essa l’esempio 4.2 e il sistema a quattro attività del paragrafo 4.6.
4. ★★ Calcola il tempo di ciclo massimo per un super-loop che deve garantire una latenza sul pulsante di 20 ms. Quali attività dovresti spezzare?
5. ★★ Aggiungi al caso di studio 3.8 un LED che lampeggia velocemente quando la pompa è accesa in modalità manuale.
6. ★★★ Misura il jitter del lampeggio a 500 ms quando nel `loop()` aggiungi un’attività da 30 ms.

## Quiz di autovalutazione 4

**4.1** Qual è il principale svantaggio del polling?

- A) Richiede un RTOS
- B) Non permette di leggere ingressi digitali
- C) Spreca CPU e la latenza dipende dalla durata del ciclo
- D) Funziona solo con i timer hardware

**4.2** Perché si scrive `ora - ultimo >= periodo` invece di `ora >= ultimo + periodo`?

- A) Perché gestisce correttamente l’overflow di `millis()`
- B) Perché è più veloce di un fattore dieci
- C) Perché evita l’uso di variabili globali
- D) Perché abilita gli interrupt

**4.3** In un super-loop, la latenza peggiore con cui si risponde a un evento è circa:

- A) zero, perché il loop è velocissimo
- B) la durata di un intero ciclo, cioè la somma dei tempi di tutte le attività
- C) la durata della sola attività che legge l’ingresso
- D) il periodo del clock della CPU

**4.4** In quale caso il polling è una scelta adeguata?

- A) Rilevare un impulso di 5 µs
- B) Gestire un freno di emergenza con scadenza di 100 µs
- C) Ricevere dati da una seriale a 1 Mbit/s senza buffer
- D) Sistemi semplici con pochi eventi lenti e senza scadenze stringenti

---

[← La concorrenza nei sistemi embedded: bare metal e RTOS](03-concorrenza-nei-sistemi-embedded.md) · [Indice](README.md) · [Interrupt →](05-interrupt.md)
