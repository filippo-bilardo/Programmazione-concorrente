# Capitolo 11 – I problemi classici di sincronizzazione

> [← I problemi della concorrenza: race condition, deadlock, inversione di priorità, starvation](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md) · [Indice del modulo](README.md) · [Parallelismo reale: sistemi multicore, DMA e periferiche hardware →](../A.09-parallelismo_reale/01-parallelismo-reale.md)

## Obiettivi

- Riconoscere nei problemi reali di un firmware i quattro **problemi classici**: produttore–consumatore, lettori–scrittori, cena dei filosofi, barbiere addormentato.
- Risolverli con gli strumenti di FreeRTOS: semafori contatori, semafori binari, mutex e code.
- Spiegare quale condizione di Coffman rompe ciascuna soluzione al deadlock dei filosofi e perché la soluzione dei lettori–scrittori può causare starvation.

Sono piccoli “modelli” proposti da Dijkstra e altri negli anni Sessanta e Settanta. Ognuno rappresenta una famiglia di situazioni reali e serve a mettere alla prova gli strumenti di sincronizzazione.

| Problema | Situazione reale su MCU | Strumenti |
| --- | --- | --- |
| **Produttore–consumatore** | Sensore → elaborazione, ISR → task | Coda ([capitolo 9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)) o due semafori contatori e un mutex |
| **Lettori–scrittori** | Configurazione letta da molti task e modificata raramente | Contatore dei lettori, mutex, semaforo |
| **Cena dei filosofi** | Task che hanno bisogno di due risorse insieme (I²C e SPI) | Ordine globale dei lock, “cameriere” |
| **Barbiere addormentato** | Task di servizio con una coda di richieste di lunghezza limitata | Semafori contatori, scarto delle richieste in eccesso |

> 📖 Gli stessi problemi, risolti con processi e thread su Linux, saranno ripresi nelle parti B e C del corso.

Per ogni problema conviene chiedersi: *chi aspetta che cosa?* *Che cosa va protetto?* *Che cosa succede se un task è più veloce degli altri?* Le soluzioni usano gli strumenti del [capitolo 9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) e i concetti del [capitolo 10](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md) (deadlock, starvation, condizioni di Coffman).

## 11.1 Produttore–consumatore (buffer limitato)

Il produttore deve fermarsi quando il buffer è pieno, il consumatore quando è vuoto. Una coda FreeRTOS ([paragrafo 9.2](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md#92-code-il-pattern-produttoreconsumatore)) risolve il problema da sola; ecco che cosa fa al suo interno, con due semafori contatori e un mutex:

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

## 11.2 Lettori–scrittori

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

- `risorsa` è un **semaforo binario**, non un mutex: viene preso dal primo lettore e rilasciato dall’ultimo, che può essere un task diverso. Un mutex invece deve essere rilasciato da chi lo ha preso ([paragrafo 9.4](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md#94-mutex-mutua-esclusione)).
- Questa soluzione dà la precedenza ai lettori: se ne arrivano sempre di nuovi, il contatore non torna mai a zero e lo scrittore va in **starvation**. Le soluzioni eque fanno passare un nuovo lettore solo se nessuno scrittore è in attesa.

## 11.3 Cena dei filosofi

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

## 11.4 Barbiere addormentato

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

## Best practice

- Prima di scrivere una soluzione “a mano” con i semafori, chiediti se basta una **coda**: risolve il produttore–consumatore senza errori di ordine.
- Attendi sempre il semaforo contatore **prima** di prendere il mutex, mai il contrario.
- Quando un task ha bisogno di più risorse, stabilisci un **ordine globale** e rispettalo ovunque.
- Decidi esplicitamente che cosa fare quando la coda è piena: bloccare il produttore, scartare la richiesta più vecchia o quella nuova.

## Tip & trick

- Per far emergere il deadlock dei filosofi, aggiungi un `vTaskDelay(1)` tra la presa della prima e della seconda forchetta: il problema compare in pochi secondi.
- Stampa periodicamente quante volte ha mangiato ogni filosofo o quanti clienti ha servito il barbiere: un valore fermo indica deadlock o starvation.
- Gli *stream buffer* e i *message buffer* di FreeRTOS sono produttore–consumatore già pronti per un solo produttore e un solo consumatore.

## Esercizi

1. ★ Realizza il produttore–consumatore del [paragrafo 11.1](#111-produttoreconsumatore-buffer-limitato) con un task produttore che genera un numero ogni 100 ms e un consumatore che lo stampa ogni 300 ms. Che cosa succede quando il buffer si riempie? Poi sostituisci i semafori con una coda FreeRTOS e confronta il codice.
2. ★★ Simula la **cena dei filosofi** con cinque task e cinque mutex ([paragrafo 11.3](#113-cena-dei-filosofi)): verifica il deadlock, poi confronta la soluzione con l’ordine globale, quella con timeout e quella con un cameriere (semaforo contatore con valore 4).
3. ★★ Implementa lettori–scrittori con tre task lettori e un task scrittore; misura quanto attende lo scrittore quando i lettori sono molto frequenti. Modifica la soluzione per dare la precedenza agli scrittori.
4. ★★★ Implementa il barbiere addormentato con un task barbiere e un task che genera clienti a intervalli casuali; conta quanti clienti rinunciano al variare del numero di sedie.

## Quiz di autovalutazione 11

**11.1** Nel produttore–consumatore con due semafori contatori e un mutex, perché il produttore deve attendere `postiLiberi` **prima** di prendere il mutex?

- A) Perché il mutex è più lento del semaforo
- B) Perché altrimenti, con il buffer pieno, terrebbe il mutex e bloccherebbe il consumatore, l’unico che può liberare un posto
- C) Perché FreeRTOS non permette di prendere due semafori di fila
- D) Perché il consumatore ha sempre priorità più alta

**11.2** Nella soluzione dei lettori–scrittori vista nel [paragrafo 11.2](#112-lettoriscrittori), perché `risorsa` è un semaforo binario e non un mutex?

- A) Perché un semaforo binario è più veloce
- B) Perché i mutex non funzionano con più di due task
- C) Perché viene preso dal primo lettore e rilasciato dall’ultimo, che può essere un task diverso
- D) Perché il semaforo binario offre la priority inheritance

**11.3** Nella cena dei filosofi, la soluzione dell’**ordine globale** (ognuno prende prima la forchetta con il numero più basso) quale condizione di Coffman elimina?

- A) L’attesa circolare
- B) La mutua esclusione
- C) L’assenza di rilascio forzato
- D) Il possesso e attesa

**11.4** Il barbiere addormentato modella bene:

- A) Un task che legge una configurazione condivisa
- B) Due task che hanno bisogno di due bus contemporaneamente
- C) Un interrupt che sveglia un task
- D) Un task di servizio con una coda di richieste limitata che scarta quelle in eccesso

<details>
<summary>Soluzioni del quiz</summary>

- **11.1 – B)** Altrimenti, con il buffer pieno, il produttore terrebbe il mutex mentre aspetta un posto libero e bloccherebbe il consumatore, l’unico che può liberarlo: deadlock.
- **11.2 – C)** Viene preso dal primo lettore e rilasciato dall’ultimo, che può essere un task diverso; un mutex deve essere rilasciato da chi lo ha preso.
- **11.3 – A)** L’attesa circolare: con un ordine globale non si può formare un ciclo di task che si aspettano a vicenda.
- **11.4 – D)** Un task di servizio con una coda di richieste limitata che scarta quelle in eccesso.

</details>

---

[← I problemi della concorrenza: race condition, deadlock, inversione di priorità, starvation](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md) · [Indice del modulo](README.md) · [Parallelismo reale: sistemi multicore, DMA e periferiche hardware →](../A.09-parallelismo_reale/01-parallelismo-reale.md)
