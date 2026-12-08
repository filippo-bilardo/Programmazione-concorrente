# Capitolo 12 – Parallelismo reale: sistemi multicore, DMA e periferiche hardware

> [← I problemi classici di sincronizzazione](../A.08-problemi_classici/01-problemi-classici.md) · [Indice del modulo](README.md) · [Progettare, testare e fare debug di sistemi concorrenti →](../A.10-progettazione_test_e_debug/01-progettazione-test-debug.md)

## Obiettivi

- Distinguere il pseudo-parallelismo di un RTOS dal parallelismo vero.
- Usare i due core di un ESP32 e conoscere i rischi dell’SMP.
- Delegare lavoro all’hardware con DMA e periferiche dedicate.
- Avere un’idea di come cambia il parallelismo nei processori dei PC (cenni).

## 12.1 Dove c’è parallelismo vero in un microcontrollore

Su un MCU a core singolo un RTOS crea l’**illusione** del parallelismo alternando i task. Il parallelismo vero esiste invece a più livelli:

1. **Periferiche hardware** che lavorano da sole mentre la CPU fa altro: timer, PWM, UART, SPI, ADC, contatori e encoder in hardware.
2. **DMA**: trasferisce dati tra periferiche e memoria senza usare la CPU.
3. **Più core**: ESP32 (due core), Raspberry Pi Pico/RP2040 (due Cortex-M0+), alcune famiglie STM32 con doppio core.

## 12.2 Due core su ESP32

Sull’ESP32 FreeRTOS lavora in modalità **SMP** (*symmetric multiprocessing*): due core con la stessa memoria. Nel core Arduino, `setup()` e `loop()` girano sul **core 1**, mentre lo stack Wi-Fi e Bluetooth lavora sul **core 0**.

Per scegliere il core:

```cpp
void taskAcquisizione(void *p) {
  for (;;) {
    // lettura sensori con scadenze strette
    Serial.printf("Acquisizione sul core %d\n", xPortGetCoreID());
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void taskRete(void *p) {
  for (;;) {
    // comunicazione Wi-Fi / MQTT
    Serial.printf("Rete sul core %d\n", xPortGetCoreID());
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void setup() {
  Serial.begin(115200);
  //                         funzione        nome    stack  par prio handle core
  xTaskCreatePinnedToCore(taskAcquisizione, "Acq",  4096, NULL, 3, NULL, 1);
  xTaskCreatePinnedToCore(taskRete,         "Rete", 8192, NULL, 2, NULL, 0);
}
void loop() { vTaskDelay(pdMS_TO_TICKS(1000)); }
```

Con `xTaskCreate()` il kernel può eseguire il task su qualunque core; con `xTaskCreatePinnedToCore()` lo **fissa** al core scelto (*affinity*).

**Uso tipico**: il core con le attività real-time critiche (acquisizione, controllo) è isolato da quello che gestisce rete, interfaccia e logging, che hanno tempi meno prevedibili.

## 12.3 Nuovi rischi con il vero parallelismo

- Due task con **stessa priorità** ora girano *davvero insieme*: errori che prima comparivano raramente si manifestano spesso.
- **Disabilitare gli interrupt non basta** a proteggere una sezione critica: l’altro core continua a eseguire. Servono **spinlock** (`portMUX_TYPE`, `portENTER_CRITICAL`) o mutex.
- Gli accessi alle periferiche condivise vanno comunque serializzati.
- La **priorità** non garantisce più l’esclusione: un task a priorità maggiore su un core non impedisce a uno a priorità minore di girare sull’altro.

## 12.4 DMA: trasferimenti senza CPU

Il **Direct Memory Access** è un controller che sposta blocchi di dati tra memoria e periferiche (ADC, UART, SPI, I²S, display) senza passare per la CPU. Quest’ultima configura il trasferimento (sorgente, destinazione, lunghezza) e viene avvisata con un interrupt a fine trasferimento.

| Metodo | Come funziona | Carico sulla CPU per ricevere 1000 byte |
| --- | --- | --- |
| Polling | La CPU legge il registro a ogni giro | Molto alto, costante |
| Interrupt per byte | Un’ISR per ogni byte | Medio: 1000 ISR |
| **DMA** | Un solo interrupt a fine blocco | Minimo: 1 ISR |

**Double buffering (ping-pong)**: due buffer. Mentre il DMA riempie A, la CPU (o un task) elabora B; a fine trasferimento i ruoli si scambiano. Molti DMA generano un interrupt a *metà* buffer (*half transfer*) e uno a *fine* buffer (*transfer complete*), per implementare la tecnica con un solo buffer circolare.

```
  ADC --DMA--> [ buffer A | buffer B ]  ---> task di elaborazione
                 ^ half-transfer       ^ transfer complete
```

## 12.5 Delegare all’hardware

Prima di scrivere codice che “fa” qualcosa nel tempo, chiediti se una periferica lo fa da sola:

- **PWM** hardware (LEDC su ESP32, timer su AVR) invece di accendere e spegnere un pin a mano.
- **Timer in modalità capture** per misurare la durata degli impulsi senza ISR.
- **Encoder in hardware** (PCNT su ESP32) per contare impulsi senza perderne.
- **Watchdog** e **RTC** per reset di sicurezza e risveglio periodico a basso consumo.

## 12.6 Quanto accelera un secondo core? La legge di Amdahl

Se una frazione *p* del lavoro è parallelizzabile su *N* unità, il massimo guadagno di velocità è:

> **S = 1 / ((1 − p) + p / N)**

Con *p* = 0,8 e *N* = 2: S = 1 / (0,2 + 0,4) ≈ **1,67**. Con *N* = 4: S = 1 / (0,2 + 0,2) = **2,5**. La parte sequenziale (20%) limita comunque l’accelerazione a 5 anche con infiniti core. Per questo, su MCU, il secondo core si usa più per **separare compiti** che per “dividere un calcolo”.

| Parte parallelizzabile *p* | 2 core | 4 core | 8 core | Infiniti core |
| --- | --- | --- | --- | --- |
| 50% | 1,33 | 1,60 | 1,78 | 2 |
| 80% | 1,67 | 2,50 | 3,33 | 5 |
| 95% | 1,90 | 3,48 | 5,93 | 20 |

## 12.7 Il parallelismo nei PC (cenni)

I microcontrollori hanno un’architettura semplice: pochi core, memoria interna con tempi di accesso quasi uniformi, nessuna cache per i dati in RAM. I processori dei PC e dei server, che incontrerai nei moduli su processi e thread, aggiungono alcuni livelli che è utile conoscere almeno per nome:

- **core fisici e core logici**: con il *Simultaneous Multithreading* (l’*Hyper-Threading* di Intel) ogni core fisico appare al sistema operativo come due core logici, che ne condividono le unità di calcolo;
- **cache**: ogni core tiene una copia dei dati in memorie piccole e velocissime; l’hardware le mantiene coerenti, ma due thread che scrivono variabili vicine possono rallentarsi a vicenda (*false sharing*);
- **riordino della memoria**: compilatore e CPU possono riordinare letture e scritture, perciò per comunicare tra core si usano tipi atomici e primitive di sincronizzazione, mai semplici variabili `volatile`. Vale anche sull’ESP32 ([paragrafo 12.3](#123-nuovi-rischi-con-il-vero-parallelismo));
- **memoria distribuita**: oltre un certo numero di core si passa a più computer collegati in rete, che comunicano solo scambiando messaggi (cluster, MPI);
- **GPU**: migliaia di core semplici che eseguono la stessa istruzione su dati diversi, ideali per grafica e machine learning.

## Best practice

- Parti da un’architettura a **task su core singolo**; passa al secondo core solo se misuri un problema reale.
- Isola le attività real-time dal Wi-Fi e dai carichi non deterministici.
- Comunica tra core con **code**, non con variabili condivise.
- Usa il DMA ogni volta che trasferisci blocchi di dati regolari.

## Tip & trick

- Con `vTaskGetInfo()` o `uxTaskGetSystemState()` puoi vedere quale task occupa quanta CPU e su quale core.
- Se un task sul core 0 manda in crisi il Wi-Fi, controlla la sua priorità e che usi `vTaskDelay()`.
- Fissa all’inizio la **mappa dei core** e documentala: chi gira dove, con quale priorità.

## Esercizi

1. ★ Esegui l’esempio 10.2 e osserva su quale core girano i task; prova a cambiare il core da cui parte ogni task.
2. ★★ Fai calcolare a due task, uno per core, metà di una somma molto grande e confronta il tempo con la versione a task singolo. Quanto è vicino alla previsione di Amdahl?
3. ★★ Acquisisci un segnale analogico a 10 kHz con ADC e DMA e invia un blocco di 512 campioni a un task di filtraggio tramite coda.
4. ★★★ Progetta il partizionamento dei task di una **stazione meteo** (sensori, display, Wi-Fi/MQTT, logging su SD) sui due core, giustificando priorità e comunicazioni.

## Quiz di autovalutazione 12

**12.1** Quale delle seguenti realizza un vero parallelismo su un microcontrollore?

- A) Due task che si alternano su un solo core
- B) Un controller DMA che trasferisce dati mentre la CPU esegue altro codice
- C) Due interrupt annidati
- D) Un `delay()` seguito da un altro `delay()`

**12.2** Perché, su un sistema dual-core, disabilitare gli interrupt non basta a proteggere una sezione critica?

- A) Perché gli interrupt sono sempre abilitati
- B) Perché i core non condividono la memoria
- C) Perché l’altro core continua a eseguire e può accedere agli stessi dati: serve uno spinlock o un mutex
- D) Perché `volatile` lo impedisce

**12.3** A che cosa serve il double buffering con il DMA?

- A) A elaborare un buffer mentre il DMA riempie l’altro
- B) A raddoppiare la frequenza del clock
- C) A evitare l’uso degli interrupt
- D) A far girare i task su due core

**12.4** Secondo la legge di Amdahl, se l’80% di un lavoro è parallelizzabile, con due core l’accelerazione massima è circa:

- A) 2,00
- B) 1,25
- C) 0,8
- D) 1,67

<details>
<summary>Soluzioni del quiz</summary>

- **12.1 – B)** Un controller DMA che trasferisce dati mentre la CPU esegue altro codice.
- **12.2 – C)** Perché l’altro core continua a eseguire e può accedere agli stessi dati: serve uno spinlock o un mutex.
- **12.3 – A)** A elaborare un buffer mentre il DMA riempie l’altro.
- **12.4 – D)** 1,67 (S = 1 / (0,2 + 0,8/2)).

</details>

---

[← I problemi classici di sincronizzazione](../A.08-problemi_classici/01-problemi-classici.md) · [Indice del modulo](README.md) · [Progettare, testare e fare debug di sistemi concorrenti →](../A.10-progettazione_test_e_debug/01-progettazione-test-debug.md)
