# Capitolo 9 – Comunicazione e sincronizzazione tra task: code, semafori, mutex

> [← Introduzione agli RTOS (FreeRTOS)](../A.05-rtos/01-rtos-freertos.md) · [Indice del modulo](README.md) · [I problemi della concorrenza: race condition, deadlock, inversione di priorità, starvation →](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md)

## Obiettivi

- Distinguere **comunicare** e **coordinarsi**.
- Usare code, semafori, mutex e notifiche di FreeRTOS.
- Collegare ISR e task con il pattern dell’elaborazione differita.

## 9.1 Perché servono strumenti dedicati

Più task che condividono dati o risorse non possono limitarsi a leggere e scrivere variabili globali: il kernel può togliere la CPU in qualsiasi punto ([capitolo 10](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md) mostrerà i danni). Servono strumenti che garantiscano **ordine** e **atomicità**.

I concetti generali (comunicazione, sincronizzazione e mutua esclusione, memoria condivisa e messaggi, produttore–consumatore) sono introdotti nel [capitolo 5](../A.02-polling_e_super_loop/02-comunicazione-tra-task.md): qui li realizziamo con gli strumenti di FreeRTOS.

| Esigenza | Strumento | Esempio |
| --- | --- | --- |
| Passare dati in sequenza | **Coda** (queue) | Misure da sensore a display |
| Segnalare un evento | **Semaforo binario** o **notifica** | ISR → task |
| Contare risorse o eventi | **Semaforo contatore** | Buffer disponibili |
| Accesso esclusivo a una risorsa | **Mutex** | Bus I²C, seriale, EEPROM |
| Attendere più condizioni | **Event group** | “Wi-Fi connesso E sensore pronto” |

## 9.2 Code: il pattern produttore–consumatore

Una coda è un buffer FIFO thread-safe che **copia** i dati inseriti. Il produttore non conosce il consumatore e viceversa: i due task restano disaccoppiati.

```cpp
QueueHandle_t codaMisure;

void taskSensore(void *p) {             // produttore
  for (;;) {
    int valore = analogRead(34);           // potenziometro: 0–4095
    xQueueSend(codaMisure, &valore, pdMS_TO_TICKS(10));   // attende max 10 ms se piena
    vTaskDelay(pdMS_TO_TICKS(100));
  }
}

void taskDisplay(void *p) {             // consumatore
  int v;
  for (;;) {
    if (xQueueReceive(codaMisure, &v, portMAX_DELAY) == pdTRUE) {
      Serial.printf("Misura: %d\n", v);
    }
  }
}

void setup() {
  Serial.begin(115200);
  codaMisure = xQueueCreate(10, sizeof(int));   // 10 elementi di tipo int
  xTaskCreate(taskSensore, "Sensore", 2048, NULL, 2, NULL);
  xTaskCreate(taskDisplay, "Display", 4096, NULL, 1, NULL);
}

void loop() { vTaskDelay(pdMS_TO_TICKS(1000)); }
```

Il consumatore resta **Blocked** su `xQueueReceive()` finché non arriva un dato: nessuno spreco di CPU, nessun polling. È la soluzione “pronta” di uno dei problemi classici della concorrenza; nel [capitolo 11](../A.08-problemi_classici/01-problemi-classici.md) vedrai come si costruisce con i semafori.

Per strutture più grandi di pochi byte si inviano **puntatori** a buffer allocati in precedenza, facendo attenzione a chi li possiede e li libera.

## 9.3 Semaforo binario: dall’ISR al task

Il pattern “ISR breve + elaborazione differita” ([capitolo 6](../A.03-interrupt/01-interrupt.md)) diventa elegante con un semaforo: l’ISR lo “dà”, il task lo “prende”.

```cpp
SemaphoreHandle_t semPulsante;

void IRAM_ATTR isrPulsante() {
  BaseType_t svegliato = pdFALSE;
  xSemaphoreGiveFromISR(semPulsante, &svegliato);   // versione FromISR
  if (svegliato) portYIELD_FROM_ISR();              // passa subito al task, se più prioritario
}

void taskPulsante(void *p) {
  for (;;) {
    if (xSemaphoreTake(semPulsante, portMAX_DELAY) == pdTRUE) {
      // elaborazione "pesante" fuori dall’ISR
      Serial.println("Pulsante premuto");
    }
  }
}

void setup() {
  Serial.begin(115200);
  semPulsante = xSemaphoreCreateBinary();
  pinMode(18, INPUT_PULLUP);                       // pulsante BTN1
  attachInterrupt(digitalPinToInterrupt(18), isrPulsante, FALLING);
  xTaskCreate(taskPulsante, "Pulsante", 2048, NULL, 3, NULL);
}
```

Su FreeRTOS “vanilla” l’ultima chiamata si scrive `portYIELD_FROM_ISR(svegliato)`. Dentro un’ISR si usano **solo** le funzioni con suffisso `FromISR`: le altre potrebbero bloccarsi.

Un **semaforo contatore** (`xSemaphoreCreateCounting(max, iniziale)`) conta eventi accumulati o risorse disponibili (ad esempio 3 buffer liberi).

## 9.4 Mutex: mutua esclusione

Se due task usano contemporaneamente la stessa periferica (la seriale, il bus I²C) l’output si mescola o la comunicazione si corrompe. Il **mutex** garantisce che un solo task alla volta entri nella **sezione critica**.

```cpp
SemaphoreHandle_t mutexSerial;

void stampa(const char *msg) {
  if (xSemaphoreTake(mutexSerial, pdMS_TO_TICKS(100)) == pdTRUE) {
    Serial.println(msg);                 // sezione critica breve
    xSemaphoreGive(mutexSerial);         // chi prende, rilascia!
  }
}

// nel setup: mutexSerial = xSemaphoreCreateMutex();
```

Differenze con un semaforo binario:

- il mutex ha un **proprietario**: solo il task che lo ha preso deve rilasciarlo;
- il mutex di FreeRTOS implementa l’**ereditarietà di priorità** ([capitolo 10](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md));
- non va usato dalle ISR.

## 9.5 Notifiche dirette ai task

Più leggere e veloci dei semafori: ogni task ha un valore di notifica integrato.

```cpp
TaskHandle_t hElabora;

void taskElabora(void *p) {
  for (;;) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   // attende la notifica
    // ... elaborazione ...
  }
}
// da un altro task:  xTaskNotifyGive(hElabora);
// da un’ISR:        vTaskNotifyGiveFromISR(hElabora, &svegliato);
```

Ottime per il caso “un evento, un task destinatario”. Gli **event group** estendono l’idea a più bit di stato, utili per attendere combinazioni di condizioni, mentre i **software timer** eseguono funzioni periodiche o one-shot in un task del kernel senza creare task dedicati.

## 9.6 Quale strumento scelgo?

- Devo trasferire **dati**? → coda.
- Devo **segnalare** un evento a un task noto? → notifica diretta.
- Devo segnalare a **più** task, o attendere più bit? → event group.
- Devo **proteggere** una risorsa? → mutex.
- Devo contare occorrenze o risorse? → semaforo contatore.

## Best practice

- **Sezioni critiche brevissime**: prendi il mutex, fai l’operazione, rilascialo. Nessuna chiamata bloccante dentro.
- Usa sempre un **timeout** finito e gestisci il caso di fallimento.
- Preferisci la **comunicazione** (code) alla condivisione di memoria: meno stato condiviso, meno bug.
- Assegna a ogni risorsa un solo “proprietario”: un task che gestisce la periferica e riceve richieste tramite coda (*gatekeeper*).

## Tip & trick

- Il pattern **gatekeeper**: un task di logging riceve stringhe da una coda e le scrive sulla seriale; gli altri task non toccano mai la seriale e non servono mutex.
- Controlla sempre il valore di ritorno delle `xQueueCreate`/`xSemaphoreCreate...`: in caso di RAM esaurita restituiscono `NULL`.
- Per misurare le code usa `uxQueueMessagesWaiting()`: una coda sempre piena indica un consumatore troppo lento.

## Esercizi

1. ★ Realizza il sistema sensore → coda → display dell’esempio 8.2 e osserva cosa accade riducendo la lunghezza della coda a 1 con un consumatore lento.
2. ★★ Due task stampano continuamente messaggi diversi sulla seriale: osserva il mescolamento, poi risolvilo prima con un mutex e poi con un task *gatekeeper*.
3. ★★ Collega un pulsante con ISR e semaforo binario; il task conta le pressioni e le accende su un display, includendo il debounce.
4. ★★★ Progetta un sistema con tre task (acquisizione, filtro, comunicazione) collegati da due code. Quali priorità scegli e perché?

## Quiz di autovalutazione 9

**9.1** Quale strumento usi per passare una sequenza di misure da un task a un altro?

- A) Una variabile globale
- B) Una coda (queue)
- C) Un event group
- D) Un software timer

**9.2** Che cosa distingue un mutex da un semaforo binario?

- A) Il mutex può essere usato solo nelle ISR
- B) Il mutex non può essere preso da più task
- C) Ha il concetto di proprietario e supporta l’ereditarietà di priorità
- D) Non ha un timeout

**9.3** Perché dentro un’ISR si usano le funzioni con suffisso `FromISR`?

- A) Perché le API standard possono bloccare, e in un’ISR non è consentito bloccarsi
- B) Perché sono più lente e quindi più sicure
- C) Perché funzionano solo con ESP32
- D) Perché non richiedono un kernel

**9.4** Che cosa significa chiamare `xQueueReceive()` con `portMAX_DELAY`?

- A) Il task legge solo se c’è un dato, altrimenti prosegue
- B) Il task legge e cancella la coda
- C) Il task attende al massimo un tick
- D) Il task resta Blocked finché non arriva un dato, senza consumare CPU

<details>
<summary>Soluzioni del quiz</summary>

- **9.1 – B)** Una coda (queue).
- **9.2 – C)** Ha il concetto di proprietario e supporta l’ereditarietà di priorità.
- **9.3 – A)** Perché le API standard possono bloccare, e in un’ISR non è consentito bloccarsi.
- **9.4 – D)** Il task resta Blocked finché non arriva un dato, senza consumare CPU.

</details>

---

[← Introduzione agli RTOS (FreeRTOS)](../A.05-rtos/01-rtos-freertos.md) · [Indice del modulo](README.md) · [I problemi della concorrenza: race condition, deadlock, inversione di priorità, starvation →](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md)
