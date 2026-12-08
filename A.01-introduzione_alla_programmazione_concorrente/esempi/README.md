# Esempi Arduino: Lampeggio LED - Quattro Approcci

Questa cartella contiene quattro esempi progressivi che dimostrano diversi paradigmi di programmazione per il lampeggio simultaneo di 3 LED.

> 📖 Ogni esempio si trova nella cartella `esempi/` del modulo che ne spiega la teoria:
>
> | Esempio | Modulo e capitolo |
> | --- | --- |
> | [`01_led_sequenziale.ino`](01_led_sequenziale.ino) | [A.01](../README.md) – [capitolo 3: la concorrenza nei sistemi embedded](../03-concorrenza-nei-sistemi-embedded.md) |
> | [`01_led_polling.ino`](../../A.02-polling_e_super_loop/esempi/01_led_polling.ino) | [A.02](../../A.02-polling_e_super_loop/README.md) – [capitolo 4: super-loop e polling](../../A.02-polling_e_super_loop/01-polling-e-super-loop.md) |
> | [`02_led_interrupt.ino`](../../A.03-interrupt/esempi/02_led_interrupt.ino), [`01_led_interrupt_essenziale.ino`](../../A.03-interrupt/esempi/01_led_interrupt_essenziale.ino), [`03_interrupt_task_separati.ino`](../../A.03-interrupt/esempi/03_interrupt_task_separati.ino) | [A.03](../../A.03-interrupt/README.md) – [capitolo 6: interrupt](../../A.03-interrupt/01-interrupt.md) |
> | [`01_led_rtos.ino`](../../A.05-rtos/esempi/01_led_rtos.ino) | [A.05](../../A.05-rtos/README.md) – [capitolo 8: introduzione agli RTOS](../../A.05-rtos/01-rtos-freertos.md) |

## 📁 Esempi

Quattro esempi progressivi che mostrano l'evoluzione da codice bloccante a sistema operativo real-time:

### Approccio 1 – A.01, `01_led_sequenziale.ino` - Codice Sequenziale (BLOCCANTE)

**Concetto:** Uso di `delay()` per temporizzare.

**Caratteristiche:**
- ❌ CPU bloccata durante i delay
- ❌ Nessun parallelismo reale
- ❌ Non reattivo a eventi esterni
- ✅ Codice semplicissimo
- ✅ Ottimo per learning iniziale

**Quando usarlo:**
- Sketch semplici per apprendimento
- Nessuna necessità di reattività
- Prototipi veloci

**Output:**
```
LED1 ON → delay → LED1 OFF → delay → 
LED2 ON → delay → LED2 OFF → delay → 
LED3 ON → delay → LED3 OFF → delay → [ripete]
```

---

### Approccio 2 – A.02, `01_led_polling.ino` - Polling con `millis()` (NON BLOCCANTE)

**Concetto:** Tecnica "Blink Without Delay" - ogni LED ha il proprio timer.

**Caratteristiche:**
- ✅ CPU sempre disponibile
- ✅ LED lampeggiano veramente in parallelo
- ✅ Timing flessibile per ogni LED
- ✅ Reattivo a eventi
- ✅ Scalabile (facile aggiungere task)
- ❌ Loop gira continuamente (no power saving)
- ❌ Precisione dipende dalla frequenza del loop

**Quando usarlo:**
- Maggior parte applicazioni Arduino
- Quando serve multi-tasking cooperativo
- Applicazioni interattive (sensori, pulsanti)
- Real-time "soft"

**Output:**
```
[1000ms] LED1 ON
[1200ms] LED3 ON
[1400ms] LED3 OFF
[1500ms] LED2 ON
[1600ms] LED3 ON
...
(LED lampeggiano CONTEMPORANEAMENTE)
```

---

### Approccio 3 – A.03, `02_led_interrupt.ino` - Interrupt Hardware (TIMER)

**Concetto:** Timer Hardware genera interrupt a intervalli precisi.

**Caratteristiche:**
- ✅ Precisione massima (μs): uno dei quattro timer hardware dell’ESP32 scandisce il tempo
- ✅ Il periodo non dipende da quanto dura il `loop()`
- ✅ Real-time "hard"
- ❌ Complessità maggiore
- ❌ Richiede comprensione interrupt
- ❌ Usa risorse hardware (timer)

**Quando usarlo:**
- Timing critico (preciso al microsecondo)
- Applicazioni embedded professionali
- Quando polling non basta

**Output:**
```
[INFO] ISR chiamate: 10000
LED1 toggle: 20
LED2 toggle: 40
LED3 toggle: 100
Loop: CPU LIBERA per altri task!
```

#### Varianti

- **`01_led_interrupt_essenziale.ino`**: la versione minima. Un solo interrupt da timer ogni 100 ms e un contatore di tick decidono quali LED commutare; il `loop()` è vuoto.
- **`03_interrupt_task_separati.ino`**: due ISR (timer e pulsante sul GPIO 18) che alzano soltanto un flag. Il `loop()` copia e azzera i flag in una sezione critica (`portENTER_CRITICAL`), poi esegue i task; il pulsante ha un debounce non bloccante con `millis()`. È il pattern *ISR breve + elaborazione differita*.

---

### Approccio 4 – A.05, `01_led_rtos.ino` - RTOS (Real-Time Operating System)

**Concetto:** FreeRTOS gestisce task indipendenti con scheduler preemptive.

**Caratteristiche:**
- ✅ Astrazione massima (come OS completo)
- ✅ Task veramente indipendenti
- ✅ Priorità configurabili
- ✅ Sincronizzazione robusta (semafori, mutex, code)
- ✅ Portabilità eccellente
- ✅ Scalabilità ottima
- ❌ Overhead context switching
- ❌ Ogni task ha il proprio stack (qualche KB di RAM)
- ❌ Curva apprendimento ripida

**Quando usarlo:**
- Progetti complessi (>5 task)
- Task con priorità diverse
- Necessità di modularità/manutenibilità
- Schede con RAM sufficiente, come l’ESP32
- Codice portabile tra piattaforme

**Output:**
```
1
2
3
...
```

Il task di stampa scrive un contatore ogni secondo, mentre i tre task dei LED lampeggiano ciascuno con il proprio periodo.

---

## 🔧 Hardware Setup

### Componenti necessari

- 1 scheda **ESP32 DevKit V1** (o il simulatore [Wokwi](WOKWI_SETUP.md))
- 3 LED (rosso, verde, blu) e 3 resistenze da 220 Ω
- 2 pulsanti e un potenziometro (servono per gli esercizi)
- Breadboard e cavi

### Schema dei collegamenti

```
ESP32 DevKit V1
GPIO 25 ──[220 Ω]──>|── GND   LED1 rosso
GPIO 26 ──[220 Ω]──>|── GND   LED2 verde
GPIO 27 ──[220 Ω]──>|── GND   LED3 blu
```

`>|` è il LED: l’anodo (gamba lunga) verso la resistenza, il catodo (gamba corta) verso GND. Lo schema completo, con pulsanti e potenziometro, e i pin da evitare sono nella [guida a Wokwi](WOKWI_SETUP.md#il-circuito-comune).

---

## 🚀 Come usare gli esempi

### Prerequisiti

1. **Arduino IDE** 2.x.
2. Il supporto per l’ESP32: in *File → Preferenze → URL aggiuntive per il Gestore schede* aggiungi
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`,
   poi in *Strumenti → Scheda → Gestore schede* installa **esp32 by Espressif Systems** (versione 3.x).
3. Nessuna libreria aggiuntiva: timer hardware e FreeRTOS fanno parte del core dell’ESP32.

### Caricamento di uno sketch

1. Apri lo sketch (`.ino`).
2. Scegli la scheda: *Strumenti → Scheda → esp32 → DOIT ESP32 DEVKIT V1*.
3. Scegli la porta: *Strumenti → Porta* (COM3, `/dev/ttyUSB0`…).
4. Compila e carica (Ctrl+U). Se il caricamento non parte, tieni premuto il pulsante **BOOT** della scheda finché non compare *Connecting…*.
5. Apri il monitor seriale a **115200 baud**.

---

## 📊 Confronto Approcci

| Aspetto              | Sequenziale | Polling (millis) | Interrupt (Timer) | RTOS (FreeRTOS)    |
|----------------------|-------------|------------------|-------------------|--------------------|
| **Precisione**       | Bassa       | Media (~1ms)     | Alta (~1μs)       | Media (~1ms)       |
| **CPU Libera**       | ❌ NO       | ⚠️ Parziale      | ✅ SI             | ✅ SI              |
| **Parallelismo**     | ❌ Falso    | ✅ Vero          | ✅ Vero           | ✅ Vero            |
| **Astrazione**       | Bassa       | Media            | Media             | ⭐ Altissima       |
| **Modularità**       | ❌ Pessima  | ⚠️ Media         | ⚠️ Media          | ⭐ Ottima          |
| **Complessità**      | ★☆☆         | ★★☆              | ★★★               | ★★★★☆              |
| **RAM Usage**        | Minimo      | Minimo           | Minimo            | ⚠️ Alto (stack/task)|
| **Overhead**         | Nessuno     | Basso            | Basso             | Medio-Alto         |
| **Reattività**       | Pessima     | Buona            | Ottima            | Ottima             |
| **Scalabilità**      | Pessima     | Buona            | Media             | ⭐ Ottima          |
| **Priorità Task**    | ❌ NO       | ❌ NO            | ⚠️ Limitata       | ✅ SI (configurable)|
| **Sincronizzazione** | ❌ NO       | Manuale          | Manuale           | ⭐ Semafori/Mutex  |
| **Portabilità**      | Alta        | Alta             | Bassa (HW-dep)    | ⭐ Ottima          |
| **Risorse HW**       | Nessuna     | Nessuna          | Timer HW          | Nessuna            |
| **Debugging**        | Facile      | Medio            | Difficile         | Difficile          |
| **Learning Curve**   | ★☆☆         | ★★☆              | ★★★☆              | ★★★★★              |
| **Uso Real-World**   | Raro        | 80% progetti     | Sistemi critical  | Sistemi enterprise |

---

## 🎓 Concetti Didattici

### Approccio 1: Programmazione Sequenziale

**Paradigma:** Imperativo, esecuzione lineare

**Lezioni:**
- Flusso di controllo sequenziale
- Problema del blocking code
- Limitazioni delay()

**Analogia:** "Fare una cosa alla volta, aspettare che finisca prima di passare alla successiva"

---

### Approccio 2: Multi-tasking Cooperativo

**Paradigma:** Event-driven, stato-driven

**Lezioni:**
- Non-blocking code
- State machines
- Timer software
- Multi-tasking cooperativo (i task cooperano)

**Analogia:** "Cuoco che controlla 3 pentole sul fuoco, passando da una all'altra senza aspettare"

---

### Approccio 3: Interrupt-Driven Programming

**Paradigma:** Event-driven, interrupt-driven

**Lezioni:**
- Interrupt Service Routine (ISR)
- Hardware timer
- Preemptive scheduling (interrupt ha priorità)
- Atomic operations
- Volatile variables
- Race conditions

**Analogia:** "Timer da cucina che suona quando la pasta è pronta, mentre il cuoco fa altro"

---

### Approccio 4: Real-Time Operating System

**Paradigma:** Multi-threaded, preemptive scheduling

**Lezioni:**
- Task (thread leggeri)
- Scheduler preemptive con priorità
- Context switching
- Task states (RUNNING, READY, BLOCKED)
- Sincronizzazione (semafori, mutex, code)
- Stack allocation per task
- RTOS APIs e configurazione

**Analogia:** "Ristorante con chef (scheduler) che assegna cuochi (task) a piatti diversi in base all'urgenza (priorità)"

---

## 💡 Esercizi Proposti

### Livello Base

1. **Modifica Intervalli:** Cambia gli intervalli di lampeggio
2. **Aggiungi LED:** Aggiungi un 4° LED
3. **Pattern:** Crea pattern tipo "Knight Rider"

### Livello Intermedio

4. **Pulsante:** Aggiungi pulsante per start/stop lampeggio (Approccio 2)
5. **Potenziometro:** Controlla velocità LED con potenziometro (Approccio 2)
6. **Fade:** Implementa fade in/out con PWM (Approccio 2)

### Livello Avanzato

7. **Stato Finito:** Implementa FSM (Finite State Machine) per pattern complessi
8. **Light sleep:** Fra un evento e l’altro metti l’ESP32 in light sleep (`esp_light_sleep_start()`) e risveglialo con un timer o con il pulsante (Approccio 3)
9. **Più timer:** Usa tre timer hardware dell’ESP32, uno per LED, ciascuno con il proprio periodo (Approccio 3)
10. **Benchmark:** Misura precision timing e CPU usage dei quattro approcci

### Livello Expert (RTOS)

11. **Semafori:** Aggiungi pulsante che stoppa tutti i LED (binary semaphore)
12. **Mutex:** Proteggi accesso a risorsa condivisa (es. display LCD)
13. **Code FIFO:** Task producer/consumer con queue
14. **Timer Software:** Crea timer software con callback
15. **Priorità Dinamica:** Cambia priorità task a runtime
16. **Stack Analysis:** Monitora stack usage e ottimizza STACK_SIZE
17. **Idle Hook:** Implementa sleep mode in IDLE task per low-power
18. **Watchdog:** Implementa watchdog per rilevare task bloccati

---

## 🐛 Troubleshooting

### I LED non lampeggiano

- Verifica i collegamenti (GPIO 25, 26, 27) e la polarità dei LED.
- Controlla le resistenze da 220 Ω in serie.
- Non usare i GPIO 6–11 (sono collegati alla memoria flash) né i GPIO 34–39 (solo ingressi).

### L’approccio 3 (`02_led_interrupt.ino`) non compila (`timerBegin`, `timerAlarm`)

Gli esempi usano l’API dei timer del core **Arduino-ESP32 3.x**. Con il core 2.x le funzioni hanno parametri diversi: aggiorna il core dal Gestore schede.

### La scheda si riavvia di continuo

- **Stack troppo piccolo** in un task FreeRTOS: sull’ESP32 la dimensione si indica in byte; usa almeno 2048.
- **ISR troppo lenta** o che chiama funzioni non permesse (`Serial.print()`, `delay()`): interviene il watchdog.
- Il monitor seriale mostra il motivo del riavvio (per esempio `Guru Meditation Error` o `Task watchdog got triggered`).

### Il monitor seriale non mostra nulla

- Imposta **115200 baud**.
- Chiudi altri programmi che usano la porta seriale.
- Premi il pulsante **EN** (reset) della scheda.

### I LED lampeggiano in modo strano

- **Approccio 1**: è normale, è l’effetto del codice bloccante.
- **Approccio 3**: controlla che la ISR sia breve.

---

## 📚 Approfondimenti

- [millis()](https://www.arduino.cc/reference/en/language/functions/time/millis/) e il tutorial [Blink Without Delay](https://www.arduino.cc/en/Tutorial/BuiltInExamples/BlinkWithoutDelay)
- [attachInterrupt()](https://www.arduino.cc/reference/en/language/functions/external-interrupts/attachinterrupt/)
- [Timer dell’ESP32 nel core Arduino](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/timer.html)
- [FreeRTOS nell’ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/system/freertos.html) e la guida gratuita *Mastering the FreeRTOS Real Time Kernel* su [FreeRTOS.org](https://www.freertos.org/)
- [Piedinatura dell’ESP32](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/peripherals/gpio.html): quali GPIO usare e quali evitare

---

## 🔗 Collegamenti con il Corso

Questi esempi dimostrano concetti fondamentali del **Corso Programmazione Concorrente**:

- **Parte A** ([indice](../README.md)): sequenziale (A.01), polling (A.02), interrupt (A.03), RTOS (A.05)
- **Parte B** (processi): l’approccio 4 usa i task, che hanno molte analogie con i processi
- **Parte C** (thread): i task di FreeRTOS sono l’equivalente embedded dei thread

**Analogie con Sistemi Operativi:**

| Arduino                  | Sistema Operativo           | Modulo Corso |
|--------------------------|-----------------------------|--------------|
| `delay()`                | Processo sequenziale        | Modulo 1     |
| `millis()` polling       | Multi-tasking cooperativo   | Modulo 2     |
| Timer interrupt          | Interrupt handler (IRQ)     | Modulo 3     |
| FreeRTOS task            | Thread (pthread)            | Modulo 3     |
| `vTaskDelay()`           | `sleep()` / `pthread_yield()`| Modulo 3    |
| Scheduler RTOS           | Scheduler Linux/Windows     | Modulo 1     |
| Semafori FreeRTOS        | `sem_wait()` / `sem_post()` | Modulo 3     |
| Mutex FreeRTOS           | `pthread_mutex_lock()`      | Modulo 3     |
| Queue FreeRTOS           | Pipe / Message Queue        | Modulo 2     |

**Progressione Didattica:**

```
Approccio 1 (Sequenziale)
    ↓
Approccio 2 (Polling)        ← 80% progetti hobbistici
    ↓
Approccio 3 (Interrupt)      ← Sistemi real-time hard
    ↓
Approccio 4 (RTOS)           ← Sistemi embedded enterprise
```

---

## ⚡ Performance

### Misurazione Overhead

Aggiungi questo codice nel loop():

```cpp
// Misura tempo di esecuzione loop()
unsigned long loopStart = micros();
// ... codice loop ...
unsigned long loopTime = micros() - loopStart;

if (loopTime > 1000) {  // > 1ms
  Serial.print("Loop lento: ");
  Serial.print(loopTime);
  Serial.println(" us");
}
```

**Risultati tipici (ESP32 a 240 MHz):**

- Approccio 2: ~5-20 μs per iterazione loop
- Approccio 3: ~3-10 μs per iterazione loop (ISR: ~1-3 μs)
- Approccio 4: ~10-50 μs per context switch (scheduler molto efficiente)

---

## 🎯 Quale Esempio Usare?

### Decision Tree

```
Progetto semplice (<3 task)?
├─ SI → Approccio 1 o 2
│   └─ Serve reattività? → Approccio 2
│       └─ NO → Approccio 1 (ok per demo)
│
└─ NO → Progetto complesso (≥3 task)
    │
    ├─ Timing critico (<1ms)?
    │   └─ SI → Approccio 3 (Interrupt)
    │
    ├─ Molti task (>5)?
    │   └─ SI → Approccio 4 (RTOS)
    │
    ├─ Serve sincronizzazione complessa?
    │   └─ SI → Approccio 4 (RTOS)
    │
    ├─ Codice deve essere modulare/portabile?
    │   └─ SI → Approccio 4 (RTOS)
    │
    └─ Default → Approccio 2 (polling con millis)
```

### Perché l’ESP32

Tutti e quattro gli esempi girano sulla stessa scheda, l’**ESP32 DevKit V1**: 520 KB di RAM, due core a 240 MHz, quattro timer hardware e FreeRTOS già integrato. Si può così confrontare le tecniche sullo stesso hardware, dal codice sequenziale al multitasking con priorità.

---

## 📈 Evoluzione Paradigmi

Questi 4 esempi rappresentano l'**evoluzione storica** della programmazione embedded:

1. **Anni '70-'80:** Codice sequenziale con delay (Approccio 1)
2. **Anni '90:** Super-loop con polling (Approccio 2)
3. **Anni 2000:** Interrupt-driven (Approccio 3)
4. **Anni 2010+:** RTOS embedded (Approccio 4)

Oggi, l'**industria embedded** usa prevalentemente:
- **Approccio 2** (polling): Progetti semplici/consumer
- **Approccio 3** (interrupt): Automotive, controllo industriale
- **Approccio 4** (RTOS): IoT, robotica, aerospace, medicale

---

**Autore:** Corso Programmazione Concorrente  
**Licenza:** MIT  
**Versione:** 1.0
