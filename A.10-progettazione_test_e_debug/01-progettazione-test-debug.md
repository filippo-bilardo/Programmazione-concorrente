# Capitolo 13 – Progettare, testare e fare debug di sistemi concorrenti

> [← Parallelismo reale: sistemi multicore, DMA e periferiche hardware](../A.09-parallelismo_reale/01-parallelismo-reale.md) · [Indice del modulo](README.md) · [Progetto finale: centralina di monitoraggio ambientale con allarme →](../A.11-progetto_finale/01-progetto-finale.md)

## Obiettivi

- Seguire un metodo per passare dai requisiti ai task.
- Verificare la schedulabilità con un calcolo semplice.
- Usare watchdog, strumenti di tracing e tecniche di test adatte al tempo reale.

## 13.1 Dal requisito ai task: un metodo in sei passi

1. **Elenca le attività** (cosa deve fare il sistema).
2. Per ciascuna individua il **trigger**: periodico (ogni *T* ms) o guidato da evento (ISR, messaggio).
3. Stima il **tempo di esecuzione** *C* e la **scadenza** *D* massima.
4. Raggruppa le attività in **task** (poche, coese) e assegna le **priorità**.
5. Individua **dati e risorse condivisi**: per ciascuno decidi chi è il proprietario e come si comunica (coda, mutex, notifica).
6. Verifica la **schedulabilità** e simula gli scenari peggiori.

Il risultato è una tabella di progetto da tenere nel repository insieme al codice:

| Task | Trigger | T | C | D | Priorità | Comunica con |
| --- | --- | --- | --- | --- | --- | --- |
| Acquisizione | Periodico | 10 ms | 1 ms | 10 ms | 3 | coda → Elaborazione |
| Elaborazione | Coda | – | 2 ms | 20 ms | 2 | coda → Comunicazione |
| Comunicazione | Coda | – | 5 ms | 100 ms | 1 | – |

## 13.2 Una verifica di schedulabilità: Rate Monotonic Analysis

Per *n* task periodici indipendenti con priorità assegnate secondo la regola Rate Monotonic (più breve il periodo, più alta la priorità), il sistema rispetta le scadenze se l’**utilizzazione** della CPU è inferiore a un limite (criterio di **Liu e Layland**, 1973):

> U = Σ (Cᵢ / Tᵢ) ≤ n · (2^(1/n) − 1)

Per *n* = 3 il limite vale circa **0,78**. Esempio: tre task con (C, T) = (2, 10), (3, 20), (10, 50) ms:

U = 0,20 + 0,15 + 0,20 = **0,55** ≤ 0,78 → schedulabile con ampio margine.

Il criterio è *sufficiente ma non necessario*: oltre il limite non è detto che il sistema fallisca, ma servirà un’analisi più accurata. Non dimenticare di aggiungere il tempo delle **ISR**, del **tick** e dei **blocchi** su risorse condivise.

## 13.3 Watchdog: l’ultima rete di sicurezza

Il **watchdog timer** è un contatore hardware che resetta il microcontrollore se il software non lo “accarezza” entro un tempo prefissato. Protegge da deadlock, loop infiniti e task bloccati.

In un sistema multi-task non basta che *un* task alimenti il watchdog: si usa un **supervisore** che lo alimenta solo se *tutti* i task hanno dato segno di vita.

```cpp
EventGroupHandle_t viviGroup;
const EventBits_t TUTTI = BIT0 | BIT1 | BIT2;   // un bit per task

// ogni task, alla fine di ogni ciclo:
//   xEventGroupSetBits(viviGroup, BIT0);   (BIT1, BIT2 per gli altri)

void taskSupervisore(void *p) {
  for (;;) {
    EventBits_t b = xEventGroupWaitBits(viviGroup, TUTTI,
                                        pdTRUE,   // azzera i bit dopo la lettura
                                        pdTRUE,   // attende TUTTI i bit
                                        pdMS_TO_TICKS(2000));
    if ((b & TUTTI) == TUTTI) {
      alimentaWatchdog();            // funzione specifica della piattaforma
    } else {
      registraGuasto(b);             // quale task non ha risposto?
    }
  }
}
```

Dopo il reset registra nel sistema (memoria non volatile) la **causa del riavvio**: è la prima informazione utile per capire cosa è successo.

## 13.4 Strumenti di osservazione

- **Pin di debug + oscilloscopio o logic analyzer**: all’ingresso di un task o di un’ISR alza un pin, all’uscita abbassalo. Misuri durate, periodi, jitter e latenze **senza alterare** il sistema.
- **Tracing**: strumenti come SEGGER SystemView o le macro di trace di FreeRTOS registrano context switch ed eventi con timestamp.
- **Statistiche di runtime**: `vTaskGetRunTimeStats()` e `uxTaskGetSystemState()` indicano quanta CPU usa ciascun task.
- **Log strutturato**: livello, timestamp, nome del task, scritto su buffer circolare e svuotato da un task a bassa priorità.
- **Asserzioni** (`configASSERT`) e controllo dello stack overflow attivi in fase di sviluppo.
- Un `Serial.print()` nel posto sbagliato può “nascondere” il bug alterando la temporizzazione.

Sui PC esistono anche strumenti che cercano in automatico race condition e deadlock nei programmi multithread (ThreadSanitizer, Helgrind): li incontrerai nei moduli su processi e thread.

## 13.5 Strategie di test

- **Separa la logica dall’hardware** (HAL: *Hardware Abstraction Layer*): FSM, filtri e protocolli si possono provare sul PC con test automatici.
- **Stress test**: riduci i periodi, riempi le code, aumenta il carico per far emergere i problemi.
- **Fault injection**: simula un sensore che non risponde, una coda piena, un mutex mai rilasciato, e verifica che il watchdog e la gestione degli errori funzionino.
- **Test di lunga durata** (*soak test*): molti bug (leak, overflow del tick a 49 giorni) emergono solo dopo ore o giorni.
- **Simulatori** (Wokwi, QEMU) per provare scenari ripetibili.

## 13.6 Consumi: dormire bene

Un sistema ben progettato passa quasi tutto il tempo in *Blocked*. In un RTOS questo significa che l’**idle task** può mettere la CPU in sleep.

- Modalità **tickless idle**: il kernel spegne il tick periodico quando non c’è nulla da fare e programma il risveglio all’evento successivo.
- Scegli sorgenti di risveglio mirate (timer, pin, UART) e spegni le periferiche non usate.
- Evita polling e `delay()`: tengono la CPU accesa per niente.

## 13.7 Checklist di revisione di un firmware concorrente

- ☐ Ogni task ha un compito chiaro, un nome e una priorità documentata.
- ☐ Nessun task ad alta priorità gira senza mai bloccarsi.
- ☐ Ogni dato condiviso ha un proprietario o è protetto.
- ☐ Tutti i `Take` e i `Receive` hanno un timeout e la gestione dell’errore.
- ☐ Le ISR sono brevi e usano solo API `FromISR`.
- ☐ Lo stack di ogni task è stato misurato e dimensionato con margine.
- ☐ L’ordine di acquisizione dei mutex è unico e documentato.
- ☐ Esiste un watchdog con supervisione di tutti i task.
- ☐ Sono stati eseguiti stress test e test di lunga durata.

## Best practice

- Progetta e documenta **prima** di programmare: la tabella dei task è parte del progetto.
- Misura sempre: tempi, stack, utilizzo CPU. Non fidarti delle stime.
- Parti da un progetto semplice e aggiungi un task alla volta, provando dopo ogni passo.
- Tieni il codice dei task *corto*: la logica complessa va in funzioni testabili separatamente.

## Tip & trick

- Dai ai task nomi di tre-quattro caratteri uniformi: i report di sistema e i log restano leggibili.
- Conserva nel repository i dati dei tuoi esperimenti (periodi, tempi misurati): sono la base per la prossima ottimizzazione.
- Cerca il bug *tra i dati condivisi*: nella maggior parte dei casi, è lì.

## Esercizi

1. ★ Compila la tabella del [paragrafo 13.1](#131-dal-requisito-ai-task-un-metodo-in-sei-passi) per il sistema di irrigazione del [paragrafo 4.8](../A.02-polling_e_super_loop/01-polling-e-super-loop.md#48-caso-di-studio-un-sistema-di-irrigazione-intelligente) (sensore di umidità, pompa, buzzer, pulsante manuale, display), aggiungendo un task di comunicazione Wi-Fi.
2. ★★ Calcola l’utilizzazione per un insieme di quattro task a tua scelta e verifica il criterio di Liu-Layland. Cosa cambia se aggiungi un task da 5 ms ogni 20 ms?
3. ★★ Implementa il supervisore del [paragrafo 13.3](#133-watchdog-lultima-rete-di-sicurezza) e prova a simulare un deadlock in un task, osservando la reazione.
4. ★★★ Misura con un logic analyzer il periodo e il jitter di un task a 10 ms con e senza un task di disturbo ad alta priorità, e rappresenta i risultati con un istogramma.

## Quiz di autovalutazione 13

**13.1** Qual è la funzione di un watchdog timer?

- A) Aumentare la frequenza del clock
- B) Resettare il sistema se il software non lo “accarezza” entro un tempo prefissato
- C) Sincronizzare due core
- D) Proteggere un mutex

**13.2** Perché per misurare le temporizzazioni si preferisce un pin di debug con logic analyzer a un `Serial.print()`?

- A) Perché è poco invasivo e non altera i tempi del sistema
- B) Perché `Serial.print()` non funziona nei task
- C) Perché il logic analyzer sostituisce il compilatore
- D) Perché i pin di debug non consumano energia

**13.3** Come si riduce il consumo energetico in un sistema basato su RTOS?

- A) Aumentando le priorità di tutti i task
- B) Usando `delay()` al posto di `vTaskDelay()`
- C) Facendo passare i task il più possibile in stato Blocked, così l’idle task può mettere la CPU in sleep
- D) Disattivando il watchdog

**13.4** A che cosa serve la Rate Monotonic Analysis?

- A) A scegliere il colore dei LED
- B) A calcolare la velocità del bus I²C
- C) A misurare la RAM libera
- D) A verificare, noti periodi e tempi di esecuzione, se i task rispettano le scadenze

<details>
<summary>Soluzioni del quiz</summary>

- **13.1 – B)** Resettare il sistema se il software non lo “accarezza” entro un tempo prefissato.
- **13.2 – A)** Perché è poco invasivo e non altera i tempi del sistema.
- **13.3 – C)** Facendo passare i task il più possibile in stato Blocked, così l’idle task può mettere la CPU in sleep.
- **13.4 – D)** A verificare, noti periodi e tempi di esecuzione, se i task rispettano le scadenze.

</details>

---

[← Parallelismo reale: sistemi multicore, DMA e periferiche hardware](../A.09-parallelismo_reale/01-parallelismo-reale.md) · [Indice del modulo](README.md) · [Progetto finale: centralina di monitoraggio ambientale con allarme →](../A.11-progetto_finale/01-progetto-finale.md)
