# Capitolo 12 – Soluzioni dei quiz

> [← Progetto finale: centralina di monitoraggio ambientale con allarme](11-progetto-finale.md) · [Indice](README.md)

Per ogni domanda sono riportate la lettera e il **testo della risposta corretta**. Prima di consultarle, prova a rispondere senza aiuto e poi rileggi i paragrafi relativi agli errori.

## Capitolo 1 – Concorrenza e parallelismo

- **1.1 – B)** La concorrenza riguarda la gestione di più attività con tempi sovrapposti, il parallelismo la loro esecuzione simultanea su più unità di calcolo.
- **1.2 – C)** Sì, alternando le attività nel tempo (concorrenza senza parallelismo).
- **1.3 – A)** Blocca la CPU in attesa e impedisce di servire le altre attività.
- **1.4 – D)** La variazione della latenza o del periodo di un’attività rispetto al valore nominale.

## Capitolo 2 – Multitasking nella vita quotidiana

- **2.1 – B)** Un interrupt.
- **2.2 – A)** Una risorsa condivisa da proteggere con un mutex.
- **2.3 – C)** Polling.
- **2.4 – D)** Parallelismo.

## Capitolo 3 – Super-loop e polling

- **3.1 – C)** Spreca CPU e la latenza dipende dalla durata del ciclo.
- **3.2 – A)** Perché gestisce correttamente l’overflow di `millis()`.
- **3.3 – B)** La durata di un intero ciclo, cioè la somma dei tempi di tutte le attività.
- **3.4 – D)** Sistemi semplici con pochi eventi lenti e senza scadenze stringenti.

## Capitolo 4 – Interrupt

- **4.1 – B)** `volatile`.
- **4.2 – A)** Chiamare `delay()` o stampare lunghe stringhe sulla seriale.
- **4.3 – C)** Perché la lettura richiede più istruzioni e l’ISR potrebbe interromperla a metà.
- **4.4 – D)** L’ISR segnala l’evento e il lavoro pesante è svolto fuori dall’ISR, nel loop o in un task.

## Capitolo 5 – Programmazione cooperativa e macchine a stati

- **5.1 – B)** Lo stato corrente e un evento (o una condizione).
- **5.2 – C)** Ogni task cede volontariamente il controllo terminando o tornando allo scheduler.
- **5.3 – A)** Un task che non restituisce il controllo blocca tutti gli altri.
- **5.4 – D)** Perché scompone la sequenza in passi non bloccanti, mantenendo il sistema reattivo.

## Capitolo 6 – Introduzione agli RTOS

- **6.1 – C)** Il comportamento temporale prevedibile (deterministico) dello scheduler.
- **6.2 – B)** Blocked.
- **6.3 – A)** Il kernel sospende subito quello a priorità minore ed esegue quello a priorità maggiore.
- **6.4 – D)** `vTaskDelayUntil()` mantiene un periodo fisso tra i risvegli, compensando il tempo di esecuzione del task.

## Capitolo 7 – Comunicazione e sincronizzazione

- **7.1 – B)** Una coda (queue).
- **7.2 – C)** Ha il concetto di proprietario e supporta l’ereditarietà di priorità.
- **7.3 – A)** Perché le API standard possono bloccare, e in un’ISR non è consentito bloccarsi.
- **7.4 – D)** Il task resta Blocked finché non arriva un dato, senza consumare CPU.

## Capitolo 8 – I problemi classici

- **8.1 – C)** Perché si compone di lettura, modifica e scrittura, e un cambio di contesto può avvenire tra una fase e l’altra.
- **8.2 – B)** Attesa circolare tra task che trattengono risorse.
- **8.3 – D)** Quando un task ad alta priorità è bloccato su una risorsa trattenuta da uno a bassa priorità, il quale a sua volta è ritardato da uno a priorità media.
- **8.4 – A)** Il task che detiene il mutex eredita temporaneamente la priorità del task più prioritario in attesa.

## Capitolo 9 – Parallelismo reale

- **9.1 – B)** Un controller DMA che trasferisce dati mentre la CPU esegue altro codice.
- **9.2 – C)** Perché l’altro core continua a eseguire e può accedere agli stessi dati: serve uno spinlock o un mutex.
- **9.3 – A)** A elaborare un buffer mentre il DMA riempie l’altro.
- **9.4 – D)** 1,67 (S = 1 / (0,2 + 0,8/2)).

## Capitolo 10 – Progettare, testare e fare debug

- **10.1 – B)** Resettare il sistema se il software non lo “accarezza” entro un tempo prefissato.
- **10.2 – A)** Perché è poco invasivo e non altera i tempi del sistema.
- **10.3 – C)** Facendo passare i task il più possibile in stato Blocked, così l’idle task può mettere la CPU in sleep.
- **10.4 – D)** A verificare, noti periodi e tempi di esecuzione, se i task rispettano le scadenze.

## Capitolo 11 – Progetto finale

- **11.1 – D)** Perché ha la scadenza più stretta ed è critico per la sicurezza.
- **11.2 – C)** Per evitare accessi concorrenti alla SD senza dover usare mutex in ogni task.
- **11.3 – B)** Inviando una notifica al task Allarme (elaborazione differita).
- **11.4 – A)** Il consumatore (Elaborazione) è troppo lento rispetto al produttore.

## Come valutare il tuo punteggio (44 domande)

| Risposte corrette | Livello |
| --- | --- |
| 40–44 | Ottimo: sei pronto per progettare un sistema concorrente |
| 32–39 | Buono: ripassa i capitoli in cui hai sbagliato più domande |
| 22–31 | Sufficiente: rileggi i capitoli 4–8 e rifai gli esercizi ★★ |
| < 22 | Da rivedere: riparti dai capitoli 1–3 e dagli esempi pratici |

---

[← Progetto finale: centralina di monitoraggio ambientale con allarme](11-progetto-finale.md) · [Indice](README.md)
