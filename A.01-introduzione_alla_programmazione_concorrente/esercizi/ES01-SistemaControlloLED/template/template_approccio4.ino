/**
 * ============================================================================
 * ES01 - Sistema Controllo LED con Pulsanti
 * Approccio 4: RTOS (FreeRTOS)
 * ============================================================================
 * 
 * OBIETTIVO:
 * Creare 3 task FreeRTOS indipendenti per gestire sistema in modo modulare.
 * 
 * SPECIFICHE:
 * - Task1: Gestione BTN1 e LED1
 * - Task2: Gestione BTN2 e LED2
 * - Task3: Statistiche sistema
 * - Ogni task ha priorità configurabile
 * - Scheduler gestisce context switching automatico
 * 
 * SCHEDA: ESP32 DevKit V1 (core Arduino-ESP32 3.x)
 * BTN1 GPIO 18, BTN2 GPIO 19 (verso GND), LED1 GPIO 25, LED2 GPIO 26
 * 
 * FreeRTOS è già integrato nel core dell'ESP32: non servono librerie
 * né #include, e lo scheduler è già in esecuzione quando parte setup().
 * 
 * TEMPO STIMATO: 75 minuti
 * ============================================================================
 */

// ========== DEFINIZIONE PIN ==========
const int BTN1_PIN = 18;  // Pulsante 1 (verso GND, INPUT_PULLUP)
const int BTN2_PIN = 19;  // Pulsante 2 (verso GND, INPUT_PULLUP)
const int LED1_PIN = 25;  // LED rosso
const int LED2_PIN = 26;  // LED verde

// ========== COSTANTI ==========
const TickType_t BLINK_PERIOD = pdMS_TO_TICKS(100);  // 100ms
const TickType_t POLL_PERIOD = pdMS_TO_TICKS(50);    // 50ms polling

// ========== PRIORITÀ TASK ==========
const UBaseType_t BTN1_PRIORITY = 2;  // Alta priorità
const UBaseType_t BTN2_PRIORITY = 2;  // Alta priorità
const UBaseType_t STATS_PRIORITY = 1; // Bassa priorità

// ========== STACK SIZE ==========
#define STACK_SIZE 2048  // In BYTE sull'ESP32. Usa 4096 per i task che chiamano Serial

// ========== HANDLE TASK ==========
// TODO 1: Dichiara handle per i task
// SUGGERIMENTO:
// TaskHandle_t taskBtn1Handle = NULL;
// TaskHandle_t taskBtn2Handle = NULL;
// TaskHandle_t taskStatsHandle = NULL;

/* SCRIVI IL TUO CODICE QUI */




// ========== STATISTICHE CONDIVISE ==========
// Spinlock per le sezioni critiche: sull'ESP32 taskENTER_CRITICAL
// vuole come argomento l'indirizzo di un portMUX
portMUX_TYPE statsMux = portMUX_INITIALIZER_UNLOCKED;
volatile unsigned long btn1_pressCount = 0;
volatile unsigned long btn2_pressCount = 0;

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); }  // Attendi apertura seriale
  
  Serial.println("\n=== ES01 - Approccio 4: FreeRTOS ===");
  Serial.println("Task indipendenti con scheduler preemptive");
  Serial.println();
  
  // ========== CREAZIONE TASK ==========
  
  // TODO 2: Crea task per BTN1/LED1
  // SUGGERIMENTO:
  // BaseType_t result = xTaskCreate(
  //   TaskButton1,        // Funzione task
  //   "BTN1",             // Nome (debug)
  //   STACK_SIZE,         // Stack size
  //   NULL,               // Parametri
  //   BTN1_PRIORITY,      // Priorità
  //   &taskBtn1Handle     // Handle
  // );
  // if (result != pdPASS) {
  //   Serial.println("ERRORE: Task BTN1 non creato!");
  //   while(1);
  // }
  
  /* SCRIVI IL TUO CODICE QUI */
  
  
  
  
  
  
  
  
  
  Serial.println("[OK] Task BTN1 creato");
  
  // TODO 3: Crea task per BTN2/LED2 (analogo)
  
  /* SCRIVI IL TUO CODICE QUI */
  
  
  
  
  
  
  
  
  
  Serial.println("[OK] Task BTN2 creato");
  
  // TODO 4: Crea task statistiche
  
  /* SCRIVI IL TUO CODICE QUI */
  
  
  
  
  
  
  
  
  
  Serial.println("[OK] Task Stats creato");
  
  // NOTA: sull'ESP32 lo scheduler è già attivo, quindi i task partono
  // subito. Non serve (e non si deve) chiamare vTaskStartScheduler().
  Serial.println("\nTask in esecuzione.\n");
}

// ========== TASK BUTTON 1 ==========
// TODO 5: Implementa task per gestione BTN1 e LED1
//
// STRUTTURA:
// void TaskButton1(void *pvParameters) {
//   (void) pvParameters;  // Non usato
//   
//   // Setup pin (ogni task configura i propri pin)
//   pinMode(BTN1_PIN, INPUT_PULLUP);  // premuto = LOW
//   pinMode(LED1_PIN, OUTPUT);
//   
//   bool led_state = LOW;
//   
//   // Loop infinito task
//   for(;;) {
//     if (digitalRead(BTN1_PIN) == LOW) {   // premuto
//       // Pulsante premuto: lampeggia
//       led_state = !led_state;
//       digitalWrite(LED1_PIN, led_state);
//       
//       // Incrementa contatore (accesso atomico!)
//       taskENTER_CRITICAL(&statsMux);
//       btn1_pressCount++;
//       taskEXIT_CRITICAL(&statsMux);
//       
//       vTaskDelay(BLINK_PERIOD);  // Delay NON bloccante!
//     } else {
//       // Pulsante rilasciato: spento
//       digitalWrite(LED1_PIN, LOW);
//       vTaskDelay(POLL_PERIOD);   // Polling più veloce
//     }
//   }
// }

/* SCRIVI IL TUO CODICE QUI */
void TaskButton1(void *pvParameters) {
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
}

// ========== TASK BUTTON 2 ==========
// TODO 6: Implementa task per BTN2/LED2 (analogo a TaskButton1)

/* SCRIVI IL TUO CODICE QUI */
void TaskButton2(void *pvParameters) {
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
}

// ========== TASK STATISTICHE ==========
// TODO 7: Implementa task statistiche (stampa ogni 5 secondi)
//
// COSA STAMPARE:
// - Numero task attivi: uxTaskGetNumberOfTasks()
// - Stack libero per ogni task: uxTaskGetStackHighWaterMark(handle)
// - Heap libero: ESP.getFreeHeap()
// - Contatori premute pulsanti

/* SCRIVI IL TUO CODICE QUI */
void TaskStats(void *pvParameters) {
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
  
}

void loop() {
  // Sull'ESP32 loop() gira dentro un task normale ("loopTask", priorità 1).
  // Qui non ha nulla da fare: lo eliminiamo per liberare la sua memoria.
  vTaskDelete(NULL);
}

/**
 * ============================================================================
 * DOMANDE DI VERIFICA
 * ============================================================================
 * 
 * D1: Cosa fa lo scheduler FreeRTOS?
 * R1: ___________________________________________________________________
 * 
 * D2: Sull'ESP32 delay() chiama vTaskDelay(): che cosa significa per gli altri task?
 * R2: ___________________________________________________________________
 * 
 * D3: Cosa succede se stack di un task è troppo piccolo?
 * R3: ___________________________________________________________________
 * 
 * D4: Perché serve taskENTER_CRITICAL(&statsMux) / taskEXIT_CRITICAL(&statsMux)?
 * R4: ___________________________________________________________________
 * 
 * D5: Cosa significa "preemptive scheduling"?
 * R5: ___________________________________________________________________
 * 
 * ============================================================================
 * TEST
 * ============================================================================
 * 
 * Test 1: Verifica task indipendenti
 * Procedura: Premi BTN1 e BTN2 contemporaneamente
 * Risultato atteso: Entrambi LED lampeggiano indipendentemente
 * Risultato ottenuto: ___________________________________________________
 * 
 * Test 2: Monitor stack usage
 * Procedura: Leggi uxTaskGetStackHighWaterMark() dalle statistiche
 * (sull'ESP32 il valore è in BYTE)
 * Stack BTN1: _______ byte liberi (minimo durante test)
 * Stack BTN2: _______ byte liberi
 * Stack Stats: _______ byte liberi
 * Stack OK se > 256 byte liberi
 * 
 * Test 3: Heap memory
 * Free Heap iniziale: _______ bytes
 * Free Heap dopo 10 min: _______ bytes
 * Differenza: _______ bytes (dovrebbe essere ~0, no memory leak!)
 * 
 * ============================================================================
 * ESERCIZIO BONUS
 * ============================================================================
 * 
 * BONUS 1: Semaforo Binario
 * Quando BTN1 e BTN2 premuti CONTEMPORANEAMENTE, lampeggio sincronizzato:
 * 
 * SemaphoreHandle_t xSemaphore = NULL;
 * 
 * void setup() {
 *   xSemaphore = xSemaphoreCreateBinary();
 *   // ...
 * }
 * 
 * void TaskButton1(...) {
 *   if (btn1_pressed && btn2_pressed) {
 *     xSemaphoreGive(xSemaphore);  // Rilascia semaforo
 *   }
 * }
 * 
 * void TaskButton2(...) {
 *   if (xSemaphoreTake(xSemaphore, 0) == pdTRUE) {
 *     // Sincronizzato con TaskButton1!
 *   }
 * }
 * 
 * BONUS 2: Queue FIFO
 * TaskButton1 e TaskButton2 inviano eventi a TaskStats via queue:
 * 
 * QueueHandle_t eventQueue;
 * 
 * struct Event {
 *   int button;
 *   unsigned long timestamp;
 * };
 * 
 * void TaskButton1(...) {
 *   Event e = {1, millis()};
 *   xQueueSend(eventQueue, &e, 0);
 * }
 * 
 * void TaskStats(...) {
 *   Event e;
 *   if (xQueueReceive(eventQueue, &e, portMAX_DELAY) == pdTRUE) {
 *     Serial.print("BTN");
 *     Serial.print(e.button);
 *     Serial.print(" @ ");
 *     Serial.println(e.timestamp);
 *   }
 * }
 * 
 * BONUS 3: Priorità Dinamica
 * Cambia priorità task BTN1 quando premuto:
 * 
 * if (digitalRead(BTN1_PIN) == LOW) {   // premuto
 *   vTaskPrioritySet(NULL, 3);  // Aumenta priorità
 * } else {
 *   vTaskPrioritySet(NULL, 2);  // Ripristina
 * }
 * 
 * ============================================================================
 * NOTE IMPLEMENTATIVE
 * ============================================================================
 * 
 * TASK STATES (Stati Task):
 * 
 * RUNNING:    Task in esecuzione su CPU
 * READY:      Task pronto, in attesa di CPU
 * BLOCKED:    Task in attesa (vTaskDelay, semaforo, queue)
 * SUSPENDED:  Task sospeso manualmente
 * DELETED:    Task cancellato
 * 
 * Transizioni:
 * READY → RUNNING:   Scheduler assegna CPU
 * RUNNING → READY:   Task con priorità maggiore diventa ready
 * RUNNING → BLOCKED: vTaskDelay() o attesa risorsa
 * BLOCKED → READY:   Timeout o risorsa disponibile
 * 
 * SCHEDULER PREEMPTIVE:
 * 
 * Se task alta priorità diventa READY mentre task bassa priorità è RUNNING,
 * lo scheduler INTERROMPE (preempt) task basso e passa a task alto.
 * 
 * Esempio:
 * - TaskButton1 (priorità 2) è RUNNING
 * - TaskButton2 (priorità 2) è BLOCKED (in vTaskDelay)
 * - Timer scade, TaskButton2 diventa READY
 * - Scheduler fa context switch: TaskButton1→READY, TaskButton2→RUNNING
 * 
 * Se priorità uguali: Round-robin (time slicing)
 * 
 * STACK PER TASK:
 * 
 * Ogni task ha stack PRIVATO allocato alla creazione.
 * Stack contiene:
 * - Variabili locali
 * - Parametri funzione
 * - Indirizzi ritorno
 * - Registri CPU salvati (context switch)
 * 
 * STACK_SIZE:
 * - Nel FreeRTOS "standard" la dimensione è in PAROLE (word)
 * - Nel FreeRTOS dell'ESP32 (ESP-IDF) è in BYTE: 2048 = 2 KB
 * 
 * Stack overflow → CRASH! (la scheda si riavvia e il monitor seriale
 * mostra "Stack canary watchpoint triggered")
 * Usa uxTaskGetStackHighWaterMark() per monitorare.
 * 
 * CRITICAL SECTION:
 * 
 * taskENTER_CRITICAL(&mux) disabilita gli interrupt sul core corrente e
 * prende lo spinlock, così nemmeno l'altro core può entrare nella stessa
 * sezione critica. Usare per proteggere accesso a variabili condivise.
 * 
 * ATTENZIONE: Mantieni critical section BREVE (<10us)!
 * Disabilitare scheduler troppo a lungo riduce reattività sistema.
 * 
 * Alternativa: Mutex (migliore per operazioni lunghe)
 * 
 * VTASKDELAY() vs DELAY():
 * 
 * Nel FreeRTOS dell'ESP32 delay(ms) chiama vTaskDelay(): il task
 * corrente entra in stato BLOCKED e lo scheduler passa ad altri task.
 * Usare vTaskDelay(pdMS_TO_TICKS(100)) rende però esplicito che si tratta
 * di un'attesa gestita dallo scheduler, e funziona su ogni FreeRTOS.
 * 
 * Su schede senza RTOS (per esempio Arduino Uno) delay() è invece un
 * ciclo di attesa attiva: la CPU resta occupata e nessun altro può
 * lavorare.
 * 
 * IDLE TASK:
 * 
 * FreeRTOS crea automaticamente task IDLE (priorità 0, minima).
 * Esegue quando nessun altro task è READY.
 * 
 * Idle task può:
 * - Mettere CPU in sleep mode (risparmio energia)
 * - Garbage collection (cancellare task terminati)
 * - Hook per codice utente (configUSE_IDLE_HOOK)
 * 
 * RAM USAGE (ESP32):
 * 
 * L'ESP32 ha circa 320 KB di RAM disponibile per i dati.
 * - Ogni task: lo stack richiesto (2-4 KB) più circa 350 byte di TCB
 * - Code/Semafori: poche decine di byte ciascuno, più i dati in coda
 * 
 * Con ESP.getFreeHeap() puoi verificare quanta memoria resta libera.
 * 
 * ============================================================================
 */
