# Capitolo 7 – Multitasking cooperativo e macchine a stati

> [← Interrupt](../A.03-interrupt/01-interrupt.md) · [Indice del modulo](README.md) · [Introduzione agli RTOS (FreeRTOS) →](../A.05-rtos/01-rtos-freertos.md)

## Obiettivi

- Trasformare sequenze temporizzate in **macchine a stati finiti (FSM)** non bloccanti.
- Costruire un piccolo **scheduler cooperativo** a tabella.
- Capire limiti e vantaggi del multitasking cooperativo rispetto a quello preemptive.

## 7.1 Il problema delle sequenze

Molte attività hanno più *passi* separati da attese: un semaforo (verde → giallo → rosso), l’apertura di una porta, l’invio di un comando a un modulo radio. Scritte in modo naturale usano `delay()`:

```cpp
void semaforo() {
  verde();  delay(5000);
  giallo(); delay(1000);
  rosso();  delay(4000);
}
```

Per 10 secondi il programma è sordo a tutto. La soluzione è **spezzare l’attività in stati** e ricordare in quale stato ci si trova.

## 7.2 Macchina a stati finiti (FSM)

Una FSM è definita da:

- un insieme finito di **stati** (cosa sto facendo);
- **eventi o condizioni** (è scaduto il tempo, è stato premuto un pulsante);
- **transizioni** (da quale stato a quale, in presenza di quale evento);
- **azioni** da eseguire all’ingresso, durante o all’uscita dallo stato.

```cpp
enum Stato { VERDE, GIALLO, ROSSO };
Stato stato = VERDE;
unsigned long tInizioStato = 0;

void entra(Stato nuovo) {          // azioni di ingresso nello stato
  stato = nuovo;
  tInizioStato = millis();
  switch (stato) {
    case VERDE:  accendiVerde();  break;
    case GIALLO: accendiGiallo(); break;
    case ROSSO:  accendiRosso();  break;
  }
}

void aggiornaSemaforo() {          // da chiamare a ogni giro del loop
  unsigned long trascorso = millis() - tInizioStato;
  switch (stato) {
    case VERDE:  if (trascorso >= 5000) entra(GIALLO); break;
    case GIALLO: if (trascorso >= 1000) entra(ROSSO);  break;
    case ROSSO:  if (trascorso >= 4000) entra(VERDE);  break;
  }
}
```

La funzione non attende mai: controlla, eventualmente cambia stato e **ritorna subito**. Si può aggiungere un pulsante pedonale semplicemente come nuovo evento che anticipa il passaggio al giallo.

**Consiglio di progetto**: prima di scrivere il codice disegna il diagramma degli stati con le frecce e le condizioni; ogni freccia diventa un `if`.

## 7.3 Uno scheduler cooperativo a tabella

Quando le attività sono molte, conviene organizzarle in una tabella con funzione e periodo, e lasciare a un ciclo il compito di richiamarle:

```cpp
struct Task {
  void (*funzione)();
  unsigned long periodo;    // ms
  unsigned long ultimo;     // istante dell’ultima esecuzione
};

void taskLed();
void taskSensore();
void taskDisplay();

Task tabella[] = {
  { taskLed,     500, 0 },
  { taskSensore, 100, 0 },
  { taskDisplay, 250, 0 },
};
const uint8_t N_TASK = sizeof(tabella) / sizeof(tabella[0]);

void loop() {
  unsigned long ora = millis();
  for (uint8_t i = 0; i < N_TASK; i++) {
    if (ora - tabella[i].ultimo >= tabella[i].periodo) {
      tabella[i].ultimo = ora;
      tabella[i].funzione();       // il task DEVE tornare in fretta
    }
  }
}
```

Aggiungere un’attività significa aggiungere una riga alla tabella. Librerie come *TaskScheduler* per Arduino offrono la stessa idea con funzionalità in più (priorità, callback di avvio e fine, attivazione su evento).

## 7.4 Task come oggetti

Quando lo stesso tipo di attività compare più volte (tre LED, due pulsanti), conviene raccogliere **dati e comportamento** in una classe. Ogni oggetto ricorda il proprio stato e offre un metodo `aggiorna()` non bloccante, da chiamare a ogni giro del `loop()`.

```cpp
class Lampeggiatore {
  uint8_t pin;
  unsigned long periodo, ultimo = 0;
  bool acceso = false;
public:
  Lampeggiatore(uint8_t p, unsigned long t) : pin(p), periodo(t) {}
  void inizia() { pinMode(pin, OUTPUT); }
  void aggiorna() {                       // non blocca mai
    unsigned long ora = millis();
    if (ora - ultimo >= periodo) {
      ultimo = ora;
      acceso = !acceso;
      digitalWrite(pin, acceso);
    }
  }
};

Lampeggiatore led1(25, 1000), led2(26, 500), led3(27, 200);   // GPIO dei tre LED

void setup() { led1.inizia(); led2.inizia(); led3.inizia(); }

void loop() {
  led1.aggiorna();
  led2.aggiorna();
  led3.aggiorna();
}
```

Lo stesso schema vale per un pulsante con debounce (una classe con il metodo `premuto()`) o per un’intera FSM: lo stato diventa un attributo e la funzione di aggiornamento un metodo. Il programma principale resta un elenco leggibile di oggetti da aggiornare.

## 7.5 Librerie pronte: TaskScheduler

La libreria **TaskScheduler** (installabile dal Library Manager di Arduino) offre uno scheduler cooperativo completo: periodo, numero di ripetizioni, attivazione e disattivazione a runtime, callback di avvio e di fine.

```cpp
#include <TaskScheduler.h>

void lampeggia() { digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN)); }   // LED integrato: GPIO 2
void saluta()    { Serial.println("Task 2 in esecuzione"); }

Scheduler runner;
// I task devono essere GLOBALI: devono esistere per tutta la durata del programma
//         periodo  ripetizioni     callback    scheduler  abilitato
Task t1(   1000,    TASK_FOREVER,   &lampeggia, &runner,   true);
Task t2(    500,    TASK_FOREVER,   &saluta,    &runner,   true);

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
}

void loop() {
  runner.execute();      // esegue i task scaduti, poi ritorna
}
```

> ⚠️ **Errore frequente**: dichiarare i `Task` come variabili locali dentro `setup()`. Alla fine di `setup()` gli oggetti vengono distrutti, ma lo scheduler conserva i loro indirizzi e il programma si comporta in modo imprevedibile.

Vantaggi: meno codice da scrivere e strumenti già pronti. Svantaggi: più memoria occupata e dipendenza da una libreria esterna. Le regole non cambiano: le callback devono essere **brevi e non bloccanti**, perché lo scheduler resta cooperativo.

## 7.6 Cooperativo e preemptive a confronto

| Aspetto | Cooperativo | Preemptive (RTOS) |
| --- | --- | --- |
| Chi cede la CPU | Il task, tornando allo scheduler | Il kernel, anche a task non finito |
| Context switch | Nessuno (semplici chiamate di funzione) | Salvataggio/ripristino di registri e stack |
| RAM | Uno stack condiviso | Uno stack per ogni task |
| Sincronizzazione | Quasi mai necessaria tra task | Indispensabile (mutex, code…) |
| Rischio principale | Un task lento blocca tutti | Race condition, deadlock |
| Latenza | Dipende dal task più lungo | Controllabile con le priorità |

## Best practice

- Ogni funzione-task fa poco lavoro e **ritorna sempre**: se serve attendere, cambia stato.
- Salva lo stato in variabili `static` o in una struttura per ciascuna FSM, non in variabili locali.
- Separa **logica di transizione** da **azioni**: il codice resta leggibile e testabile.
- Stima il tempo massimo di ogni task (misurandolo): la latenza peggiore è la somma dei più lunghi.

## Tip & trick

- Con `enum class` e `switch` il compilatore avvisa se dimentichi uno stato (`-Wswitch`).
- Per le FSM complesse usa una **tabella di transizioni** (stato × evento → nuovo stato): meno `if` annidati.
- Aggiungi sempre uno stato `ERRORE` o `TIMEOUT`: i sistemi reali falliscono.

## Esercizi

1. ★ Implementa il semaforo dell’esempio 6.2 con tre LED e fai in modo che un pulsante pedonale lo porti subito al giallo.
2. ★★ Disegna e codifica la FSM di una porta automatica (chiusa, in apertura, aperta, in chiusura, bloccata), con sensore di presenza e fine corsa.
3. ★★ Aggiungi allo scheduler del [paragrafo 7.3](#73-uno-scheduler-cooperativo-a-tabella) un campo `abilitato` per attivare e disattivare i task a runtime.
4. ★★ Riscrivi il caso di studio dell’irrigazione ([paragrafo 4.8](../A.02-polling_e_super_loop/01-polling-e-super-loop.md#48-caso-di-studio-un-sistema-di-irrigazione-intelligente)) con lo scheduler a tabella oppure con TaskScheduler, e trasforma la gestione del pulsante in una classe.
5. ★★★ Estendi lo scheduler con una priorità: se più task sono scaduti nello stesso giro, esegui prima quello a priorità maggiore.

## Quiz di autovalutazione 7

**7.1** In una macchina a stati finiti, che cosa determina una transizione?

- A) Solo il tempo trascorso dall’accensione
- B) Lo stato corrente e un evento (o una condizione)
- C) Il valore di `loop()`
- D) Il numero di task in esecuzione

**7.2** Che cosa significa multitasking cooperativo?

- A) Il kernel toglie la CPU ai task a intervalli regolari
- B) Ogni task ha il proprio stack e le proprie priorità
- C) Ogni task cede volontariamente il controllo terminando o tornando allo scheduler
- D) I task si eseguono su core diversi

**7.3** Qual è il rischio principale di uno scheduler cooperativo?

- A) Un task che non restituisce il controllo blocca tutti gli altri
- B) Richiede molta RAM per gli stack
- C) Non permette di usare i timer
- D) Impedisce l’uso degli interrupt

**7.4** Perché una FSM è preferibile a una sequenza con `delay()`?

- A) Perché usa meno righe di codice
- B) Perché non richiede variabili
- C) Perché funziona solo con `millis()`
- D) Perché scompone la sequenza in passi non bloccanti, mantenendo il sistema reattivo

<details>
<summary>Soluzioni del quiz</summary>

- **7.1 – B)** Lo stato corrente e un evento (o una condizione).
- **7.2 – C)** Ogni task cede volontariamente il controllo terminando o tornando allo scheduler.
- **7.3 – A)** Un task che non restituisce il controllo blocca tutti gli altri.
- **7.4 – D)** Perché scompone la sequenza in passi non bloccanti, mantenendo il sistema reattivo.

</details>

---

[← Interrupt](../A.03-interrupt/01-interrupt.md) · [Indice del modulo](README.md) · [Introduzione agli RTOS (FreeRTOS) →](../A.05-rtos/01-rtos-freertos.md)
