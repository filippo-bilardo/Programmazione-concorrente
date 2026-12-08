# Capitolo 4 – Super-loop e polling

> [← La concorrenza nei sistemi embedded](../A.01-introduzione_alla_programmazione_concorrente/03-concorrenza-nei-sistemi-embedded.md) · [Indice del modulo](README.md) · [La comunicazione tra task →](02-comunicazione-tra-task.md)

## Obiettivi

- Descrivere l’architettura **super-loop** e il **polling**.
- Riconoscere il **codice bloccante**, anche quando è nascosto in una funzione di libreria, e spiegare i problemi che causa.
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

Il super-loop funziona solo a una condizione: **ogni attività deve finire in fretta e restituire il controllo al `loop()`**. Se una sola attività si ferma ad aspettare, si ferma tutto il sistema.

## 4.2 Il problema del codice bloccante

Un’istruzione è **bloccante** quando non termina finché non è passato un certo tempo o non è successo un certo evento esterno. Il caso più comune è `delay()`, ma non è l’unico: anche un `while` che aspetta un pulsante o una funzione che attende un dato dalla seriale sono bloccanti.

Su un PC un programma bloccato non è un problema, perché il sistema operativo assegna la CPU agli altri programmi. In un super-loop invece **non c’è nessun altro**: il nostro programma ha un solo flusso di esecuzione, il `loop()`, e mentre un’attività aspetta, tutte le altre restano ferme.

> Che cosa fa la CPU durante un `delay()`? Dipende dalla scheda. Su un Arduino Uno esegue un ciclo che controlla continuamente il tempo trascorso. Sull’ESP32 `delay()` chiama la funzione `vTaskDelay()` di FreeRTOS: il task che esegue il `loop()` viene sospeso e la CPU resta libera per il sistema (per esempio per il Wi-Fi). In entrambi i casi però **il `loop()` è fermo**: le altre attività del nostro programma non avanzano. Gli interrupt continuano a funzionare ([capitolo 6](../A.03-interrupt/01-interrupt.md)): `millis()` avanza e i byte che arrivano dalla seriale vengono messi in un buffer.

### Un esempio: tre attività scritte con `delay()`

Vogliamo far lampeggiare un LED ogni 500 ms, stampare un sensore ogni 2 secondi e accendere un allarme quando si preme un pulsante. La prima idea è scrivere le attività una dopo l’altra, ognuna con il suo `delay()`:

```cpp
void loop() {
  digitalWrite(LED, HIGH);              // attività 1: lampeggio
  delay(500);
  digitalWrite(LED, LOW);
  delay(500);

  Serial.println(analogRead(POT));      // attività 2: sensore "ogni 2 s"
  delay(2000);

  if (digitalRead(BTN) == LOW) {        // attività 3: pulsante
    accendiAllarme();
  }
}
```

Ogni attività, da sola, è corretta. Insieme, però, i tempi **si sommano**: un giro del `loop()` dura 500 + 500 + 2000 = 3000 ms.

```
tempo (ms)    0         500       1000                          3000
              |---------|---------|-----------------------------|
LED           acceso    spento    spento (attesa sensore)       acceso...
sensore                           letto                         ...
pulsante                                                        letto (pochi µs)

pressione            [=====]  300 ms: non viene mai vista
```

- Il **LED** resta acceso 0,5 s e spento 2,5 s: non lampeggia più con il periodo voluto.
- Il **sensore** viene letto ogni 3 s, non ogni 2 s.
- Il **pulsante** viene controllato per pochi microsecondi ogni 3 secondi. Una pressione di 300 ms viene vista solo se capita proprio in quell’istante: succede circa **una volta su dieci** (0,3 s su 3 s). Anche quando viene vista, l’allarme può partire con quasi 3 secondi di ritardo.

### I problemi del codice bloccante

1. **Risposta lenta.** Un evento deve aspettare che finisca l’attività che sta bloccando la CPU. Con `delay(5000)` nella lettura di un sensore, un pulsante di emergenza può restare ignorato per 5 secondi.
2. **Eventi persi.** Un evento più breve del blocco può non essere visto affatto, come la pressione del pulsante nell’esempio. Vale lo stesso per gli impulsi di un sensore: se un encoder produce un impulso ogni 100 ms e un giro del ciclo dura 150 ms, alcuni impulsi vanno persi.
3. **Tempi sbagliati e irregolari.** Con `delay()` il periodo reale è `delay + durata delle altre istruzioni`, quindi ogni attività **rallenta tutte le altre**. Nell’esempio il LED doveva cambiare stato ogni 500 ms e invece segue i tempi del sensore. Inoltre il ritardo cambia da un giro all’altro (*jitter*) e gli errori si accumulano: un orologio realizzato con `delay(1000)` va sempre più indietro.
4. **Blocco per sempre.** Un’attesa senza limite di tempo blocca tutto se l’evento atteso non arriva mai:

   ```cpp
   void loop() {
     while (digitalRead(BTN) == HIGH) { }   // se nessuno preme, il programma è fermo qui
     Serial.println("Pulsante premuto!");
   }
   ```

   Lo stesso succede aspettando la risposta di un modulo guasto o un finecorsa che non si chiude perché il motore si è inceppato: il sistema sembra “congelato”. Su molte schede un ciclo che non restituisce mai il controllo fa scattare il **watchdog**, che riavvia la scheda: succede sull’ESP8266 e sull’ESP32 quando il watchdog del `loop()` è attivo (`enableLoopWDT()`, [capitolo 13](../A.10-progettazione_test_e_debug/01-progettazione-test-debug.md)).
5. **Dati persi.** La seriale riceve i byte in un buffer: sull’ESP32 è di 256 byte. A 115200 baud arrivano circa 11 520 byte al secondo, quindi il buffer si riempie in circa 22 ms. Se il `loop()` resta bloccato più a lungo, i byte successivi vanno persi. (Su un Arduino Uno il buffer è di soli 64 byte.)
6. **Programma impossibile da estendere.** Ogni nuova attività con il suo `delay()` allunga il ciclo e cambia i tempi di tutte le altre. Due attività bloccanti non si possono far procedere “insieme”: possono solo stare una dopo l’altra.
7. **Energia sprecata.** Un’attesa attiva, come il `while` del punto 4, tiene la CPU impegnata al massimo senza produrre nulla, e le impedisce di entrare in modalità a basso consumo. (Il `delay()` dell’ESP32 invece sospende il task, ma il programma resta fermo comunque.)

### Istruzioni bloccanti “nascoste”

Non tutte le attese sono evidenti come `delay()`. Molte funzioni di Arduino e delle librerie bloccano per un tempo che non si vede leggendo il codice:

| Istruzione | Quanto può bloccare | Alternativa |
| --- | --- | --- |
| `delay(ms)` | il tempo richiesto | `millis()` ([par. 4.3](#43-polling-non-bloccante-con-millis)) |
| `while (condizione) { }` di attesa | anche per sempre | `if` controllato a ogni giro, con uno stato ([capitolo 7](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md)) |
| `pulseIn()` | fino a 1 s (timeout predefinito) | interrupt ([capitolo 6](../A.03-interrupt/01-interrupt.md)) o timeout breve |
| `Serial.readString()`, `Serial.parseInt()` | fino a 1 s (`Serial.setTimeout()`) | leggere i caratteri disponibili con `Serial.available()` e `Serial.read()` |
| `Serial.print()` con il buffer di trasmissione pieno | circa 87 µs per carattere a 115200 baud (1 ms a 9600) | velocità alta (115200), messaggi brevi |
| `lcd.clear()` (LCD 16×2) | circa 2 ms | sovrascrivere le righe ([par. 4.8](#48-caso-di-studio-un-sistema-di-irrigazione-intelligente)) |
| Lettura di un sensore DHT11/DHT22 | alcuni millisecondi | leggerlo al massimo ogni 2 s |
| `WiFi.begin()` seguito da un `while` che aspetta la connessione | anche diversi secondi | controllare `WiFi.status()` a ogni giro |

Un’attesa breve e limitata, come un `delayMicroseconds(10)` per generare un impulso, è accettabile. Il problema sono le attese **lunghe** rispetto ai tempi di reazione richiesti e quelle **senza limite**.

### L’idea per risolverlo: non aspettare, controllare

Invece di **aspettare** che succeda qualcosa, un’attività non bloccante **controlla** se è successo e, se non è ancora il momento, esce subito e lascia lavorare le altre. Al giro successivo controllerà di nuovo.

| Bloccante (“aspetto”) | Non bloccante (“controllo e proseguo”) |
| --- | --- |
| `delay(500); cambiaLed();` | `if (millis() - tLed >= 500) { tLed = millis(); cambiaLed(); }` |
| `while (digitalRead(BTN) == HIGH) { }` | `if (digitalRead(BTN) == LOW) { ... }` |
| `String s = Serial.readString();` | `if (Serial.available()) { char c = Serial.read(); ... }` |

Così un giro del `loop()` dura pochi microsecondi o millisecondi, e ogni attività viene controllata molte volte al secondo. Il prossimo paragrafo mostra come si scrive la versione non bloccante dell’esempio.

> 💻 Prova: [`esempi/05_seriale_non_bloccante.ino`](esempi/05_seriale_non_bloccante.ino) legge comandi dal monitor seriale senza fermare il lampeggio dei LED; con un `#define` passa a `Serial.readString()` e mostra il blocco di un secondo.

## 4.3 Polling non bloccante con `millis()`

Per evitare `delay()` si memorizza *quando* un’attività ha girato l’ultima volta e a ogni giro si verifica se è trascorso il suo periodo. Ecco l’esempio del paragrafo precedente riscritto senza attese.

```cpp
const uint8_t LED = 25;
const uint8_t BTN = 18;
const uint8_t POT = 34;                   // potenziometro sul GPIO 34 (ADC1)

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
    Serial.println(analogRead(POT));     // valore da 0 a 4095 (ADC a 12 bit)
  }

  // Attività 3: pulsante, interrogato a ogni giro
  if (digitalRead(BTN) == LOW) {
    accendiAllarme();                     // controllato migliaia di volte al secondo
  }
}
```

> 💻 Prova: [`esempi/01_led_polling.ino`](esempi/01_led_polling.ino) è la versione “blink without delay” dei tre LED: ognuno ha il proprio timer e lampeggia con il proprio periodo, indipendentemente dagli altri.

> 💻 Prova: [`esempi/02_bloccante_vs_non_bloccante.ino`](esempi/02_bloccante_vs_non_bloccante.ino) contiene le due versioni di questo esempio, scelte con un `#define`, e misura il periodo reale del LED e le pressioni del pulsante perse.

**Perché `ora - tLed >= 500` e non `ora >= tLed + 500`?** `millis()` è un contatore a 32 bit che dopo circa 49,7 giorni ritorna a zero. La sottrazione tra interi senza segno funziona correttamente anche attraverso l’overflow, il confronto con la somma no.

## 4.4 Il debounce del pulsante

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

> 💻 Prova: [`esempi/03_debounce.ino`](esempi/03_debounce.ino) conta le pressioni con e senza debounce: la differenza sono i rimbalzi.

## 4.5 Quanto è reattivo un super-loop?

La **latenza peggiore** per un evento è circa la durata di un intero giro del ciclo: nel caso sfortunato l’evento arriva subito dopo che l’attività ha controllato l’ingresso e deve aspettare che tutte le altre finiscano.

> Esempio: se leggere i sensori richiede 5 ms, aggiornare il display 40 ms e il resto 5 ms, il ciclo dura 50 ms. Un pulsante può quindi essere servito con un ritardo fino a \~50 ms, e una pressione più breve di 50 ms potrebbe non essere vista.

Si nota che **una sola attività lenta degrada tutte le altre**: per questo il tempo di ciclo va calcolato, e tenuto basso, prima di aggiungere funzioni.

> 💻 Prova: [`esempi/04_tempo_di_ciclo.ino`](esempi/04_tempo_di_ciclo.ino) misura la durata minima, media e massima del `loop()`; con un `#define` aggiunge un’attività da 5 ms e mostra come cresce la latenza peggiore.

### Regole pratiche per un super-loop reattivo

- Niente `delay()` e niente `while` di attesa: usa `millis()` e gli stati ([capitolo 7](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md)).
- Spezza le attività lunghe in **passi brevi**, uno per giro (per esempio aggiorna il display una riga alla volta).
- Metti un **timeout** a tutto ciò che attende qualcosa dall’esterno (risposta di un modulo, fine corsa, byte seriale).
- Metti all’inizio del `loop()` le attività più urgenti e ricorda che il polling non ha priorità: se serve una risposta garantita, passa agli interrupt ([capitolo 6](../A.03-interrupt/01-interrupt.md)).

## 4.6 Aggiungere attività al super-loop

Aggiungere un’attività periodica significa aggiungere **una variabile per l’ultimo istante**, **una costante per il periodo** e **un blocco `if`**. Ecco un sistema con quattro attività indipendenti:

```cpp
const uint8_t BTN = 18, LUCE = 34, TEMP = 35;   // LDR sul GPIO 34, LM35 sul GPIO 35
const unsigned long T_TEMP = 5000, T_LUCE = 2000, T_TIMER = 10000;
unsigned long tTemp = 0, tLuce = 0, tTimer = 0;

void setup() {
  Serial.begin(115200);
  pinMode(BTN, INPUT_PULLUP);
}

void loop() {
  unsigned long ora = millis();

  if (pulsantePremuto()) {                // 1: a ogni giro (funzione del par. 4.4)
    Serial.println("Pulsante premuto!");
  }
  if (ora - tTemp >= T_TEMP) {            // 2: temperatura (LM35) ogni 5 s
    tTemp = ora;
    Serial.print("Temperatura: ");
    Serial.println(analogReadMilliVolts(TEMP) / 10.0);   // LM35: 10 mV per °C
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

> 💻 Prova: [`esempi/06_quattro_attivita.ino`](esempi/06_quattro_attivita.ino) è questo sistema adattato al circuito comune (la temperatura è simulata con il potenziometro).

Funziona, ma si vedono già i limiti: ogni attività aggiunge variabili globali e codice ripetuto, e il `loop()` cresce senza struttura. Nel [capitolo 7](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md) la stessa idea diventa uno **scheduler a tabella**, dove aggiungere un’attività significa aggiungere una riga.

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
const int BUTTON_PIN = 21;
LiquidCrystal_I2C lcd(0x27, 16, 2);       // LCD I2C: SDA sul GPIO 21, SCL sul GPIO 22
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
| Pulsante sul **GPIO 21**, che è il pin SDA del bus I²C dell’LCD | Il display usa il pin del pulsante e il pulsante disturba il display | Ogni segnale ha il suo pin |
| Si legge il **livello** del pulsante, non il fronte | Tenendolo premuto la modalità cambia ogni 200 ms | Rilevare la transizione da HIGH a LOW ([par. 4.4](#44-il-debounce-del-pulsante)) |
| `delay(200)` come anti-rimbalzo | Per 200 ms tutto il sistema è bloccato | Debounce non bloccante con `millis()` |
| Ogni attività rilegge il sensore | Display, pompa e buzzer possono vedere valori diversi nello stesso istante | Un’attività legge, le altre usano l’ultimo valore |
| Una sola soglia (30%) per accendere e spegnere | Vicino alla soglia la pompa si accende e spegne di continuo (*chattering*) | **Isteresi**: accendi sotto 30%, spegni sopra 40% |
| `lcd.clear()` a ogni aggiornamento e lettere accentate | Il display sfarfalla e “Umidità” mostra un simbolo strano (l’LCD non ha la à) | Sovrascrivere le righe a lunghezza fissa, solo ASCII |

### La versione corretta

```cpp
#include <LiquidCrystal_I2C.h>               // libreria "LiquidCrystal I2C"

const uint8_t PIN_UMIDITA  = 34;             // sensore (o potenziometro) sull'ADC1
const uint8_t PIN_POMPA    = 4;              // relè della pompa (o un LED)
const uint8_t PIN_BUZZER   = 23;
const uint8_t PIN_PULSANTE = 18;             // libero: l'LCD usa i GPIO 21 e 22
LiquidCrystal_I2C lcd(0x27, 16, 2);          // indirizzo I2C, colonne, righe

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
  umidita = map(analogRead(PIN_UMIDITA), 0, 4095, 100, 0);   // ADC a 12 bit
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
  lcd.init();                                 // avvia il display (bus I2C sui GPIO 21 e 22)
  lcd.backlight();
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

> 💻 Prova: [`esempi/07_irrigazione.ino`](esempi/07_irrigazione.ino) è il programma completo, con un resoconto sul monitor seriale; il circuito per Wokwi è in [`esempi/07_irrigazione_diagram.json`](esempi/07_irrigazione_diagram.json).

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

> 🛠 Altri otto esercizi di laboratorio, dal semaforo pedonale al datalogger, sono nell’[esercitazione del modulo A.02](esercizi/README.md).

1. ★ Nell’esempio del [paragrafo 4.2](#42-il-problema-del-codice-bloccante) cambia `delay(2000)` in `delay(4000)`. Calcola la nuova durata di un giro, il periodo reale del LED e la probabilità di vedere una pressione del pulsante di 300 ms. Poi verifica sulla scheda o in simulazione.
2. ★ Fai lampeggiare tre LED con periodi 300 ms, 500 ms e 700 ms usando solo `millis()`.
3. ★ Aggiungi al programma un pulsante che inverte il lampeggio di uno dei LED, con debounce.
4. ★★ Scrivi una funzione `bool scaduto(unsigned long &ultimo, unsigned long periodo)` che incapsuli il controllo del periodo e riscrivi con essa l’esempio del [paragrafo 4.3](#43-polling-non-bloccante-con-millis) e il sistema a quattro attività del [paragrafo 4.6](#46-aggiungere-attività-al-super-loop).
5. ★★ Calcola il tempo di ciclo massimo per un super-loop che deve garantire una latenza sul pulsante di 20 ms. Quali attività dovresti spezzare?
6. ★★ Aggiungi al caso di studio 4.8 un LED che lampeggia velocemente quando la pompa è accesa in modalità manuale.
7. ★★★ Misura il jitter del lampeggio a 500 ms quando nel `loop()` aggiungi un’attività da 30 ms.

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

**4.5** Un programma legge un comando dalla seriale con `String cmd = Serial.readString();` all’inizio del `loop()`. Che cosa succede al resto del programma quando non arriva nessun comando?

- A) Niente: la funzione restituisce subito una stringa vuota
- B) Il `loop()` resta fermo fino al timeout della seriale (1 s per impostazione predefinita) a ogni giro
- C) Il programma si blocca per sempre
- D) La scheda si riavvia

<details>
<summary>Soluzioni del quiz</summary>

- **4.1 – C)** Spreca CPU e la latenza dipende dalla durata del ciclo.
- **4.2 – A)** Perché gestisce correttamente l’overflow di `millis()`.
- **4.3 – B)** La durata di un intero ciclo, cioè la somma dei tempi di tutte le attività.
- **4.4 – D)** Sistemi semplici con pochi eventi lenti e senza scadenze stringenti.
- **4.5 – B)** Se non arriva nulla, `readString()` aspetta per tutto il timeout (1 s) e poi restituisce una stringa vuota. È un’istruzione bloccante nascosta: ogni giro del `loop()` dura almeno 1 secondo e tutte le altre attività rallentano.

</details>

---

[← La concorrenza nei sistemi embedded](../A.01-introduzione_alla_programmazione_concorrente/03-concorrenza-nei-sistemi-embedded.md) · [Indice del modulo](README.md) · [La comunicazione tra task →](02-comunicazione-tra-task.md)
