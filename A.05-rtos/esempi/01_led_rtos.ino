/**
 * Esempio 01: Lampeggio 3 LED - RTOS (Real-Time Operating System) (approccio 4 di 4)
 * Scheda: ESP32 DevKit V1 (core Arduino-ESP32 3.x), anche nel simulatore Wokwi.
 *
 * Questo esempio usa FreeRTOS per creare 3 TASK indipendenti.
 * Ogni LED è gestito da un task separato con priorità configurabile.
 * Lo scheduler RTOS gestisce automaticamente il context switching.
 *
 * Sull'ESP32 FreeRTOS è già integrato nel core: non servono librerie e
 * lo scheduler è già in esecuzione quando parte setup() (anche setup() e
 * loop() girano dentro un task, chiamato "loopTask").
 *
 * Hardware:
 * - LED1 (rosso) collegato al GPIO 25 (200 ms acceso / 200 ms spento)   - Priorità 1
 * - LED2 (verde) collegato al GPIO 26 (500 ms acceso / 500 ms spento)   - Priorità 1
 * - LED3 (blu) collegato al GPIO 27 (1000 ms acceso / 1000 ms spento) - Priorità 2
 * - Un quarto task stampa un contatore sulla seriale ogni secondo
 * - Resistenze da 220Ω in serie ad ogni LED
 */

const int LED1_PIN = 25;
const int LED2_PIN = 26;
const int LED3_PIN = 27;

// Sull'ESP32 la dimensione dello stack si indica in BYTE (non in parole):
// 2048 byte bastano per task semplici come questi.
const uint32_t STACK = 2048;

void TaskBlink1(void *pvParameters);
void TaskBlink2(void *pvParameters);
void TaskBlink3(void *pvParameters);
void TaskPrint(void *pvParameters);

void setup() {
  Serial.begin(115200);
  xTaskCreate(TaskBlink1, "Led1", STACK, NULL, 1, NULL);
  xTaskCreate(TaskBlink2, "Led2", STACK, NULL, 1, NULL);
  xTaskCreate(TaskBlink3, "Led3", STACK, NULL, 2, NULL);
  xTaskCreate(TaskPrint, "Print", STACK, NULL, 1, NULL);
  // Niente vTaskStartScheduler(): sull'ESP32 lo scheduler è già attivo.
}

void TaskBlink1(void *pvParameters) {
  pinMode(LED1_PIN, OUTPUT);
  while (1) {
    digitalWrite(LED1_PIN, HIGH);
    vTaskDelay(pdMS_TO_TICKS(200));
    digitalWrite(LED1_PIN, LOW);
    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

void TaskBlink2(void *pvParameters) {
  pinMode(LED2_PIN, OUTPUT);
  while (1) {
    digitalWrite(LED2_PIN, HIGH);
    vTaskDelay(pdMS_TO_TICKS(500));
    digitalWrite(LED2_PIN, LOW);
    vTaskDelay(pdMS_TO_TICKS(500));
  }
}

void TaskBlink3(void *pvParameters) {
  pinMode(LED3_PIN, OUTPUT);
  while (1) {
    digitalWrite(LED3_PIN, HIGH);
    vTaskDelay(pdMS_TO_TICKS(1000));
    digitalWrite(LED3_PIN, LOW);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void TaskPrint(void *pvParameters) {
  int counter = 0;
  while (1) {
    counter++;
    Serial.println(counter);
    vTaskDelay(pdMS_TO_TICKS(1000));
  }
}

void loop() {
  // Il loop() non ha nulla da fare: lo eliminiamo per liberare la sua memoria.
  vTaskDelete(NULL);
}
