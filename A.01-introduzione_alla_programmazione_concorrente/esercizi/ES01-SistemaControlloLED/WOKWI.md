# Guida Simulazione Wokwi - ES01

## 🌐 Testare l'Esercitazione su Wokwi

Wokwi permette di testare tutto il codice **senza hardware fisico**. Tutti e quattro gli approcci usano la stessa scheda, l'**ESP32 DevKit V1**, e lo stesso circuito.

### Quick Start

1. **Vai su** https://wokwi.com
2. **Nuovo progetto** → **ESP32**
3. **Carica diagram.json:**
   - Click su "diagram.json" tab
   - Copia contenuto da `test/diagram.json`
4. **Carica sketch:**
   - Prima `test/test_hardware.ino`, per verificare il circuito
   - Poi uno dei 4 approcci: copia il codice nel tab "sketch.ino"
5. **Simula:**
   - Click su **Start the simulation**
   - Premi i pulsanti virtuali BTN1 e BTN2 con il mouse
   - Osserva i LED e il monitor seriale (115200 baud)

---

## 📦 Circuito Wokwi

Il file `diagram.json` configura:

```
ESP32 DevKit V1
├── GPIO 18 → BTN1 (rosso), verso GND, pull-up interno
├── GPIO 19 → BTN2 (verde), verso GND, pull-up interno
├── GPIO 25 → LED1 (rosso) con R 220Ω
└── GPIO 26 → LED2 (verde) con R 220Ω
```

Con `INPUT_PULLUP` il pin legge `HIGH` a riposo e `LOW` quando il pulsante è premuto.

---

## 🧪 Test per Ogni Approccio

### Approccio 1: Sequenziale

**Test:**
1. Premi BTN1 → LED1 lampeggia
2. **MENTRE BTN1 premuto**, premi BTN2
3. **Risultato atteso:** BTN2 NON risponde (loop() bloccato!)

**Osservazione chiave:**
```
[0ms] Premo BTN1 → LED1 lampeggia
[50ms] Premo BTN2 → NESSUNA risposta
[200ms] Rilascio BTN1 → LED2 finalmente risponde
```

---

### Approccio 2: Polling

**Test:**
1. Premi BTN1 e BTN2 contemporaneamente
2. **Risultato atteso:** Entrambi LED lampeggiano INSIEME!

**Test debouncing:**
- Premi/rilascia pulsante rapidamente
- LED dovrebbe rispondere in modo stabile (no flickering)

Nel pannello del pulsante Wokwi puoi attivare l'opzione **bounce** per simulare i rimbalzi dei contatti.

---

### Approccio 3: Interrupt

**Test precisione timing:**
1. Premi BTN1
2. Il LED cambia stato ogni 100 ms, scandito dal timer hardware
3. Gli intervalli devono restare di 100 ms anche se il `loop()` è occupato

**Test interrupt:**
- Nel `loop()`, aggiungi `delay(5000);`
- I LED continuano a lampeggiare normalmente (interrupt!)

---

### Approccio 4: RTOS

**Test task indipendenti:**
- Serial Monitor mostra statistiche ogni 5s
- Verifica lo stack libero dei task: deve restare costante
- Verifica `Free Heap`: non deve diminuire nel tempo

---

## 🐛 Troubleshooting Wokwi

| Problema | Causa probabile | Soluzione |
| --- | --- | --- |
| I LED non lampeggiano | Pin diversi tra sketch e `diagram.json` | Lo sketch deve usare GPIO 25 e 26 per i LED |
| Il LED lampeggia quando il pulsante è **rilasciato** | Logica invertita | Con `INPUT_PULLUP` premuto = `LOW` |
| Errore su `timerBegin()` o `timerAlarm()` | Codice scritto per il core 2.x | Usa l'API del core 3.x: `timerBegin(1000000)`, `timerAttachInterrupt()`, `timerAlarm()` |
| Errore su `taskENTER_CRITICAL()` | Sull'ESP32 la macro vuole un argomento | Dichiara `portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;` e usa `taskENTER_CRITICAL(&mux)` |
| La simulazione si riavvia di continuo | Stack di un task troppo piccolo | Usa almeno 2048 byte (4096 per i task che usano `Serial`) |
| Il monitor seriale non mostra nulla | Velocità diversa | Usa `Serial.begin(115200)` |

---

## 📊 Confronto Risultati

Compila questa tabella testando su Wokwi:

| Approccio   | Risposta BTN (ms) | Precisione (±ms) | loop() libero | Note |
|-------------|-------------------|------------------|---------------|------|
| Sequenziale | _____             | _____            | NO            | ____ |
| Polling     | _____             | _____            | SI            | ____ |
| Interrupt   | _____             | _____            | SI            | ____ |
| RTOS        | _____             | _____            | SI            | ____ |

---

## 🎯 Esercizi Wokwi

### 1. Misura Latenza

Aggiungi timestamp quando premi pulsante e quando LED cambia:

```cpp
if (btn1_pressed) {
  Serial.print("[");
  Serial.print(millis());
  Serial.println("] BTN1 premuto");
}

// Quando LED cambia
Serial.print("[");
Serial.print(millis());
Serial.println("] LED1 toggle");
```

**Calcola:** Latenza = tempo_led - tempo_btn

### 2. Pattern Personalizzati

Modifica per creare pattern SOS morse (· · · − − − · · ·):
- BTN1: SOS continuo
- BTN2: Lampeggio normale

### 3. Sincronizzazione

(Solo Approccio 4 - RTOS)

Quando BTN1 e BTN2 premuti insieme, LED lampeggiano sincronizzati.

---

## 💾 Salva Progetto Wokwi

1. **Sign in** con Google/GitHub
2. **Save** progetto
3. **Share** → Copia URL
4. Incolla URL nella relazione!

---

**Buona simulazione! 🚀**

Per il circuito comune della parte A e i pin da evitare, vedi la [guida generale a Wokwi](../../esempi/WOKWI_SETUP.md).
