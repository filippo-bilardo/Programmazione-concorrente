# Capitolo 8 – I problemi classici: race condition, deadlock, inversione di priorità, starvation

> [← Comunicazione e sincronizzazione tra task: code, semafori, mutex](07-comunicazione-sincronizzazione.md) · [Indice](README.md) · [Parallelismo reale: sistemi multicore, DMA e periferiche hardware →](09-parallelismo-reale.md)

## Obiettivi

- Riconoscere e spiegare i quattro difetti tipici dei sistemi concorrenti.
- Applicare le contromisure corrette.
- Leggere i sintomi di un bug concorrente.

> 📖 Gli stessi problemi, con esempi in Python, Java e C e con i problemi classici (produttore-consumatore, lettori-scrittori, barbiere addormentato), sono trattati in modo più ampio in [Problematiche della programmazione concorrente](T03-problematiche.md).

I bug di concorrenza sono i più insidiosi: dipendono dai **tempi**, compaiono di rado, scompaiono quando si aggiunge una `Serial.print()` per cercarli (i cosiddetti *heisenbug*).

## 8.1 Race condition (corsa critica)

Si ha una race condition quando il risultato dipende dall’ordine in cui avvengono gli accessi a un dato condiviso. Anche un’operazione apparentemente banale come `contatore++` non è **atomica**: si traduce in tre passi.

```cpp
volatile int contatore = 0;

void taskA(void *p) { for (;;) { contatore++; vTaskDelay(1); } }
void taskB(void *p) { for (;;) { contatore++; vTaskDelay(1); } }
```

| Passo | Task A | Task B | contatore in memoria |
| --- | --- | --- | --- |
| 1 | legge 10 |  | 10 |
| 2 |  | legge 10 | 10 |
| 3 | calcola 11, scrive 11 |  | 11 |
| 4 |  | calcola 11, scrive 11 | **11** (doveva essere 12) |

Un incremento è andato perso. **`volatile` non rende un’operazione atomica**: dice solo al compilatore di non ottimizzare gli accessi.

Contromisure, dalla più leggera alla più generale:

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
/* ... accesso al dato ... */
xSemaphoreGive(mutex);
```

La soluzione migliore è spesso **non condividere**: ogni dato ha un solo proprietario e gli altri gli inviano messaggi.

## 8.2 Deadlock (stallo)

Due o più task si bloccano per sempre perché ciascuno attende una risorsa trattenuta da un altro.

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

Le **quattro condizioni di Coffman** devono valere *tutte* perché ci sia deadlock:

1. **Mutua esclusione**: la risorsa è usabile da un solo task alla volta.
2. **Possesso e attesa** (*hold and wait*): un task trattiene risorse mentre ne attende altre.
3. **Assenza di rilascio forzato** (*no preemption*): le risorse non si possono togliere con la forza.
4. **Attesa circolare**: esiste una catena chiusa di task in attesa l’uno dell’altro.

Basta eliminarne una:

- **Ordine globale dei lock**: tutti i task prendono i mutex nello stesso ordine (prima I2C, poi SPI).
- **Timeout** su ogni `xSemaphoreTake()` con rilascio e nuovo tentativo in caso di fallimento.
- **Un solo mutex** per più risorse correlate, oppure un task *gatekeeper* per ciascuna.
- Non chiamare funzioni sconosciute mentre si possiede un lock.

Un esempio didattico classico è la **cena dei filosofi**: cinque filosofi, cinque forchette, ognuno ne serve due. Se tutti prendono prima la forchetta di sinistra, nessuno mangia mai.

## 8.3 Inversione di priorità

Tre task: **H** (alta priorità), **M** (media), **L** (bassa). L prende un mutex. H diventa pronto, prelazione su L, poi tenta di prendere lo stesso mutex e si blocca. Ora M, che non usa il mutex, diventa pronto e prelaziona L: L non può finire e rilasciare il mutex, quindi **H attende M**, pur avendo priorità maggiore.

| Istante | Evento | Chi gira |
| --- | --- | --- |
| t0 | L prende il mutex | L |
| t1 | H diventa pronto, tenta il mutex, si blocca | L |
| t2 | M diventa pronto | **M** (prelaziona L) |
| t3 | M termina | L |
| t4 | L rilascia il mutex | H |

Il caso più celebre è quello della sonda **Mars Pathfinder** (1997): resettazioni inattese del sistema furono ricondotte a un’inversione di priorità, risolta abilitando sul mutex il protocollo di ereditarietà di priorità.

Contromisure:

- **Priority inheritance** (ereditarietà): mentre L detiene il mutex, eredita la priorità del task più prioritario in attesa (H), così M non può prelazionarlo. I **mutex di FreeRTOS la implementano**; i semafori binari no.
- **Priority ceiling**: il mutex ha una priorità “soffitto” pari a quella del task più prioritario che lo usa.
- Sezioni critiche brevissime e poche risorse condivise tra task di priorità molto diverse.

## 8.4 Starvation e livelock

- **Starvation**: un task non ottiene mai la CPU o una risorsa perché altri, più prioritari o più veloci, la occupano sempre. Soluzione: i task ad alta priorità devono *bloccarsi*; usare l’*aging* (innalzare la priorità di chi attende da molto).
- **Livelock**: i task non sono bloccati, anzi sono attivissimi, ma ripetono all’infinito azioni che si annullano a vicenda (come due persone che nel corridoio si spostano insieme dalla stessa parte). Soluzione: tempi di ritentativo casuali (*back-off*).

## 8.5 Altre insidie tipiche dei firmware concorrenti

- **Funzioni non rientranti** (`strtok`, `printf` in alcune librerie, `malloc` non thread-safe): usa le versioni `_r` o proteggi con un mutex.
- **Stack overflow**: causa comune di crash casuali; controlla con `uxTaskGetStackHighWaterMark()`.
- **API bloccanti in ISR**: usa solo le funzioni `...FromISR`.
- **Allocazione dinamica** in task a lungo termine: frammentazione della memoria e comportamento non deterministico; preferisci allocazione statica (`xTaskCreateStatic`).
- **Task che non cedono mai la CPU** (ciclo di polling in un task ad alta priorità).

## 8.6 Sintomi e diagnosi

| Sintomo | Causa probabile | Primo controllo |
| --- | --- | --- |
| Valori sporadicamente sbagliati | Race condition | Dati condivisi non protetti |
| Sistema “morto” ma senza errori | Deadlock | Ordine dei mutex, timeout |
| Task ad alta priorità in ritardo | Inversione di priorità | Mutex o semafori condivisi |
| Alcuni task non vengono mai eseguiti | Starvation | Task ad alta priorità senza blocco |
| Riavvii casuali, `Guru Meditation` | Stack overflow, accessi invalidi | High water mark degli stack |
| Il bug sparisce con i `print` | Problema di temporizzazione | Usa pin di debug e logic analyzer |

## Best practice

- **Condividi il meno possibile**: ogni dato ha un proprietario.
- Regole scritte e rispettate: ordine dei lock, durata massima delle sezioni critiche.
- Mutex per i dati, non semafori binari (per via della priority inheritance).
- Timeout *sempre* finiti, con gestione dell’errore.
- Rivedi il codice in coppia alla ricerca di *chi accede a cosa e quando*.

## Tip & trick

- Aggiungi un **watchdog** hardware: se il sistema entra in deadlock, il reset lo riporta in vita (vedi capitolo 10).
- Ricrea il bug *accelerando* il tempo: riduci i periodi dei task di un fattore 10 per far emergere le race condition.
- Registra gli eventi su un buffer circolare con *timestamp* (tracing): è meno invasivo di `Serial.print`.

## Esercizi

1. ★ Scrivi il programma del paragrafo 8.1 con due task, lascialo girare e confronta il valore finale con quello atteso. Poi correggilo con un mutex e con `std::atomic`.
2. ★★ Riproduci il deadlock del paragrafo 8.2, osserva che il sistema si blocca e correggilo con un ordine globale dei lock.
3. ★★ Simula la **cena dei filosofi** con cinque task e cinque mutex: individua la soluzione con timeout e quella con un cameriere (semaforo contatore con valore 4).
4. ★★★ Costruisci uno scenario di inversione di priorità con tre task e un semaforo binario, misura il ritardo di H, poi sostituisci il semaforo con un mutex e confronta.

## Quiz di autovalutazione 8

**8.1** Perché `contatore++` non è sicuro se eseguito da due task?

- A) Perché le variabili globali non possono essere modificate dai task
- B) Perché `volatile` blocca la scrittura
- C) Perché si compone di lettura, modifica e scrittura, e un cambio di contesto può avvenire tra una fase e l’altra
- D) Perché l’incremento richiede sempre un mutex nel compilatore

**8.2** Quale delle seguenti è una condizione necessaria perché si verifichi un deadlock?

- A) Un solo task in esecuzione
- B) Attesa circolare tra task che trattengono risorse
- C) Task con priorità uguali
- D) Uso esclusivo di code

**8.3** Quando si verifica un’inversione di priorità?

- A) Quando due task hanno la stessa priorità
- B) Quando la priorità di un task viene aumentata dal programmatore
- C) Quando un task termina prima del previsto
- D) Quando un task ad alta priorità è bloccato su una risorsa trattenuta da uno a bassa priorità, il quale a sua volta è ritardato da uno a priorità media

**8.4** Che cosa fa la priority inheritance?

- A) Il task che detiene il mutex eredita temporaneamente la priorità del task più prioritario in attesa
- B) Aumenta la priorità di tutti i task
- C) Impedisce a un task di prendere un mutex
- D) Cancella i task a bassa priorità

---

[← Comunicazione e sincronizzazione tra task: code, semafori, mutex](07-comunicazione-sincronizzazione.md) · [Indice](README.md) · [Parallelismo reale: sistemi multicore, DMA e periferiche hardware →](09-parallelismo-reale.md)
