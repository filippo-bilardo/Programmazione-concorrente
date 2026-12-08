# Simulare gli esempi con Wokwi

Tutti gli esempi e le esercitazioni della parte A usano la scheda **ESP32 DevKit V1**. Se non hai la scheda, o vuoi provare uno sketch prima di caricarlo, puoi usare [Wokwi](https://wokwi.com), un simulatore gratuito che funziona nel browser: simula l’ESP32, i LED, i pulsanti, i potenziometri, i display e il monitor seriale.

## Il circuito comune

Lo stesso circuito serve per quasi tutti gli esempi e per l’esercitazione ES01. Il file [`wokwi-diagram.json`](wokwi-diagram.json) lo descrive già pronto.

| Componente | GPIO | Collegamento |
| --- | --- | --- |
| LED1 rosso | 25 | GPIO → resistenza 220 Ω → anodo; catodo → GND |
| LED2 verde | 26 | come LED1 |
| LED3 blu | 27 | come LED1 |
| LED integrato | 2 | già sulla scheda (`LED_BUILTIN`) |
| Pulsante BTN1 | 18 | tra GPIO e GND, con `pinMode(18, INPUT_PULLUP)` |
| Pulsante BTN2 | 19 | tra GPIO e GND, con `pinMode(19, INPUT_PULLUP)` |
| Potenziometro (o LDR) | 34 | estremi a 3V3 e GND, cursore al GPIO 34 |

```
ESP32 DevKit V1
GPIO 25 ──[220 Ω]──>|── GND   LED1 rosso
GPIO 26 ──[220 Ω]──>|── GND   LED2 verde
GPIO 27 ──[220 Ω]──>|── GND   LED3 blu
GPIO 18 ──[ BTN1 ]────── GND   premuto = LOW (pull-up interno)
GPIO 19 ──[ BTN2 ]────── GND   premuto = LOW (pull-up interno)
GPIO 34 ──── cursore del potenziometro (estremi a 3V3 e GND)
```

Alcuni moduli usano anche:

| Componente | GPIO |
| --- | --- |
| Buzzer | 23 |
| Pompa o relè (simulati con un LED) | 4 |
| Display LCD 16×2 I²C, sensori I²C | SDA 21, SCL 22 |

### Pin da non usare

L’ESP32 ha alcuni pin con funzioni particolari. Nel corso li evitiamo:

- **GPIO 6–11**: collegati alla memoria flash della scheda. Usarli blocca il programma.
- **GPIO 0, 2, 12, 15**: decidono la modalità di avvio. Il GPIO 2 si usa solo per il LED integrato.
- **GPIO 34–39**: sono **solo ingressi** e non hanno resistenze di pull-up interne. Vanno bene per i sensori analogici, non per LED o pulsanti con `INPUT_PULLUP`.
- Per le letture analogiche usa i pin dell’**ADC1** (GPIO 32–39): quelli dell’ADC2 non funzionano quando il Wi-Fi è attivo.

## Come avviare una simulazione

1. Apri [wokwi.com](https://wokwi.com), scegli **New Project** e poi **ESP32**.
2. Nella scheda `sketch.ino` incolla il codice dell’esempio.
3. Nella scheda `diagram.json` sostituisci il contenuto con quello di [`wokwi-diagram.json`](wokwi-diagram.json).
4. Premi il pulsante verde **Start the simulation**. I pulsanti si premono con il mouse; il potenziometro si regola trascinando la manopola.
5. Il **monitor seriale** compare sotto il circuito. Tutti gli sketch usano `Serial.begin(115200)`.

Per i moduli che usano un display LCD I²C, aggiungi la libreria dal **Library Manager** di Wokwi (`LiquidCrystal I2C`): Wokwi la scrive nel file `libraries.txt`.

## Gli esempi della parte A

| Esempio | Modulo | Che cosa osservare |
| --- | --- | --- |
| [`01_led_sequenziale.ino`](01_led_sequenziale.ino) | A.01 | I LED lampeggiano uno alla volta: mentre uno aspetta, gli altri sono fermi |
| [`01_led_polling.ino`](../../A.02-polling_e_super_loop/esempi/01_led_polling.ino) | A.02 | I tre LED lampeggiano insieme, ognuno con il suo periodo |
| [`02_led_interrupt.ino`](../../A.03-interrupt/esempi/02_led_interrupt.ino) | A.03 | Il timer hardware scandisce i LED; il `loop()` può fare lavoro lento senza alterare i tempi |
| [`04_interrupt_pulsanti.ino`](../../A.03-interrupt/esempi/04_interrupt_pulsanti.ino) | A.03 | Premi BTN1 e BTN2: il monitor seriale mostra le pressioni, i rimbalzi scartati e la durata di ogni pressione |
| [`01_led_rtos.ino`](../../A.05-rtos/esempi/01_led_rtos.ino) | A.05 | Ogni LED è un task FreeRTOS; il monitor seriale mostra il quarto task |

## Usare Wokwi in VS Code

Con l’estensione **Wokwi for VS Code** la simulazione gira nell’editor. Il simulatore esegue il firmware **compilato**: compila lo sketch per la scheda *DOIT ESP32 DEVKIT V1* (in Arduino IDE: *Sketch → Esporta binario compilato*) e indica i file `.bin` ed `.elf` in [`wokwi.toml`](wokwi.toml).

## Problemi frequenti

| Problema | Causa probabile | Soluzione |
| --- | --- | --- |
| I LED restano spenti | Pin diversi tra sketch e `diagram.json` | Controlla che lo sketch usi i GPIO 25, 26, 27 |
| Il programma si riavvia di continuo | Uso dei GPIO 6–11, o stack di un task troppo piccolo | Cambia pin; aumenta lo stack in `xTaskCreate()` (almeno 2048 byte) |
| Il pulsante legge sempre LOW o sempre HIGH | Manca `INPUT_PULLUP`, oppure il pulsante è su un GPIO 34–39 | Usa `INPUT_PULLUP` su GPIO 18 o 19 |
| `analogRead()` restituisce sempre 0 o 4095 | Potenziometro collegato male, o pin dell’ADC2 con il Wi-Fi attivo | Collega il cursore al GPIO 34 |
| Il monitor seriale mostra caratteri strani | Velocità diversa da quella dello sketch | Usa 115200 baud |
| Errore di compilazione su `timerBegin()` | Core Arduino-ESP32 2.x, con un’API dei timer diversa | Aggiorna il core alla versione 3.x |

---

[Esempi della parte A](README.md) · [Indice del modulo A.01](../README.md)
