# Concorrenza nei sistemi embedded: tecniche, pattern e best practice

> [← Progetto finale: centralina di monitoraggio ambientale con allarme](01-progetto-finale.md) · [Indice del modulo](README.md) · [Parte B: i processi →](../B.01-dal_programma_al_processo/README.md)

Dec 7, 2026 · @Filippo Bilardo

> 💡 Questo capitolo riassume le tecniche in forma generale, con esempi in C validi per molti microcontrollori (spesso i Cortex-M). In laboratorio gli esercizi della [sezione 9](#9-esercizi-proposti) si svolgono sull’ESP32 DevKit V1, con le funzioni viste nei capitoli 4–12: per esempio `portENTER_CRITICAL()` al posto di `__disable_irq()` e i timer del core Arduino-ESP32 al posto di `SysTick_Handler()`.

## Introduzione

Un sistema embedded deve quasi sempre fare più cose "contemporaneamente": leggere sensori, aggiornare un display, gestire una comunicazione seriale, rispondere a un pulsante, il tutto rispettando vincoli di tempo precisi. La maggior parte dei microcontrollori, però, ha un solo core: la concorrenza va quindi costruita via software, alternando l'esecuzione delle diverse attività in modo che ciascuna rispetti le proprie scadenze.

È utile distinguere due concetti spesso confusi:

- **Concorrenza**: più attività sono in corso nello stesso intervallo di tempo, ma la CPU ne esegue una alla volta, alternandole (interleaving).
- **Parallelismo**: più attività vengono eseguite fisicamente nello stesso istante, su core diversi o su periferiche hardware autonome (DMA, timer, controller di comunicazione).

Le tecniche si dispongono lungo una scala di complessità crescente: super-loop, interrupt, macchine a stati e multitasking cooperativo, scheduler time-triggered, RTOS con preemption, fino ai sistemi multicore. Non esiste la tecnica migliore in assoluto: la scelta dipende dai vincoli temporali (hard o soft real-time), dalla memoria disponibile, dalla complessità dell'applicazione e dalla necessità di certificazione.

> **Tip** – Prima di scegliere un'architettura, compila una tabella delle attività con periodo, tempo di esecuzione nel caso peggiore (WCET) e scadenza. Questi tre numeri guidano tutte le decisioni successive.

## 1. Il super-loop (foreground/background)

Il super-loop è la forma più semplice di concorrenza: un ciclo infinito in `main()` che chiama in sequenza le funzioni delle varie attività. È l'architettura tipica di uno sketch Arduino (`loop()`).

```c
int main(void) {
    hw_init();
    while (1) {
        leggi_sensori();
        aggiorna_display();
        gestisci_seriale();
        controlla_pulsanti();
    }
}
```

Il tempo di risposta di ciascuna attività, nel caso peggiore, è la somma dei tempi di esecuzione di tutte le funzioni del ciclo. Se una funzione si blocca (per esempio con un `delay(500)` o un'attesa attiva su una periferica), tutte le altre si fermano.

### Polling non bloccante con i timestamp

Il rimedio classico è eliminare le attese e controllare il tempo trascorso tramite un contatore di sistema:

```c
uint32_t t_led = 0, t_sens = 0;

while (1) {
    uint32_t now = millis();
    if (now - t_led >= 500)  { t_led  = now; toggle_led(); }
    if (now - t_sens >= 100) { t_sens = now; leggi_sensori(); }
    gestisci_seriale();   /* sempre, a ogni giro */
}
```

> **Tip** – Scrivi sempre il confronto come `now - t_prec >= periodo` e mai come `now >= t_prec + periodo`. Con l'aritmetica senza segno la sottrazione funziona correttamente anche quando il contatore va in overflow (per `millis()` a 32 bit dopo circa 49,7 giorni).

**Vantaggi**: semplicità, nessun overhead, comportamento facile da seguire con il debugger. **Svantaggi**: latenza che cresce con il numero di attività, nessuna gestione delle priorità, codice difficile da mantenere quando le attività aumentano.

## 2. Interrupt e routine di servizio (ISR)

Gli interrupt sono il primo vero meccanismo di concorrenza: una periferica (timer, UART, GPIO, ADC) segnala un evento e la CPU sospende il codice in corso per eseguire la routine di servizio (ISR). Al termine riprende esattamente da dove si era fermata. Si ottiene così un'architettura *foreground/background*: le ISR gestiscono gli eventi urgenti, il super-loop elabora i dati con calma.

### Regole d'oro per le ISR

1. **Brevi e veloci**: acquisisci il dato, imposta un flag o inseriscilo in un buffer, ed esci. L'elaborazione si fa nel ciclo principale (pattern *deferred processing*).
2. **Niente attese**: mai `delay()`, cicli di polling o funzioni bloccanti.
3. **Niente funzioni non rientranti**: evita `printf()`, `malloc()` e le funzioni di libreria che usano stato globale.
4. **Azzera il flag di interrupt** della periferica, se l'hardware non lo fa automaticamente, altrimenti la ISR si riattiva subito.

### La parola chiave `volatile`

Una variabile condivisa tra ISR e ciclo principale va dichiarata `volatile`. Senza, il compilatore può tenerne il valore in un registro e non accorgersi mai che la ISR l'ha modificata.

```c
volatile bool dato_pronto = false;
volatile uint16_t valore_adc;

void ADC_IRQHandler(void) {
    valore_adc  = ADC->DR;   /* lettura del registro dati */
    dato_pronto = true;
}

int main(void) {
    while (1) {
        if (dato_pronto) {
            dato_pronto = false;
            elabora(valore_adc);
        }
    }
}
```

> **Attenzione** – `volatile` impedisce le ottimizzazioni sulla variabile, ma **non** garantisce l'atomicità. Su un MCU a 8 bit la lettura di un `uint16_t` richiede due istruzioni: un interrupt può arrivare tra le due e produrre un valore "misto".

### Sezioni critiche

Per proteggere l'accesso a dati condivisi non atomici si crea una sezione critica disabilitando temporaneamente gli interrupt. Su Cortex-M è bene salvare e ripristinare lo stato precedente, così la funzione resta corretta anche se chiamata con gli interrupt già disabilitati:

```c
uint32_t primask = __get_PRIMASK();
__disable_irq();
/* --- sezione critica: più breve possibile --- */
uint16_t copia = valore_adc;
__set_PRIMASK(primask);
```

### Priorità e annidamento

I controller moderni (come l'NVIC dei Cortex-M) assegnano una priorità a ogni sorgente: un interrupt più prioritario può interrompere una ISR meno prioritaria (*nesting*). Si possono anche mascherare solo gli interrupt sotto una certa soglia (registro `BASEPRI`), lasciando attivi quelli critici.

> **Tip** – Misura la durata delle ISR alzando un pin GPIO all'ingresso e abbassandolo all'uscita: con un oscilloscopio o un analizzatore logico vedi subito durata, frequenza e jitter.

## 3. Macchine a stati finiti e multitasking cooperativo

Quando un'attività è composta da più fasi con attese intermedie, si può scomporla in una **macchina a stati finiti (FSM)**. Ogni chiamata esegue un passo breve, verifica se può avanzare allo stato successivo e restituisce subito il controllo. Più FSM chiamate a turno dal super-loop realizzano un **multitasking cooperativo**: ogni task "cede" volontariamente la CPU.

### Esempio: lampeggio con pulsante e antirimbalzo

```c
typedef enum { ATTESA, DEBOUNCE, PREMUTO } stato_btn_t;

void task_pulsante(void) {
    static stato_btn_t stato = ATTESA;
    static uint32_t t0;

    switch (stato) {
    case ATTESA:
        if (pin_premuto()) { t0 = millis(); stato = DEBOUNCE; }
        break;
    case DEBOUNCE:
        if (millis() - t0 >= 20)
            stato = pin_premuto() ? PREMUTO : ATTESA;
        break;
    case PREMUTO:
        if (!pin_premuto()) { evento_click(); stato = ATTESA; }
        break;
    }
}

int main(void) {
    while (1) {
        task_pulsante();
        task_led();
        task_seriale();
    }
}
```

Le variabili `static` conservano lo stato tra una chiamata e l'altra: la FSM sostituisce lo stack che un RTOS assegnerebbe a ciascun task.

### Protothreads e coroutine

Scrivere FSM a mano diventa scomodo quando le fasi sono molte. I **protothreads** (Adam Dunkels, usati per esempio in Contiki) sono macro C che trasformano un codice sequenziale in una FSM implicita, basata su uno `switch` nascosto e sul numero di riga (`__LINE__`). Il codice sembra bloccante, ma ogni `PT_WAIT_UNTIL` restituisce il controllo:

```c
PT_THREAD(lampeggio(struct pt *pt)) {
    static uint32_t t0;
    PT_BEGIN(pt);
    while (1) {
        led_on();  t0 = millis();
        PT_WAIT_UNTIL(pt, millis() - t0 >= 200);
        led_off(); t0 = millis();
        PT_WAIT_UNTIL(pt, millis() - t0 >= 800);
    }
    PT_END(pt);
}
```

Ogni protothread occupa solo 2 byte di stato, ma le variabili locali non sopravvivono alle attese (vanno dichiarate `static`) e non si può usare uno `switch` dentro il thread. Lo stesso modello, con un supporto nativo del linguaggio, si ritrova nelle coroutine C++20 e nel framework `async` di Rust per embedded (Embassy).

**Limite del modello cooperativo**: un task che non cede la CPU (un ciclo lungo, un calcolo pesante) blocca tutti gli altri. La correttezza temporale dipende dalla disciplina di chi scrive il codice.

> **Best practice** – Disegna sempre il diagramma degli stati prima di scrivere lo `switch`, e gestisci esplicitamente il caso `default` come errore: è la rete di sicurezza contro una variabile di stato corrotta.

## 4. Lo scheduler time-triggered

Uno scheduler time-triggered (o *cyclic executive*) organizza i task in una tabella e li avvia in base a un tick periodico generato da un timer. Il modello, reso popolare da Michael Pont per i sistemi embedded in C, è molto usato in ambito automotive, avionico e ferroviario perché il suo comportamento è **deterministico**: si sa a priori quale task gira in ogni istante.

```c
typedef struct {
    void (*funzione)(void);
    uint16_t periodo;    /* in tick */
    uint16_t ritardo;    /* tick al prossimo avvio */
} task_t;

static task_t tabella[] = {
    { task_led,     500, 0 },
    { task_sensori, 100, 3 },   /* offset per sfasare i task */
    { task_seriale,  10, 1 },
};
#define N_TASK (sizeof tabella / sizeof tabella[0])

volatile uint8_t tick_pendenti = 0;

void SysTick_Handler(void) {   /* ogni 1 ms */
    tick_pendenti++;
}

void dispatcher(void) {
    while (tick_pendenti) {
        __disable_irq(); tick_pendenti--; __enable_irq();
        for (uint8_t i = 0; i < N_TASK; i++) {
            if (tabella[i].ritardo == 0) {
                tabella[i].funzione();
                tabella[i].ritardo = tabella[i].periodo;
            }
            tabella[i].ritardo--;
        }
    }
    __WFI();   /* sleep fino al prossimo interrupt: risparmio energetico */
}
```

I concetti chiave sono:

- **Major cycle (iperperiodo)**: il minimo comune multiplo dei periodi, dopo il quale lo schema si ripete identico.
- **Minor cycle**: l'intervallo di tick in cui ogni task deve completarsi.
- **Offset**: sfasare l'avvio dei task evita che più attività cadano nello stesso tick e sforino il minor cycle.

Il vincolo fondamentale è che, in ogni tick, la somma dei tempi di esecuzione dei task avviati sia minore della durata del tick. Gli interrupt asincroni sono ridotti al minimo (spesso solo il timer): gli eventi esterni si leggono per polling all'interno dei task.

> **Tip** – Aggiungi un controllo di *overrun*: se all'inizio del dispatcher `tick_pendenti` è maggiore di 1, un task ha sforato il tempo disponibile. Registra l'evento o porta il sistema in uno stato sicuro.

## 5. RTOS: multitasking con preemption

Un sistema operativo real-time (RTOS) come FreeRTOS, Zephyr, ThreadX (oggi Eclipse ThreadX) o RTX gestisce task indipendenti, ciascuno con il proprio **stack** e una **priorità**. Lo scheduler esegue sempre il task pronto con priorità più alta e lo sostituisce (*preemption*) appena diventa pronto un task più importante, senza che il codice debba cedere la CPU esplicitamente.

### Stati di un task

- **Running**: in esecuzione sulla CPU.
- **Ready**: pronto, in attesa che la CPU si liberi.
- **Blocked**: in attesa di un evento (un ritardo, un semaforo, un messaggio in coda).
- **Suspended**: escluso dallo scheduling finché non viene ripreso esplicitamente.

Il passaggio da un task all'altro (*context switch*) salva i registri del task uscente sul suo stack e ripristina quelli del task entrante. Su Cortex-M avviene nell'eccezione `PendSV`, a priorità minima, così non ritarda mai le ISR.

### Esempio con FreeRTOS

```c
#include "FreeRTOS.h"
#include "task.h"

void task_led(void *param) {
    TickType_t ultimo = xTaskGetTickCount();
    for (;;) {
        toggle_led();
        vTaskDelayUntil(&ultimo, pdMS_TO_TICKS(500)); /* periodo esatto */
    }
}

void task_controllo(void *param) {
    for (;;) {
        esegui_pid();
        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

int main(void) {
    hw_init();
    xTaskCreate(task_led,       "LED",  128, NULL, 1, NULL);
    xTaskCreate(task_controllo, "PID",  256, NULL, 3, NULL);
    vTaskStartScheduler();   /* non ritorna */
    for (;;);
}
```

> **Tip** – Per i task periodici usa `vTaskDelayUntil()` e non `vTaskDelay()`: il primo calcola il risveglio rispetto all'istante precedente e non accumula deriva, il secondo attende un intervallo relativo che si somma al tempo di esecuzione.

### Algoritmi di scheduling

- **Priorità fissa preemptive**: il modello standard degli RTOS commerciali.
- **Round-robin con time slicing**: task di pari priorità si alternano a ogni tick.
- **Rate Monotonic (RM)**: priorità fisse assegnate in base al periodo, più breve è il periodo più alta è la priorità. È ottimo tra gli algoritmi a priorità fissa.
- **Earliest Deadline First (EDF)**: priorità dinamica, esegue sempre il task con la scadenza più vicina. Può sfruttare la CPU fino al 100%, ma è più complesso da implementare e meno prevedibile in caso di sovraccarico.

Per n task periodici indipendenti, con scadenza uguale al periodo, Liu e Layland (1973) hanno dimostrato che Rate Monotonic rispetta tutte le scadenze se l'utilizzo della CPU soddisfa questa condizione sufficiente:

```latex
U = \sum_{i=1}^{n} \frac{C_i}{T_i} \le n\left(2^{1/n} - 1\right)
```

Dove Cᵢ è il tempo di esecuzione nel caso peggiore e Tᵢ il periodo. Il limite vale 0,828 per 2 task, 0,780 per 3 e tende a ln 2 ≈ 0,693 per n molto grande. Per EDF la condizione necessaria e sufficiente è U ≤ 1.

**Esempio**: tre task con (C, T) = (1, 4), (2, 8), (1, 10) ms danno U = 0,25 + 0,25 + 0,10 = 0,60 ≤ 0,780: il sistema è schedulabile con RM.

**Costi dell'RTOS**: memoria per stack e strutture di controllo (ogni task ha il suo stack, tipicamente da qualche centinaio di byte a pochi KB), overhead dei context switch e nuovi problemi di sincronizzazione, trattati nella prossima sezione.

## 6. Sincronizzazione e comunicazione tra task

Con la preemption un task può essere interrotto in qualunque punto, anche a metà di un aggiornamento di una struttura dati condivisa. Servono quindi primitive che regolino l'accesso alle risorse e lo scambio di dati.

| Primitiva | A cosa serve | Esempio d'uso |
| --- | --- | --- |
| Mutex | Mutua esclusione su una risorsa, con proprietario e priority inheritance | Accesso a bus I²C, SPI, UART condivisi |
| Semaforo binario | Segnalazione di un evento (da ISR o da un altro task) | La ISR dell'ADC sveglia il task di elaborazione |
| Semaforo contatore | Conta eventi o risorse disponibili | Pool di 4 buffer DMA |
| Coda (queue) | Scambio di messaggi per copia, con blocco su coda piena o vuota | Comandi dal task seriale al task motore |
| Event group / flag | Attesa di una combinazione di eventi (AND/OR) | Avvio quando Wi-Fi e sensore sono pronti |
| Task notification | Segnalazione diretta e leggera verso un singolo task | Alternativa veloce al semaforo binario in FreeRTOS |

### Dalla ISR al task: deferred interrupt processing

La ISR fa il minimo indispensabile e sveglia un task che esegue il lavoro vero. In FreeRTOS dalle ISR si usano solo le funzioni con suffisso `FromISR`:

```c
QueueHandle_t coda_rx;

void USART2_IRQHandler(void) {
    BaseType_t sveglia = pdFALSE;
    uint8_t c = USART2->DR;
    xQueueSendFromISR(coda_rx, &c, &sveglia);
    portYIELD_FROM_ISR(sveglia);  /* context switch immediato se serve */
}

void task_protocollo(void *p) {
    uint8_t c;
    for (;;) {
        if (xQueueReceive(coda_rx, &c, portMAX_DELAY) == pdPASS)
            analizza_carattere(c);
    }
}
```

### Mutex e risorse condivise

```c
SemaphoreHandle_t mtx_i2c = xSemaphoreCreateMutex();

void leggi_temperatura(void) {
    if (xSemaphoreTake(mtx_i2c, pdMS_TO_TICKS(50)) == pdTRUE) {
        i2c_read(ADDR_SENSORE, buf, 2);
        xSemaphoreGive(mtx_i2c);
    } else {
        segnala_timeout();   /* mai attendere all'infinito senza motivo */
    }
}
```

### Priority inversion

È il problema classico dei sistemi a priorità. Un task a bassa priorità L detiene un mutex; il task ad alta priorità H si blocca in attesa dello stesso mutex; nel frattempo un task a media priorità M, che non usa la risorsa, prende la CPU e ritarda L. Risultato: H attende per un tempo non limitato a causa di M. Il caso più noto è il reset ripetuto del rover Mars Pathfinder nel 1997, risolto abilitando da remoto la priority inheritance nel VxWorks di bordo.

Le soluzioni sono due:

- **Priority inheritance**: L eredita temporaneamente la priorità di H finché tiene il mutex. È implementata dai mutex di FreeRTOS (non dai semafori).
- **Priority ceiling**: il mutex ha una priorità tetto pari alla massima dei task che lo usano; chi lo acquisisce sale subito a quel livello. Previene anche alcuni deadlock.

### Deadlock

Si ha deadlock quando due task attendono ciascuno una risorsa tenuta dall'altro. Le contromisure pratiche:

1. Acquisire i mutex sempre nello **stesso ordine** globale.
2. Usare **timeout** sulle acquisizioni e gestire il fallimento.
3. Tenere i mutex per il tempo più breve possibile e non chiamare mai funzioni bloccanti mentre li si detiene.
4. Preferire un **task gatekeeper**: un unico task possiede la risorsa e gli altri gli inviano richieste tramite una coda. Il mutex sparisce.

> **Best practice** – Mai usare un mutex dentro una ISR: una ISR non può bloccarsi. Dalle ISR si segnala con semafori, code o notifiche nelle versioni `FromISR`.

## 7. Tecniche avanzate: lock-free, DMA e multicore

### Operazioni atomiche

Le istruzioni atomiche permettono di aggiornare una variabile condivisa senza disabilitare gli interrupt. Sui Cortex-M3/M4/M7 la coppia `LDREX`/`STREX` implementa il meccanismo *load-linked/store-conditional*; in C11 lo si usa in modo portabile con `<stdatomic.h>`:

```c
#include <stdatomic.h>

atomic_uint contatore_eventi = 0;

void EXTI0_IRQHandler(void) {
    atomic_fetch_add_explicit(&contatore_eventi, 1, memory_order_relaxed);
}
```

> **Attenzione** – Il Cortex-M0/M0+ non ha `LDREX`/`STREX`: su questi core le operazioni atomiche read-modify-write vengono implementate dal compilatore disabilitando gli interrupt, oppure non sono disponibili affatto.

### Ring buffer lock-free (singolo produttore, singolo consumatore)

È la struttura più usata per passare dati da una ISR al codice principale. Se c'è un solo scrittore (la ISR modifica solo `testa`) e un solo lettore (il main modifica solo `coda`), non servono né lock né sezioni critiche:

```c
#define DIM 64   /* potenza di 2: il modulo diventa un AND */

static uint8_t buf[DIM];
static volatile uint16_t testa = 0;   /* scritta solo dal produttore */
static volatile uint16_t coda  = 0;   /* scritta solo dal consumatore */

bool rb_put(uint8_t b) {              /* chiamata dalla ISR */
    uint16_t succ = (testa + 1) & (DIM - 1);
    if (succ == coda) return false;   /* pieno: un posto resta sempre vuoto */
    buf[testa] = b;
    testa = succ;                     /* pubblica il dato DOPO averlo scritto */
    return true;
}

bool rb_get(uint8_t *b) {             /* chiamata dal main */
    if (coda == testa) return false;  /* vuoto */
    *b = buf[coda];
    coda = (coda + 1) & (DIM - 1);
    return true;
}
```

Le condizioni di correttezza sono: gli indici devono essere letti e scritti in modo atomico (un `uint16_t` su un MCU a 8 bit non lo è: in quel caso usa `uint8_t`), e l'ordine delle scritture va rispettato. Su core con cache o esecuzione fuori ordine (Cortex-M7, multicore) servono anche le barriere di memoria (`__DMB()` o `atomic_thread_fence`).

### DMA: parallelismo hardware

Il controller DMA trasferisce dati tra periferiche e memoria mentre la CPU fa altro. È un vero parallelismo, anche su un MCU single-core. La tecnica tipica è il **double buffering** (o *ping-pong*): il DMA riempie una metà del buffer mentre la CPU elabora l'altra; gli interrupt di *half-transfer* e *transfer-complete* segnalano quale metà è pronta.

> **Attenzione** – Su MCU con data cache (Cortex-M7) il DMA scrive in RAM senza passare dalla cache: prima di leggere il buffer va invalidata la cache (`SCB_InvalidateDCache_by_Addr`), oppure il buffer va posto in una regione non cacheable configurata tramite MPU.

### Sistemi multicore

Molti MCU recenti hanno più core: ESP32 (due core Xtensa o RISC-V), RP2040 e RP2350 (due core), STM32H7 dual-core (M7 + M4). Due modelli:

- **SMP** (*Symmetric Multiprocessing*): un solo RTOS distribuisce i task su tutti i core, come FreeRTOS nella versione ESP-IDF. Si usano gli spinlock per le sezioni critiche, perché disabilitare gli interrupt su un core non ferma l'altro.
- **AMP** (*Asymmetric Multiprocessing*): ogni core esegue un proprio firmware, magari diverso (bare-metal su uno, RTOS sull'altro). La comunicazione passa per memoria condivisa, mailbox hardware, FIFO intercore o framework come OpenAMP/RPMsg.

> **Tip** – Nei sistemi AMP assegna a ogni core un ruolo chiaro, per esempio controllo real-time su un core e comunicazione/interfaccia utente sull'altro. Riduci al minimo i dati condivisi e passa messaggi anziché condividere strutture complesse.

## 8. Confronto e criteri di scelta

| Tecnica | Determinismo | Latenza di risposta | Memoria (RAM) | Complessità | Quando usarla |
| --- | --- | --- | --- | --- | --- |
| Super-loop | Basso | Somma di tutti i task | Minima | Molto bassa | Pochi task semplici, prototipi |
| Super-loop + ISR | Medio | ISR immediata, elaborazione differita | Minima | Bassa | La maggior parte dei piccoli firmware |
| FSM cooperative / protothreads | Medio | Il passo più lungo tra i task | Bassa | Media | Protocolli, interfacce utente, MCU con pochi KB |
| Time-triggered | Molto alto | Fissa, nota a priori | Bassa | Media | Sistemi safety-critical, controllo periodico |
| RTOS preemptive | Alto (se analizzato) | Dipende dalla priorità | Uno stack per task | Alta | Molti task eterogenei, stack di rete, USB, file system |
| Multicore SMP/AMP | Variabile | Dipende dall'architettura | Alta | Molto alta | Carichi elevati, separazione real-time / connettività |

### Best practice

1. **Parti dal modello più semplice** che rispetta i requisiti: ogni livello in più porta overhead e nuove classi di bug.
2. **Riduci lo stato condiviso**: preferisci il passaggio di messaggi (code) alla condivisione di variabili protette da mutex.
3. **ISR brevi, lavoro nei task**: il pattern *deferred processing* vale in ogni architettura.
4. **Assegna le priorità con criterio**: in un RTOS usa Rate Monotonic come punto di partenza e documenta il motivo di ogni priorità.
5. **Mai attese infinite senza motivo**: usa timeout su semafori, code e mutex, e gestisci l'errore.
6. **Watchdog**: ogni task critico deve "dare segni di vita"; un task supervisore aggiorna il watchdog hardware solo se tutti hanno risposto.
7. **Evita l'allocazione dinamica** dopo l'avvio: crea task, code e semafori in fase di inizializzazione (in FreeRTOS anche staticamente, con `xTaskCreateStatic`).

### Tip and tricks

- **Dimensionamento degli stack**: in FreeRTOS `uxTaskGetStackHighWaterMark()` restituisce il minimo spazio libero mai raggiunto dallo stack di un task. Fai girare il sistema nei casi peggiori e lascia un margine del 20-30%.
- **Rilevamento overflow**: abilita `configCHECK_FOR_STACK_OVERFLOW` e implementa `vApplicationStackOverflowHook()`.
- **Tracciamento**: strumenti come Percepio Tracealyzer, SEGGER SystemView o il plugin RTOS del debugger mostrano su una linea temporale context switch, ISR e uso della CPU. Rivelano in pochi minuti problemi che richiederebbero giorni di debug.
- **Pin di debug**: un GPIO per task, alzato quando il task è in esecuzione, visualizzato con un analizzatore logico economico, è il profiler più semplice e affidabile.
- **Idle task e risparmio energetico**: usa l'idle hook o la modalità *tickless idle* per mettere in sleep l'MCU quando nessun task è pronto.
- **Analisi statica**: le regole MISRA C e strumenti come cppcheck segnalano variabili condivise non protette e funzioni non rientranti.

## 9. Esercizi proposti

1. **Dal blocco al non blocco** – Riscrivi uno sketch per l’ESP32 che fa lampeggiare due LED (GPIO 25 e 26) a 1 Hz e 3 Hz usando `delay()`, trasformandolo in un super-loop non bloccante basato su `millis()`. Verifica che il comportamento resti corretto anche simulando l'overflow del contatore.
2. **Bug di atomicità** – Sull’ESP32 la ISR di un timer incrementa un `volatile uint64_t contatore` 10.000 volte al secondo e il `loop()` lo stampa. Spiega perché, di rado, compaiono valori errati (suggerimento: quante istruzioni servono per leggere 64 bit su una CPU a 32 bit?) e correggi il codice con una sezione critica (`portENTER_CRITICAL()`).
3. **FSM di un semaforo stradale** – Progetta la macchina a stati di un semaforo con chiamata pedonale (pulsante con antirimbalzo). Disegna il diagramma degli stati e implementalo come task cooperativo senza attese bloccanti.
4. **Scheduler time-triggered** – Completa lo scheduler della sezione 4 aggiungendo il rilevamento di overrun e un task che misura con un GPIO la durata di ogni tick. Calcola major cycle e carico della CPU per tre task con periodi di 10, 25 e 50 ms.
5. **Analisi di schedulabilità** – Quattro task hanno (C, T) = (2, 10), (3, 15), (5, 30), (4, 40) ms. Calcola l'utilizzo U, confrontalo con il limite di Liu e Layland e stabilisci se il sistema è schedulabile con RM e con EDF.
6. **Produttore e consumatore con FreeRTOS** – Un task legge un sensore ogni 100 ms e invia le misure in una coda; un secondo task calcola la media mobile su 10 campioni e la invia sulla seriale. Aggiungi un mutex per proteggere la UART condivisa con un terzo task di log.
7. **Priority inversion in laboratorio** – Crea tre task (alta, media, bassa priorità) e riproduci la priority inversion usando un semaforo binario come lock. Misura il ritardo del task ad alta priorità, poi sostituisci il semaforo con un mutex e confronta i risultati.
8. **Ring buffer per la UART** – Implementa la ricezione seriale con un ring buffer lock-free alimentato dalla ISR. Scrivi un test che invia blocchi di 1 KB a 115.200 baud e verifica che nessun byte vada perso; individua la dimensione minima del buffer.

## 10. Domande di autovalutazione

**1. Su un microcontrollore single-core, la concorrenza consiste nel:**

- A) eseguire più istruzioni nello stesso ciclo di clock
- B) alternare l'esecuzione di più attività in modo che progrediscano nello stesso intervallo di tempo
- C) distribuire i task su più core fisici
- D) eseguire i task uno dopo l'altro solo al termine del precedente

**2. Qual è il principale difetto di un super-loop con chiamate a `delay()`?**

- A) Occupa troppa memoria flash
- B) Non permette l'uso degli interrupt
- C) Un'attesa blocca tutte le altre attività del ciclo
- D) Richiede un RTOS per funzionare

**3. Perché una variabile condivisa tra ISR e `main()` va dichiarata `volatile`?**

- A) Per renderne atomico l'accesso
- B) Per impedire al compilatore di ottimizzarne gli accessi, come tenerla in un registro
- C) Per allocarla in una zona di RAM protetta
- D) Per disabilitare gli interrupt durante l'accesso

**4. Quale di queste operazioni è corretto eseguire in una ISR?**

- A) Chiamare `printf()` per il debug
- B) Attendere con un ciclo che un altro dato arrivi
- C) Salvare il dato in un buffer e impostare un flag
- D) Acquisire un mutex con timeout infinito

**5. Nel multitasking cooperativo:**

- A) lo scheduler interrompe i task allo scadere del time slice
- B) ogni task cede volontariamente il controllo, e uno che non lo fa blocca gli altri
- C) ogni task ha uno stack separato gestito dall'hardware
- D) le priorità sono assegnate dinamicamente in base alle scadenze

**6. Qual è la caratteristica principale di uno scheduler time-triggered?**

- A) Reagisce immediatamente a qualunque interrupt esterno
- B) Assegna priorità dinamiche ai task
- C) Avvia i task secondo una tabella e un tick periodico, con comportamento deterministico
- D) Richiede almeno due core

**7. Con lo scheduling Rate Monotonic, la priorità più alta va al task:**

- A) con il tempo di esecuzione più lungo
- B) con il periodo più breve
- C) con la scadenza assoluta più vicina in quel momento
- D) creato per primo

**8. Tre task periodici hanno utilizzo complessivo U = 0,85. Cosa si può dire?**

- A) Sono sicuramente schedulabili con RM
- B) Non sono schedulabili con nessun algoritmo
- C) Sono schedulabili con EDF; con RM il test di Liu e Layland non basta e serve un'analisi più precisa
- D) Sono schedulabili solo con round-robin

**9. Che cos'è la priority inversion?**

- A) Un task ad alta priorità attende una risorsa tenuta da uno a bassa priorità, che a sua volta viene ritardato da un task a priorità media
- B) Lo scheduler esegue i task in ordine inverso di priorità
- C) Due task si bloccano a vicenda in attesa di due risorse
- D) Una ISR a bassa priorità interrompe una ad alta priorità

**10. Un ring buffer lock-free tra ISR e main funziona senza sezioni critiche se:**

- A) entrambi possono modificare sia l'indice di testa sia quello di coda
- B) la dimensione del buffer è un numero primo
- C) c'è un solo produttore e un solo consumatore, ognuno scrive solo il proprio indice e gli accessi agli indici sono atomici
- D) il buffer è allocato dinamicamente con `malloc()`

## Soluzioni delle domande di autovalutazione

1. **B)** alternare l'esecuzione di più attività in modo che progrediscano nello stesso intervallo di tempo. Con un solo core l'esecuzione è interleaved; il parallelismo vero richiede più core o periferiche autonome.
2. **C)** Un'attesa blocca tutte le altre attività del ciclo. Il tempo di risposta di ogni attività include tutte le attese delle altre.
3. **B)** Per impedire al compilatore di ottimizzarne gli accessi, come tenerla in un registro. `volatile` non rende atomico l'accesso.
4. **C)** Salvare il dato in un buffer e impostare un flag. La ISR deve essere breve e non bloccante; l'elaborazione si fa fuori.
5. **B)** ogni task cede volontariamente il controllo, e uno che non lo fa blocca gli altri. Nessuno scheduler interrompe i task.
6. **C)** Avvia i task secondo una tabella e un tick periodico, con comportamento deterministico. Per questo è diffuso nei sistemi safety-critical.
7. **B)** con il periodo più breve. Scegliere il task con la scadenza più vicina è invece il criterio di EDF.
8. **C)** Sono schedulabili con EDF; con RM il test di Liu e Layland non basta e serve un'analisi più precisa. Per 3 task il limite RM è 0,780 < 0,85: il test sufficiente non è soddisfatto, ma il sistema potrebbe essere comunque schedulabile (si verifica con la Response Time Analysis). Con EDF basta U ≤ 1.
9. **A)** Un task ad alta priorità attende una risorsa tenuta da uno a bassa priorità, che a sua volta viene ritardato da un task a priorità media. Si risolve con priority inheritance o priority ceiling. La risposta C descrive un deadlock.
10. **C)** c'è un solo produttore e un solo consumatore, ognuno scrive solo il proprio indice e gli accessi agli indici sono atomici. Su core con cache o esecuzione fuori ordine servono anche barriere di memoria.

---

[← Progetto finale: centralina di monitoraggio ambientale con allarme](01-progetto-finale.md) · [Indice del modulo](README.md) · [Parte B: i processi →](../B.01-dal_programma_al_processo/README.md)
