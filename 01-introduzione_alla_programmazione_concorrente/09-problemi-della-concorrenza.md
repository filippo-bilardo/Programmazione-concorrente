# Capitolo 9 – I problemi della concorrenza: race condition, deadlock, inversione di priorità, starvation

> [← Comunicazione e sincronizzazione tra task: code, semafori, mutex](08-comunicazione-sincronizzazione.md) · [Indice](README.md) · [Parallelismo reale: sistemi multicore, DMA e periferiche hardware →](10-parallelismo-reale.md)

## Obiettivi

- Riconoscere e spiegare i difetti tipici dei sistemi concorrenti: race condition, deadlock, inversione di priorità, starvation e livelock.
- Capire che cos’è un’operazione **atomica** e come la garantiscono l’hardware e il linguaggio.
- Applicare le contromisure corrette e risolvere i problemi classici di sincronizzazione (produttore–consumatore, lettori–scrittori, filosofi, barbiere).
- Leggere i sintomi di un bug concorrente.

I bug di concorrenza sono i più insidiosi perché:

- **non sono deterministici**: la stessa prova a volte passa e a volte fallisce;
- **sono difficili da riprodurre**: compaiono di rado, magari dopo ore di funzionamento;
- **dipendono dai tempi**: carico della CPU, durata delle ISR, priorità, velocità delle periferiche;
- **scompaiono quando li cerchi**: una `Serial.print()` o un breakpoint cambiano la temporizzazione e il bug sparisce (per questo si chiamano *heisenbug*).

In questo capitolo i problemi, introdotti a grandi linee nel [paragrafo 1.6](01-introduzione-alla-concorrenza.md#16-i-problemi-di-sincronizzazione-cenni), sono studiati nel firmware, con gli interrupt e con i task di FreeRTOS. Gli stessi concetti valgono per processi e thread su Linux, dove saranno ripresi nei moduli successivi.

## 9.1 Race condition (corsa critica)

Si ha una race condition quando il risultato dipende dall’ordine in cui avvengono gli accessi a un dato condiviso: le attività “fanno a gara” e il risultato cambia a seconda di chi arriva prima.

```cpp
volatile int contatore = 0;

void taskA(void *p) { for (;;) { contatore++; vTaskDelay(1); } }
void taskB(void *p) { for (;;) { contatore++; vTaskDelay(1); } }
```

Un’operazione apparentemente banale come `contatore++` non è **atomica**: la CPU la esegue in tre passi distinti.

```
LOAD  R1, [contatore]   ; 1) legge il valore dalla memoria in un registro
ADD   R1, 1             ; 2) lo incrementa nel registro
STORE [contatore], R1   ; 3) lo riscrive in memoria
```

Tra il passo 1 e il passo 3 il kernel (o un’ISR) può togliere la CPU al task. Su un AVR a 8 bit è anche peggio: un `int` è di 16 bit e ogni passo richiede due istruzioni.

| Passo | Task A | Task B | contatore in memoria |
| --- | --- | --- | --- |
| 1 | legge 10 |  | 10 |
| 2 |  | legge 10 | 10 |
| 3 | calcola 11, scrive 11 |  | 11 |
| 4 |  | calcola 11, scrive 11 | **11** (doveva essere 12) |

Un incremento è andato perso. **`volatile` non rende un’operazione atomica**: dice solo al compilatore di non ottimizzare gli accessi.

### Controlla e poi agisci (*check-then-act*)

Un’altra forma molto comune di race condition: si controlla una condizione e si agisce di conseguenza, ma tra il controllo e l’azione la condizione può cambiare.

```cpp
volatile int postiLiberi = 1;          // parcheggio con due ingressi, un task per ingresso

void taskIngresso(void *p) {
  for (;;) {
    if (autoInArrivo() && postiLiberi > 0) {   // 1) controlla
      // <-- qui può avvenire un cambio di contesto
      postiLiberi--;                           // 2) agisce
      apriSbarra();
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}
```

Se le due auto arrivano insieme, entrambi i task vedono `postiLiberi == 1`, entrambi aprono la sbarra e il contatore finisce a −1. Il controllo e l’azione devono stare nella **stessa sezione critica**.

### Contromisure

Dalla più leggera alla più generale:

```cpp
// 1) Operazione atomica (C++11): per contatori e flag
#include <atomic>
std::atomic<int> contatore{0};
contatore++;                                 // sicura

// 2) Sezione critica breve (su ESP32 serve lo spinlock)
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
portENTER_CRITICAL(&mux);
contatoreNormale++;
portEXIT_CRITICAL(&mux);

// 3) Mutex, se la sezione critica è più lunga o può bloccarsi
xSemaphoreTake(mutex, portMAX_DELAY);
if (postiLiberi > 0) { postiLiberi--; apriSbarra(); }   // controllo + azione insieme
xSemaphoreGive(mutex);
```

La soluzione migliore è spesso **non condividere**: ogni dato ha un solo proprietario e gli altri gli inviano messaggi.

## 9.2 Atomicità

Un’operazione è **atomica** (dal greco *átomos*, indivisibile) se, vista dalle altre attività, avviene **tutta insieme o per niente**: nessuno può osservarne uno stato intermedio.

Esempio su microcontrollore: un’ISR del RTC aggiorna ogni secondo una struttura `{ore, minuti, secondi}`. Un task che la legge campo per campo mentre l’orario passa da 12:59:59 a 13:00:00 può leggere **12:00:00** (ore lette prima dell’aggiornamento, minuti e secondi dopo) oppure **13:59:59** (ore lette dopo, il resto prima). Ogni campo è corretto, ma l’insieme è un orario mai esistito. La lettura della struttura va resa atomica, ad esempio con una sezione critica.

Le tre proprietà di un’operazione atomica:

- **tutto o niente**: o si completa, o è come se non fosse mai iniziata;
- **indivisibilità**: nessuna altra attività può inserirsi a metà;
- **nessuno stato intermedio visibile**: chi legge vede il “prima” oppure il “dopo”.

### A quale livello si ottiene

| Livello | Come | Esempi |
| --- | --- | --- |
| Singola lettura o scrittura | L’hardware trasferisce in un colpo solo un dato della larghezza nativa | Un byte su AVR; una parola a 32 bit allineata su ESP32 e Cortex-M |
| Istruzioni atomiche speciali | Lettura, modifica e scrittura indivisibili | ARM Cortex-M `LDREX`/`STREX`; ESP32 (Xtensa) `S32C1I` |
| Sezione critica | Si impedisce agli altri di intervenire | `noInterrupts()` su core singolo, spinlock su multicore, mutex |
| Linguaggio e librerie | Tipi atomici che usano le istruzioni speciali | C++ `std::atomic`, C11 `_Atomic` |

### Le primitive hardware: TAS, FAA, CAS

Tutti i meccanismi di sincronizzazione (mutex, semafori, code) sono costruiti su poche istruzioni atomiche offerte dalla CPU:

- **Test-And-Set (TAS)**: scrive 1 e restituisce il valore precedente; basta per realizzare uno spinlock.
- **Fetch-And-Add (FAA)**: somma un valore e restituisce quello precedente; è il `contatore++` atomico.
- **Compare-And-Swap (CAS)**: scrive un nuovo valore *solo se* quello attuale è quello atteso.
- **Load-Linked / Store-Conditional (LL/SC)**: la coppia usata da ARM (`LDREX`/`STREX`) per ottenere lo stesso effetto di CAS.

```cpp
// Significato di CAS: l'hardware esegue questo blocco come un'unica operazione indivisibile
bool compareAndSwap(int *p, int atteso, int nuovo) {
  if (*p == atteso) { *p = nuovo; return true; }
  return false;
}

// Incremento lock-free con CAS: se nel frattempo qualcuno ha cambiato il valore, si riprova
std::atomic<int> contatore{0};

void incrementa() {
  int vecchio = contatore.load();
  while (!contatore.compare_exchange_weak(vecchio, vecchio + 1)) {
    // fallito: 'vecchio' ora contiene il valore aggiornato, si ritenta
  }
}
```

Le strutture dati costruite così si dicono **lock-free**: nessun task resta bloccato in attesa di un lock.

> ⚠️ Sull’Arduino Uno (AVR) la libreria standard non offre `<atomic>`. Per leggere o scrivere in modo atomico una variabile a 16 o 32 bit condivisa con un’ISR si usa una sezione critica: `noInterrupts()` / `interrupts()` (capitolo 5) oppure la macro `ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { ... }` di `<util/atomic.h>`.

## 9.3 Deadlock (stallo)

Due o più task si bloccano per sempre perché ciascuno attende una risorsa trattenuta da un altro. A differenza di un rallentamento, un deadlock **non si risolve da solo**: le risorse coinvolte restano bloccate e il blocco può propagarsi agli altri task che le chiedono.

```cpp
void taskA(void *p) {
  for (;;) {
    xSemaphoreTake(mutexI2C, portMAX_DELAY);
    xSemaphoreTake(mutexSPI, portMAX_DELAY);   // A: prima I2C poi SPI
    /* ... */
    xSemaphoreGive(mutexSPI); xSemaphoreGive(mutexI2C);
  }
}
void taskB(void *p) {
  for (;;) {
    xSemaphoreTake(mutexSPI, portMAX_DELAY);
    xSemaphoreTake(mutexI2C, portMAX_DELAY);   // B: prima SPI poi I2C -> RISCHIO!
    /* ... */
    xSemaphoreGive(mutexI2C); xSemaphoreGive(mutexSPI);
  }
}
```

Se A prende I2C e B prende SPI, ciascuno attende l’altro per sempre: sistema bloccato, senza errori in console.

```
Task A: [possiede I2C] ──attende──▶ SPI
Task B: [possiede SPI] ──attende──▶ I2C
                 ▲                    │
                 └──── ciclo chiuso ──┘
```

### Le quattro condizioni di Coffman

Coffman e colleghi (1971) hanno mostrato che un deadlock è possibile **solo se valgono tutte e quattro** le condizioni seguenti. Basta eliminarne **una** per renderlo impossibile.

| Condizione | Significato | Come eliminarla |
| --- | --- | --- |
| **Mutua esclusione** | La risorsa è usabile da un solo task alla volta | Usare risorse condivisibili (dati in sola lettura) o affidare la risorsa a un task *gatekeeper* |
| **Possesso e attesa** (*hold and wait*) | Un task trattiene risorse mentre ne attende altre | Prendere tutte le risorse insieme (un solo mutex per le risorse correlate) |
| **Nessun rilascio forzato** (*no preemption*) | Le risorse non si possono togliere a chi le possiede | Timeout: chi non ottiene la seconda risorsa rilascia la prima e riprova |
| **Attesa circolare** | Esiste una catena chiusa di task in attesa l’uno dell’altro | **Ordine globale dei lock**: tutti prendono i mutex nello stesso ordine |

Il rilascio forzato non si può imporre dall’esterno perché lascerebbe i dati a metà di un aggiornamento: per questo è il task stesso a rinunciare, con un timeout.

```cpp
void usaI2CeSPI() {
  for (;;) {
    if (xSemaphoreTake(mutexI2C, pdMS_TO_TICKS(10)) == pdTRUE) {
      if (xSemaphoreTake(mutexSPI, pdMS_TO_TICKS(10)) == pdTRUE) {
        /* ... lavoro con entrambe le risorse ... */
        xSemaphoreGive(mutexSPI);
        xSemaphoreGive(mutexI2C);
        return;
      }
      xSemaphoreGive(mutexI2C);        // non trattengo I2C mentre aspetto SPI
    }
    vTaskDelay(pdMS_TO_TICKS(random(1, 20)));   // attesa casuale prima di riprovare (par. 9.5)
  }
}
```

Altre regole utili:

- **Un solo mutex** per più risorse sempre usate insieme, oppure un task *gatekeeper* per ciascuna.
- Non chiamare funzioni sconosciute (callback, librerie) mentre si possiede un lock: potrebbero prenderne altri.
- Rilevamento: il **watchdog** con supervisore (capitolo 11) riporta in vita il sistema e, se la causa del riavvio viene registrata, indica quale task si era bloccato.

Un esempio didattico classico è la **cena dei filosofi**, che vedremo nel paragrafo 9.6.

## 9.4 Inversione di priorità

Tre task: **H** (alta priorità), **M** (media), **L** (bassa). L prende un mutex. H diventa pronto, prelazione su L, poi tenta di prendere lo stesso mutex e si blocca. Ora M, che non usa il mutex, diventa pronto e prelaziona L: L non può finire e rilasciare il mutex, quindi **H attende M**, pur avendo priorità maggiore.

| Istante | Evento | Chi gira |
| --- | --- | --- |
| t0 | L prende il mutex | L |
| t1 | H diventa pronto, tenta il mutex, si blocca | L |
| t2 | M diventa pronto | **M** (prelaziona L) |
| t3 | M termina | L |
| t4 | L rilascia il mutex | H |

```
H:        ──[bloccato sul mutex]──────────────────────[esegue]
M:                 ████████████████████
L:  [mutex]███                         ████[rilascia]
    t0   t1  t2                     t3      t4
              └── H aspetta M: priorità rovesciata ──┘
```

Bisogna distinguere due casi:

- **inversione limitata** (*bounded*): H attende al massimo la durata della sezione critica di L. È inevitabile quando si condivide una risorsa, ma prevedibile;
- **inversione illimitata** (*unbounded*): tra L e H si inseriscono uno o più task a priorità media e l’attesa di H non ha più un limite noto. È questa che va evitata.

Il caso più celebre è quello della sonda **Mars Pathfinder** (1997). Un task a bassa priorità che raccoglieva i dati meteorologici possedeva un mutex sul bus di comunicazione; il task di gestione del bus, ad alta priorità, lo attendeva; nel frattempo un task di comunicazione a media priorità occupava la CPU. Il watchdog rilevava che il task ad alta priorità non completava il suo ciclo e **resettava il sistema**. Il problema fu risolto da Terra abilitando sul mutex l’ereditarietà di priorità con un aggiornamento software.

Contromisure:

- **Priority inheritance** (ereditarietà): mentre L detiene il mutex, eredita la priorità del task più prioritario in attesa (H), così M non può prelazionarlo. I **mutex di FreeRTOS la implementano**; i semafori binari no.
- **Priority ceiling**: il mutex ha una priorità “soffitto” pari a quella del task più prioritario che lo usa; chi lo prende sale subito a quella priorità.
- Sezioni critiche brevissime e poche risorse condivise tra task di priorità molto diverse.

## 9.5 Starvation e livelock

### Starvation (inedia)

Un task non ottiene mai, o per un tempo indefinitamente lungo, la CPU o una risorsa, perché altri task la occupano sempre. Il sistema continua a funzionare, ma qualcuno è escluso. Cause tipiche:

- **priorità fisse** con task prioritari che non si bloccano mai: quelli a priorità minore non girano;
- **contesa su un lock** in cui alcuni task, più veloci o più fortunati, riprendono il lock prima degli altri;
- **lettori–scrittori** con precedenza ai lettori: se arrivano sempre nuovi lettori, lo scrittore attende per sempre (paragrafo 9.6).

Contromisure: i task ad alta priorità devono **bloccarsi** su eventi; si può usare l’**aging**, cioè innalzare gradualmente la priorità di chi attende da molto; si preferiscono politiche eque (in FreeRTOS i task in attesa su una coda o un semaforo vengono serviti in ordine di priorità e, a pari priorità, in ordine di arrivo).

### Livelock

I task non sono bloccati, anzi sono attivissimi, ma ripetono all’infinito azioni che si annullano a vicenda, senza fare progressi. È come due persone che si incontrano in un corridoio stretto e si spostano per cortesia sempre dalla stessa parte nello stesso momento.

```
t0:  A →   ← B      si trovano di fronte
t1:  A ↑   ↑ B      entrambi si spostano a sinistra… di nuovo di fronte
t2:  A ↓   ↓ B      entrambi si spostano a destra… di nuovo di fronte
...  all'infinito
```

Succede, ad esempio, quando due task che usano la strategia del timeout (paragrafo 9.3) rilasciano e ritentano **dopo lo stesso tempo**: si ripresentano sempre insieme. Soluzione: tempi di ritentativo **casuali** (*random back-off*), come il `random(1, 20)` dell’esempio precedente.

### Deadlock, starvation e livelock a confronto

| | Deadlock | Starvation | Livelock |
| --- | --- | --- | --- |
| Stato dei task coinvolti | Blocked, per sempre | Pronti o in attesa, ma mai scelti | Running: cambiano stato di continuo |
| Il sistema | Fermo (almeno la parte coinvolta) | Funziona, ma qualcuno è escluso | Sembra attivo |
| Progressi | Nessuno | Gli altri sì, la vittima no | Nessuno |
| Uso della CPU | Basso | Alto (la usano gli altri) | Alto e sprecato |
| Causa tipica | Attesa circolare su risorse | Priorità o politiche non eque | Reazioni simmetriche agli stessi eventi |
| Rimedio | Ordine dei lock, timeout | Task prioritari che si bloccano, aging | Ritentativi con attesa casuale |
| Analogia | Incrocio bloccato | Fila in cui qualcuno passa sempre davanti | Due persone che si scansano dalla stessa parte |

## 9.6 I problemi classici di sincronizzazione

Sono piccoli “modelli” proposti da Dijkstra e altri negli anni Sessanta e Settanta. Ognuno rappresenta una famiglia di situazioni reali e serve a mettere alla prova gli strumenti di sincronizzazione.

| Problema | Situazione reale su MCU | Strumenti |
| --- | --- | --- |
| **Produttore–consumatore** | Sensore → elaborazione, ISR → task | Coda (capitolo 8) o due semafori contatori e un mutex |
| **Lettori–scrittori** | Configurazione letta da molti task e modificata raramente | Contatore dei lettori, mutex, semaforo |
| **Cena dei filosofi** | Task che hanno bisogno di due risorse insieme (I²C e SPI) | Ordine globale dei lock, “cameriere” |
| **Barbiere addormentato** | Task di servizio con una coda di richieste di lunghezza limitata | Semafori contatori, scarto delle richieste in eccesso |

> 📖 Gli stessi problemi, risolti con processi e thread su Linux, saranno ripresi nei moduli successivi del corso.

### Produttore–consumatore (buffer limitato)

Il produttore deve fermarsi quando il buffer è pieno, il consumatore quando è vuoto. Una coda FreeRTOS (paragrafo 8.2) risolve il problema da sola; ecco che cosa fa al suo interno, con due semafori contatori e un mutex:

```cpp
const int N = 5;
int buffer[N];
int in = 0, out = 0;
SemaphoreHandle_t postiLiberi, elementiPronti, mutexBuf;

// nel setup:
//   postiLiberi    = xSemaphoreCreateCounting(N, N);   // all'inizio N posti liberi
//   elementiPronti = xSemaphoreCreateCounting(N, 0);   // e nessun elemento
//   mutexBuf       = xSemaphoreCreateMutex();

void inserisci(int v) {                               // produttore
  xSemaphoreTake(postiLiberi, portMAX_DELAY);         // attende un posto libero
  xSemaphoreTake(mutexBuf, portMAX_DELAY);
  buffer[in] = v;  in = (in + 1) % N;
  xSemaphoreGive(mutexBuf);
  xSemaphoreGive(elementiPronti);                     // un elemento in più
}

int preleva() {                                       // consumatore
  xSemaphoreTake(elementiPronti, portMAX_DELAY);      // attende un elemento
  xSemaphoreTake(mutexBuf, portMAX_DELAY);
  int v = buffer[out];  out = (out + 1) % N;
  xSemaphoreGive(mutexBuf);
  xSemaphoreGive(postiLiberi);                        // un posto libero in più
  return v;
}
```

L’ordine conta: si attende il semaforo contatore **prima** di prendere il mutex. Al contrario, un produttore che prende il mutex e poi attende un posto libero bloccherebbe il consumatore, l’unico che può liberarlo: deadlock.

### Lettori–scrittori

Più lettori possono accedere insieme alla risorsa, perché non la modificano; uno scrittore deve averla in esclusiva.

```cpp
SemaphoreHandle_t mutexLettori;   // protegge il contatore 'lettori'
SemaphoreHandle_t risorsa;        // semaforo binario: accesso alla risorsa
int lettori = 0;

// nel setup: mutexLettori = xSemaphoreCreateMutex();
//            risorsa = xSemaphoreCreateBinary(); xSemaphoreGive(risorsa);  // nasce vuoto: lo rendo libero

void iniziaLettura() {
  xSemaphoreTake(mutexLettori, portMAX_DELAY);
  if (++lettori == 1) xSemaphoreTake(risorsa, portMAX_DELAY);   // il primo lettore blocca gli scrittori
  xSemaphoreGive(mutexLettori);
}

void fineLettura() {
  xSemaphoreTake(mutexLettori, portMAX_DELAY);
  if (--lettori == 0) xSemaphoreGive(risorsa);                  // l'ultimo lettore li sblocca
  xSemaphoreGive(mutexLettori);
}

void scrivi() {
  xSemaphoreTake(risorsa, portMAX_DELAY);
  /* ... modifica della risorsa ... */
  xSemaphoreGive(risorsa);
}
```

Due osservazioni:

- `risorsa` è un **semaforo binario**, non un mutex: viene preso dal primo lettore e rilasciato dall’ultimo, che può essere un task diverso. Un mutex invece deve essere rilasciato da chi lo ha preso (paragrafo 8.4).
- Questa soluzione dà la precedenza ai lettori: se ne arrivano sempre di nuovi, il contatore non torna mai a zero e lo scrittore va in **starvation**. Le soluzioni eque fanno passare un nuovo lettore solo se nessuno scrittore è in attesa.

### Cena dei filosofi

Cinque filosofi siedono a un tavolo rotondo; tra ogni coppia di filosofi c’è una forchetta. Ogni filosofo alterna pensiero e pasto, e per mangiare gli servono **entrambe** le forchette vicine.

```
            F0
       f0        f1
    F4              F1
       f4        f2
         F3  f3  F2

Il filosofo Fi usa le forchette fi (sinistra) e f(i+1) (destra)
```

Se tutti prendono nello stesso istante la forchetta di sinistra, ognuno attende quella di destra per sempre: valgono tutte e quattro le condizioni di Coffman. Tre soluzioni, ciascuna rompe una condizione diversa:

- **Ordine globale**: ogni filosofo prende prima la forchetta con il numero più basso. L’ultimo filosofo prende quindi le forchette in ordine inverso rispetto agli altri e il ciclo si spezza (attesa circolare).
- **Cameriere**: un semaforo contatore inizializzato a 4 lascia sedere al massimo quattro filosofi alla volta; almeno uno riesce sempre a mangiare.
- **Timeout**: chi non ottiene la seconda forchetta entro un tempo massimo posa la prima e riprova dopo un’attesa casuale (nessun rilascio forzato).

```cpp
SemaphoreHandle_t forchetta[5];                      // un mutex per forchetta

void filosofo(void *p) {
  int i = (int)(intptr_t)p;
  int sx = i, dx = (i + 1) % 5;
  int prima = min(sx, dx), seconda = max(sx, dx);    // ordine globale delle risorse
  for (;;) {
    pensa();
    xSemaphoreTake(forchetta[prima],   portMAX_DELAY);
    xSemaphoreTake(forchetta[seconda], portMAX_DELAY);
    mangia();
    xSemaphoreGive(forchetta[seconda]);
    xSemaphoreGive(forchetta[prima]);
  }
}
```

### Barbiere addormentato

Un barbiere ha una poltrona e una sala d’attesa con N sedie. Se non ci sono clienti, dorme. Un cliente che arriva sveglia il barbiere, se sta dormendo, oppure si siede in sala d’attesa; se le sedie sono tutte occupate, se ne va. Su un microcontrollore è un task di servizio (ad esempio l’invio di messaggi MQTT) che riceve richieste in una coda limitata e **scarta** quelle in eccesso invece di bloccare chi le produce.

```cpp
const int SEDIE = 3;
int inAttesa = 0;
SemaphoreHandle_t mutexSala;   // protegge inAttesa
SemaphoreHandle_t clienti;     // contatore: clienti in attesa (sveglia il barbiere)
SemaphoreHandle_t barbiere;    // contatore: barbiere pronto a servire un cliente

void taskBarbiere(void *p) {
  for (;;) {
    xSemaphoreTake(clienti, portMAX_DELAY);      // dorme finché non arriva un cliente
    xSemaphoreTake(mutexSala, portMAX_DELAY);
    inAttesa--;                                  // un cliente lascia la sala d'attesa
    xSemaphoreGive(mutexSala);
    xSemaphoreGive(barbiere);                    // e viene chiamato alla poltrona
    taglia();
  }
}

void arrivaCliente() {                           // chiamata dai task "cliente"
  xSemaphoreTake(mutexSala, portMAX_DELAY);
  if (inAttesa < SEDIE) {
    inAttesa++;
    xSemaphoreGive(clienti);                     // sveglia il barbiere, se dorme
    xSemaphoreGive(mutexSala);
    xSemaphoreTake(barbiere, portMAX_DELAY);     // attende il proprio turno
    riceviTaglio();
  } else {
    xSemaphoreGive(mutexSala);                   // sala piena: il cliente rinuncia
  }
}
```

Con una coda FreeRTOS lo stesso comportamento si ottiene con `xQueueSend(coda, &richiesta, 0)`: timeout zero, e se la coda è piena la richiesta viene scartata.

## 9.7 Altre insidie tipiche dei firmware concorrenti

- **Funzioni non rientranti** (`strtok`, `printf` in alcune librerie, `malloc` non thread-safe): usa le versioni `_r` o proteggi con un mutex.
- **Stack overflow**: causa comune di crash casuali; controlla con `uxTaskGetStackHighWaterMark()`.
- **API bloccanti in ISR**: usa solo le funzioni `...FromISR`.
- **Allocazione dinamica** in task a lungo termine: frammentazione della memoria e comportamento non deterministico; preferisci allocazione statica (`xTaskCreateStatic`).
- **Task che non cedono mai la CPU** (ciclo di polling in un task ad alta priorità).

## 9.8 Tecniche di prevenzione

Il modo più sicuro per evitare i problemi di questo capitolo è **non crearli**:

- **Non condividere lo stato**: ogni dato ha un solo proprietario; gli altri gli inviano richieste e ricevono risposte tramite code.
- **Dati immutabili**: tabelle `const` e configurazioni scritte nel `setup()`, prima di creare i task, si possono leggere da tutti senza lock.
- **Dati locali al task**: le variabili locali stanno nello stack del task e nessun altro le vede.
- **Strutture lock-free**: tipi atomici, buffer circolari con un solo produttore e un solo consumatore (gli *stream buffer* e *message buffer* di FreeRTOS).
- **Sezioni critiche minime**: dentro il lock solo l’aggiornamento dei dati, mai il lavoro lento.

  ```cpp
  // NO: il mutex resta preso per tutta la lettura lenta del sensore
  xSemaphoreTake(mutexDati, portMAX_DELAY);
  ultimoValore = leggiSensoreLento();          // 50 ms
  xSemaphoreGive(mutexDati);

  // SÌ: il lavoro lento fuori, dentro solo l'aggiornamento
  float v = leggiSensoreLento();
  xSemaphoreTake(mutexDati, portMAX_DELAY);
  ultimoValore = v;
  xSemaphoreGive(mutexDati);
  ```

- **Ordine dei lock documentato** nel codice, ad esempio con un commento in testa al file: `// Ordine dei lock: mutexI2C -> mutexSPI -> mutexSD`.
- **Timeout** su ogni attesa, con la gestione del fallimento.

## 9.9 Sintomi e diagnosi

| Sintomo | Causa probabile | Primo controllo |
| --- | --- | --- |
| Valori sporadicamente sbagliati | Race condition | Dati condivisi non protetti |
| Sistema “morto” ma senza errori | Deadlock | Ordine dei mutex, timeout |
| CPU al 100% ma nessun progresso | Livelock | Ritentativi sincronizzati, back-off |
| Task ad alta priorità in ritardo | Inversione di priorità | Mutex o semafori condivisi |
| Alcuni task non vengono mai eseguiti | Starvation | Task ad alta priorità senza blocco |
| Riavvii casuali, `Guru Meditation` | Stack overflow, accessi invalidi | High water mark degli stack |
| Il bug sparisce con i `print` | Problema di temporizzazione | Usa pin di debug e logic analyzer |

Gli strumenti di osservazione e di test sono descritti nel [capitolo 11](11-progettazione-test-debug.md).

## Best practice

- **Condividi il meno possibile**: ogni dato ha un proprietario.
- Regole scritte e rispettate: ordine dei lock, durata massima delle sezioni critiche.
- Mutex per i dati, non semafori binari (per via della priority inheritance).
- Timeout *sempre* finiti, con gestione dell’errore.
- Rivedi il codice in coppia alla ricerca di *chi accede a cosa e quando*.

## Tip & trick

- Aggiungi un **watchdog** hardware: se il sistema entra in deadlock, il reset lo riporta in vita (vedi capitolo 11).
- Ricrea il bug *accelerando* il tempo: riduci i periodi dei task di un fattore 10 per far emergere le race condition.
- Registra gli eventi su un buffer circolare con *timestamp* (tracing): è meno invasivo di `Serial.print`.
- Quando un problema sembra nuovo, chiediti a quale problema classico somiglia: la soluzione è probabilmente già nota.

## Esercizi

1. ★ Scrivi il programma del paragrafo 9.1 con due task, lascialo girare e confronta il valore finale con quello atteso. Poi correggilo con un mutex e con `std::atomic`.
2. ★ Realizza il parcheggio a due ingressi del paragrafo 9.1 (due pulsanti come sensori di arrivo, un LED per sbarra) e fai emergere l’errore riducendo i ritardi. Poi correggilo.
3. ★★ Riproduci il deadlock del paragrafo 9.3, osserva che il sistema si blocca e correggilo prima con un ordine globale dei lock, poi con i timeout.
4. ★★ Simula la **cena dei filosofi** con cinque task e cinque mutex (paragrafo 9.6): verifica il deadlock, poi confronta la soluzione con l’ordine globale, quella con timeout e quella con un cameriere (semaforo contatore con valore 4).
5. ★★ Implementa lettori–scrittori con tre task lettori e un task scrittore; misura quanto attende lo scrittore quando i lettori sono molto frequenti. Modifica la soluzione per dare la precedenza agli scrittori.
6. ★★★ Costruisci uno scenario di inversione di priorità con tre task e un semaforo binario, misura il ritardo di H, poi sostituisci il semaforo con un mutex e confronta.
7. ★★★ Implementa il barbiere addormentato con un task barbiere e un task che genera clienti a intervalli casuali; conta quanti clienti rinunciano al variare del numero di sedie.
8. ★★★ Su ESP32 fai incrementare un contatore un milione di volte da due task, uno per core, in quattro versioni: senza protezione, con mutex, con spinlock, con `std::atomic` e `compare_exchange_weak`. Confronta risultati e tempi.

## Quiz di autovalutazione 9

**9.1** Perché `contatore++` non è sicuro se eseguito da due task?

- A) Perché le variabili globali non possono essere modificate dai task
- B) Perché `volatile` blocca la scrittura
- C) Perché si compone di lettura, modifica e scrittura, e un cambio di contesto può avvenire tra una fase e l’altra
- D) Perché l’incremento richiede sempre un mutex nel compilatore

**9.2** Quale delle seguenti è una condizione necessaria perché si verifichi un deadlock?

- A) Un solo task in esecuzione
- B) Attesa circolare tra task che trattengono risorse
- C) Task con priorità uguali
- D) Uso esclusivo di code

**9.3** Quando si verifica un’inversione di priorità?

- A) Quando due task hanno la stessa priorità
- B) Quando la priorità di un task viene aumentata dal programmatore
- C) Quando un task termina prima del previsto
- D) Quando un task ad alta priorità è bloccato su una risorsa trattenuta da uno a bassa priorità, il quale a sua volta è ritardato da uno a priorità media

**9.4** Che cosa fa la priority inheritance?

- A) Il task che detiene il mutex eredita temporaneamente la priorità del task più prioritario in attesa
- B) Aumenta la priorità di tutti i task
- C) Impedisce a un task di prendere un mutex
- D) Cancella i task a bassa priorità

---

[← Comunicazione e sincronizzazione tra task: code, semafori, mutex](08-comunicazione-sincronizzazione.md) · [Indice](README.md) · [Parallelismo reale: sistemi multicore, DMA e periferiche hardware →](10-parallelismo-reale.md)
