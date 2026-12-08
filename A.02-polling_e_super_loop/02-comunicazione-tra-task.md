# Capitolo 5 – La comunicazione tra task

> [← Super-loop e polling](01-polling-e-super-loop.md) · [Indice del modulo](README.md) · [Interrupt →](../A.03-interrupt/01-interrupt.md)

## Obiettivi

- Capire perché le attività di un sistema concorrente devono scambiarsi dati ed eventi.
- Distinguere **comunicazione**, **sincronizzazione** e **mutua esclusione**.
- Confrontare i due modelli di comunicazione: **memoria condivisa** e **scambio di messaggi**.
- Conoscere a grandi linee gli strumenti (flag, code, semafori, mutex, notifiche, messaggi in rete) e sapere in quale capitolo li userai.
- Progettare su carta i canali di comunicazione di un piccolo sistema.
- Realizzare i canali in un super-loop: variabile con un solo scrittore, flag o contatore di eventi, coda circolare non bloccante, custode della seriale.

In questo capitolo chiamiamo **task** ogni attività che avanza in modo concorrente con le altre: una funzione del super-loop, una routine di interrupt, un task di FreeRTOS, un processo o un thread. Le idee sono le stesse in tutti i casi; nei capitoli successivi vedremo come si realizzano con ciascuna tecnica. Il capitolo riprende e approfondisce i cenni del [paragrafo 1.7](../A.01-introduzione_alla_programmazione_concorrente/01-introduzione-alla-concorrenza.md#17-la-comunicazione-tra-attività-cenni). I primi sette paragrafi valgono per ogni tecnica; il [paragrafo 5.8](#58-la-comunicazione-nel-super-loop) li mette in pratica nel super-loop del [capitolo 4](01-polling-e-super-loop.md), con esempi da provare sulla scheda.

## 5.1 Perché i task devono comunicare

I tre LED dell’esempio [`01_led_polling.ino`](esempi/01_led_polling.ino) lampeggiano ciascuno per conto suo: sono task **indipendenti**, che non hanno bisogno di sapere nulla gli uni degli altri. Un sistema reale è diverso. In una centralina di irrigazione:

- il task che legge il sensore di umidità deve passare il valore a chi lo mostra sul display e a chi decide se accendere la pompa;
- la pressione del pulsante, rilevata da un interrupt, deve arrivare al task che cambia la modalità;
- il task del display e quello che scrive il registro degli eventi usano entrambi la seriale, e i loro messaggi non devono mescolarsi.

Sono task **cooperanti**: lavorano insieme a un obiettivo comune e per farlo interagiscono. Le interazioni sono di tre tipi.

| Esigenza | La domanda che si fa il task | Esempio |
| --- | --- | --- |
| **Comunicazione**: passare dati | “Che valore ha misurato il sensore?” | Il sensore passa la misura al display |
| **Sincronizzazione**: attendere un evento, rispettare un ordine | “È successo? Posso partire?” | Il task della modalità aspetta la pressione del pulsante; il display parte solo dopo la prima misura |
| **Mutua esclusione**: usare una risorsa uno alla volta | “Tocca a me?” | Due task che scrivono sulla stessa seriale o usano lo stesso bus I²C |

Le tre esigenze si trovano già nella cucina del [capitolo 2](../A.01-introduzione_alla_programmazione_concorrente/02-multitasking-vita-quotidiana.md): le **comande** appese in fila passano i dati dalla sala alla cucina (comunicazione), il **campanello** “piatto pronto” avvisa il cameriere (sincronizzazione), e c’è **un solo forno**, che due cuochi non possono usare nello stesso momento (mutua esclusione).

## 5.2 Due modelli: memoria condivisa e scambio di messaggi

Ci sono due modi fondamentali per far arrivare un dato da un task a un altro.

**Memoria condivisa.** I task leggono e scrivono le stesse variabili. È come la **lavagna** di una cucina: chi ha un’informazione la scrive, chi ne ha bisogno la legge.

**Scambio di messaggi.** Un task **invia** un messaggio che contiene una copia dei dati, l’altro lo **riceve**. È come lasciare un **bigliettino** nella casella di un collega: ognuno ha la sua copia e nessuno scrive sulle cose dell’altro.

```
Memoria condivisa                       Scambio di messaggi

[Task A] --scrive--+                    [Task A] --invia--> | m3 | m2 | m1 | --riceve--> [Task B]
                   v                                        (coda di messaggi)
            +-------------+
            | umidita = 42|
            +-------------+
                   ^
[Task B] --legge---+
```

| | Memoria condivisa | Scambio di messaggi |
| --- | --- | --- |
| Come passa il dato | Scritto in una variabile comune | Copiato in un messaggio |
| Velocità | Massima: nessuna copia | Minore: copia e gestione della coda |
| Che cosa devono sapere i task | Il nome e il formato delle variabili comuni | Solo il formato del messaggio |
| Rischio principale | Due task che scrivono o leggono nello stesso momento vedono dati incoerenti | La coda può riempirsi; i messaggi occupano memoria |
| Chi garantisce la correttezza | Il programmatore, con regole e protezioni | In gran parte lo strumento (la coda) |
| Dove lo userai | Variabili tra interrupt e `loop()` ([capitolo 6](../A.03-interrupt/01-interrupt.md)), thread Java (parte C), memoria condivisa tra processi ([B.06](../B.06-la_comunicazione_tra_processi/README.md)) | Code di FreeRTOS ([capitolo 9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md)), pipe e socket ([B.06](../B.06-la_comunicazione_tra_processi/README.md)), MQTT tra dispositivi |

Su un microcontrollore tutti i task vedono la stessa memoria: anche una coda, al suo interno, è memoria condivisa protetta con cura. Scegliere i messaggi è però una **disciplina** utile, perché ogni dato ha un solo proprietario alla volta e molti errori non possono nemmeno capitare. Una regola pratica nata nel mondo del linguaggio Go la riassume così: *non comunicare condividendo la memoria, condividi la memoria comunicando*.

## 5.3 Sincrona o asincrona, bloccante o no

### Chi invia: aspetta o prosegue?

- **Comunicazione asincrona**: il mittente deposita il messaggio e prosegue subito; il destinatario lo leggerà quando potrà. Serve un posto dove i messaggi aspettano, cioè un **buffer**. È come la posta elettronica.
- **Comunicazione sincrona** (*rendezvous*): mittente e destinatario devono “incontrarsi”; chi arriva per primo aspetta l’altro. È come una telefonata.

### Chi riceve: come aspetta?

| Modo | Che cosa fa il task se non c’è ancora nulla | Quando usarlo |
| --- | --- | --- |
| **Non bloccante** | Controlla, non trova nulla e prosegue con altro | Super-loop e interrupt: nessuna attività deve mai fermarsi ([capitolo 4](01-polling-e-super-loop.md)) |
| **Bloccante** | Si ferma finché arriva il messaggio o l’evento | Con un RTOS: mentre il task aspetta, lo scheduler fa lavorare gli altri ([capitolo 8](../A.05-rtos/01-rtos-freertos.md)) |
| **Bloccante con timeout** | Aspetta al massimo un certo tempo, poi prosegue sapendo che non è arrivato nulla | Quasi sempre, quando l’evento potrebbe non arrivare mai (un sensore guasto, una rete assente) |

Attenzione alla differenza con il [capitolo 3](../A.01-introduzione_alla_programmazione_concorrente/03-concorrenza-nei-sistemi-embedded.md#34-il-primo-problema-delay): in un super-loop un’attesa bloccante ferma **tutto** il programma; con un RTOS ferma **solo il task** che aspetta. Per questo nei capitoli 4–7 useremo sempre il modo non bloccante, e dal capitolo 8 quello bloccante con timeout.

## 5.4 Un modello da ricordare: produttore e consumatore

Molti problemi di comunicazione hanno la stessa forma: un task **produce** dati e un altro li **consuma**, ciascuno con il proprio ritmo.

```
[Produttore] --> | d5 | d4 | d3 | _ | _ | --> [Consumatore]
  (sensore)        buffer FIFO a 5 posti        (display, registro)
```

Il **buffer** assorbe le differenze di velocità: se per un momento il consumatore è lento, i dati si accumulano senza perdersi; quando torna veloce, il buffer si svuota. Il progettista deve decidere:

- che cosa succede con il **buffer pieno**: il produttore aspetta, oppure si scarta il dato nuovo, oppure il più vecchio;
- che cosa succede con il **buffer vuoto**: il consumatore aspetta, oppure fa altro;
- quanto deve essere **grande** il buffer.

Un esempio di dimensionamento. Il sensore produce una misura ogni 100 ms. Il consumatore di solito ne elabora una in 20 ms, ma ogni tanto scrive su una scheda SD e resta occupato per 350 ms. In quei 350 ms arrivano 3 o 4 misure: servono almeno **4 posti** (meglio 5, per sicurezza). Attenzione però: il buffer assorbe i **picchi**, non una differenza costante. Se il consumatore fosse **sempre** più lento del produttore, nessun buffer basterebbe: prima o poi si riempirebbe.

Il produttore–consumatore è uno dei **problemi classici** della concorrenza: nel [capitolo 9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) userai la coda già pronta di FreeRTOS, nel [capitolo 11](../A.08-problemi_classici/01-problemi-classici.md) vedrai come si costruisce con i semafori.

## 5.5 Gli strumenti: una panoramica

Ecco gli strumenti che incontrerai nel corso. Per ora basta capire **a che cosa servono**: ognuno sarà studiato e usato nel capitolo indicato.

| Strumento | A che cosa serve | Analogia | Dove lo userai |
| --- | --- | --- | --- |
| **Variabile condivisa con un solo scrittore** | Rendere disponibile l’ultimo valore di una grandezza | Il tabellone delle partenze: uno lo aggiorna, tutti lo leggono | [Paragrafo 5.8](#58-la-comunicazione-nel-super-loop) |
| **Flag** (variabile `volatile`) | Segnalare che un evento è avvenuto | La bandierina alzata sulla cassetta delle lettere | [Paragrafo 5.8](#58-la-comunicazione-nel-super-loop) e [paragrafo 6.6](../A.03-interrupt/01-interrupt.md#66-la-comunicazione-tra-isr-e-loop) |
| **Sezione critica** | Rendere indivisibile un’operazione brevissima su dati condivisi | Il cartello “non disturbare” appeso per pochi secondi | [Capitoli 6](../A.03-interrupt/01-interrupt.md) e [10](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md) |
| **Coda** (*queue*) | Passare messaggi in ordine, con un buffer | Le comande appese in fila in cucina | [Capitoli 9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) e [11](../A.08-problemi_classici/01-problemi-classici.md) |
| **Semaforo binario** | Segnalare un evento e risvegliare chi lo aspetta | Il campanello “piatto pronto” | [Capitolo 9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) |
| **Semaforo contatore** | Contare eventi o risorse disponibili | Il cartello dei posti liberi di un parcheggio | [Capitoli 9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) e [11](../A.08-problemi_classici/01-problemi-classici.md) |
| **Mutex** | Usare una risorsa uno alla volta | La chiave del bagno di un bar: entra solo chi ce l’ha | [Capitoli 9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) e [10](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md) |
| **Notifica** e **gruppo di eventi** | Avvisare un task preciso; aspettare che più condizioni siano vere | Chiamare un collega per nome; “partiamo quando sono tutti pronti” | [Capitolo 9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) |
| **Messaggi in rete** (MQTT, socket) | Comunicare tra dispositivi diversi | La posta tra uffici di città diverse | [Capitolo 1](../A.01-introduzione_alla_programmazione_concorrente/01-introduzione-alla-concorrenza.md) (cenni), [B.06](../B.06-la_comunicazione_tra_processi/README.md) |

### Le stesse idee, nomi diversi

Gli strumenti cambiano nome da un ambiente all’altro, ma risolvono gli stessi problemi.

| Esigenza | Firmware con FreeRTOS (parte A) | Processi Linux (parte B) | Thread Java (parte C) |
| --- | --- | --- | --- |
| Passare messaggi | Code | Pipe, FIFO, code di messaggi, socket | Code bloccanti |
| Segnalare un evento | Semafori, notifiche | Segnali, semafori | `wait()` e `notify()`, semafori |
| Mutua esclusione | Mutex, sezioni critiche | Semafori sulla memoria condivisa | `synchronized`, lock |
| Condividere dati | Variabili globali | Memoria condivisa | Oggetti condivisi tra thread |

## 5.6 Che cosa può andare storto (cenni)

Comunicare significa interagire, e ogni interazione può fallire in modi nuovi. Ecco i problemi principali, che studieremo nel [capitolo 10](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md).

| Problema | Che cosa succede | Esempio quotidiano |
| --- | --- | --- |
| **Race condition** | Il risultato dipende da chi arriva prima: due task aggiornano lo stesso dato e uno dei due aggiornamenti si perde | Due persone aggiornano a voce lo stesso conto della spesa |
| **Dati incoerenti** | Un task legge un dato mentre un altro lo sta scrivendo e vede metà vecchio e metà nuovo | Leggere un orario sul tabellone mentre cambiano le cifre |
| **Evento perso** | Un segnale arriva due volte prima di essere letto, oppure il buffer è pieno | Due telefonate mentre la segreteria è piena |
| **Deadlock** | Due task si aspettano a vicenda e nessuno procede più | Due auto ferme a un incrocio, ognuna aspetta che passi l’altra |
| **Starvation** | Un task non riesce mai a ottenere la risorsa | Il cliente educato che al bancone non viene mai servito |
| **Attesa infinita** | Un task aspetta un messaggio che non arriverà mai | Aspettare per sempre una risposta a una lettera persa |

Quasi tutti si prevengono con poche regole di progetto, elencate nelle [best practice](#best-practice) di questo capitolo.

## 5.7 Progettare la comunicazione: un esempio

Prima di scrivere il codice conviene **disegnare** i task e le frecce che li collegano. Riprendiamo la centralina di irrigazione che hai realizzato nel [paragrafo 4.8](01-polling-e-super-loop.md#48-caso-di-studio-un-sistema-di-irrigazione-intelligente).

```
[ISR pulsante] ---evento----------------------------> [Modalità]
                                                          |
[Sensore] ---misura (coda)---> [Logica pompa] <--modalità-+
    |                              |      |
    |                              |      +---comando---> pompa
    |                              +---allarme (evento)---> [Buzzer]
    +---ultima misura (variabile, un solo scrittore)---> [Display]

[tutti i task] ---messaggi di log (coda)---> [Registro] ---> seriale
```

| Da → a | Che cosa passa | Tipo di interazione | Strumento adatto |
| --- | --- | --- | --- |
| ISR pulsante → Modalità | “il pulsante è stato premuto” | Sincronizzazione (evento) | Flag, semaforo o notifica |
| Sensore → Logica pompa | Ogni misura, nessuna va persa | Comunicazione | Coda |
| Sensore → Display | Solo l’ultima misura | Comunicazione | Variabile con un solo scrittore |
| Logica pompa → Buzzer | “umidità critica” | Sincronizzazione (evento) | Semaforo o notifica |
| Tutti → Registro → seriale | Messaggi di testo | Comunicazione e mutua esclusione | Coda verso un unico task che usa la seriale |

Due scelte meritano attenzione. Il **display** non ha bisogno di tutte le misure, ma solo dell’ultima: una variabile basta, purché la scriva un solo task. La **seriale** è usata da molti task: invece di proteggerla con un mutex in ogni punto, la si affida a un unico task “custode” (*gatekeeper*) che riceve i messaggi da una coda. È la stessa soluzione che troverai nel progetto finale del [capitolo 14](../A.11-progetto_finale/01-progetto-finale.md).

Lo stesso schema sarà realizzato con strumenti sempre più potenti, a partire dal super-loop del prossimo paragrafo:

| Tecnica | Come comunicano i task | Capitolo |
| --- | --- | --- |
| Super-loop | Variabili con un solo scrittore, flag, coda circolare, custode | [4](01-polling-e-super-loop.md) e [5.8](#58-la-comunicazione-nel-super-loop) |
| Interrupt | Contatori `volatile`, coda circolare a due indici, sezioni critiche | [6.6](../A.03-interrupt/01-interrupt.md#66-la-comunicazione-tra-isr-e-loop) |
| Macchine a stati | Eventi e variabili di stato | [7](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md) |
| FreeRTOS | Code, semafori, mutex, notifiche | [8](../A.05-rtos/01-rtos-freertos.md) e [9](../A.06-comunicazione_tra_task/01-comunicazione-sincronizzazione.md) |
| Problemi e soluzioni classiche | Race condition, deadlock, produttore–consumatore, lettori–scrittori | [10](../A.07-problemi_della_concorrenza/01-problemi-della-concorrenza.md) e [11](../A.08-problemi_classici/01-problemi-classici.md) |

## 5.8 La comunicazione nel super-loop

Nel super-loop del [capitolo 4](01-polling-e-super-loop.md) i task sono **funzioni** chiamate a turno dal `loop()`. Questo ha una conseguenza importante: una funzione arriva sempre in fondo prima che parta la successiva, e nessun’altra funzione del `loop()` può interromperla a metà. Per questo, **tra le funzioni del `loop()`** le variabili globali si possono condividere senza race condition e senza dati incoerenti. Quei problemi nascono quando un task può essere interrotto in qualunque punto: con gli **interrupt** ([capitolo 6](../A.03-interrupt/01-interrupt.md)) e con un **RTOS** ([capitolo 8](../A.05-rtos/01-rtos-freertos.md)).

Restano però tre rischi tipici del polling:

- un **evento perso**, perché arriva due volte prima che il destinatario lo controlli;
- un **ritardo**, perché il destinatario se ne accorge solo al proprio turno, nel giro successivo o al suo prossimo periodo;
- un **`loop()` rallentato**, perché un canale pieno o una seriale occupata fanno aspettare chi scrive.

Vediamo come si realizza ciascun canale dello schema del [paragrafo 5.7](#57-progettare-la-comunicazione-un-esempio).

### L’ultimo valore: una variabile con un solo scrittore

```cpp
struct Misura {                      // i valori che devono restare insieme
  int umidita;
  float temperatura;
  unsigned long istante;
};
Misura ultimaMisura;                 // scritta SOLO da taskSensore()

void taskSensore() {                 // ogni 1000 ms
  Misura m;
  m.umidita = map(analogRead(34), 0, 4095, 0, 100);
  m.temperatura = leggiTemperatura();
  m.istante = millis();
  ultimaMisura = m;                  // copia tutta la struttura in una volta
}

void taskDisplay() {                 // ogni 250 ms: legge, non modifica
  Serial.printf("Umidità %d%%  T %.1f °C  (misura di %lu ms fa)\n",
                ultimaMisura.umidita, ultimaMisura.temperatura,
                millis() - ultimaMisura.istante);
}
```

Il display mostra sempre **l’ultima** misura: se è più veloce del sensore la ripete, se è più lento ne salta qualcuna. Va bene, perché al display interessa solo il valore attuale. Raccogliere i valori in una `struct` li tiene **coerenti**: umidità e temperatura vengono sempre dalla stessa lettura. Aggiungere l’istante permette a chi legge di capire se il dato è **vecchio**, per esempio perché il sensore non risponde.

### Un evento: flag o contatore

```cpp
bool richiestaCambioModo = false;    // alzato da taskPulsante(), abbassato da taskModalita()

void taskPulsante() {                // a ogni giro
  if (pulsantePremuto()) richiestaCambioModo = true;
}

void taskModalita() {                // ogni 1000 ms
  if (richiestaCambioModo) {
    richiestaCambioModo = false;     // l'evento è "consumato"
    modoManuale = !modoManuale;
  }
}
```

Il flag ha **un solo scrittore che lo alza** e **un solo consumatore che lo abbassa**. Se però il pulsante viene premuto due volte prima che `taskModalita()` lo controlli, il flag è già alzato e la seconda pressione si perde. Quando ogni evento conta si usa un **contatore**: il produttore fa `eventiInAttesa++`, il consumatore elabora un evento e fa `eventiInAttesa--`, finché arriva a zero.

Conta anche l’**ordine** delle chiamate nel `loop()`. Se `taskModalita()` viene chiamata prima di `taskPulsante()`, vede l’evento solo al giro successivo. Di solito è un ritardo trascurabile, ma in una catena di cinque task chiamati “al contrario” si sommano cinque giri.

### Una sequenza di dati: la coda circolare

Quando nessun dato deve andare perso serve un buffer FIFO. In un super-loop si realizza con un array usato in modo **circolare**: due indici avanzano e, arrivati in fondo, ripartono da zero.

```cpp
const int N = 5;                     // posti del buffer
int buffer[N];
int iScrivi = 0, iLeggi = 0, quanti = 0;

bool inserisci(int valore) {         // produttore: non si blocca mai
  if (quanti == N) return false;     // pieno: il chiamante decide che cosa fare
  buffer[iScrivi] = valore;
  iScrivi = (iScrivi + 1) % N;
  quanti++;
  return true;
}

bool estrai(int &valore) {           // consumatore: non si blocca mai
  if (quanti == 0) return false;     // vuoto: nulla da fare, si prosegue
  valore = buffer[iLeggi];
  iLeggi = (iLeggi + 1) % N;
  quanti--;
  return true;
}

// nel produttore:   if (!inserisci(misura)) persi++;
// nel consumatore:  int v;  if (estrai(v)) elabora(v);
```

Le due funzioni **non aspettano mai**: con il buffer pieno o vuoto restituiscono `false` e il `loop()` prosegue. È la versione non bloccante della coda del [paragrafo 5.4](#54-un-modello-da-ricordare-produttore-e-consumatore). Con il buffer pieno qui si scarta il dato nuovo e lo si conta; in alternativa si può sovrascrivere il più vecchio.

> ⚠️ La coda circolare è sicura perché `inserisci()` ed `estrai()` non si interrompono mai a vicenda. Se il produttore diventa un’**ISR** ([capitolo 6](../A.03-interrupt/01-interrupt.md)), `quanti++` e `quanti--` possono sovrapporsi e il conteggio si rovina: servono una sezione critica oppure due indici, ciascuno scritto da una sola parte, come nel [paragrafo 6.6](../A.03-interrupt/01-interrupt.md#66-la-comunicazione-tra-isr-e-loop).

Un consumatore “lento”, in un super-loop, non può fermarsi 350 ms: bloccherebbe tutto. Lo si scrive come una piccola macchina a stati, con uno stato “occupato fino all’istante *t*” controllato con `millis()`. Le macchine a stati sono l’argomento del [capitolo 7](../A.04-FSM_e_multitasking_cooperativo/01-multitasking-cooperativo-fsm.md).

### Una risorsa condivisa: il custode della seriale

In un super-loop due `Serial.println()` non si mescolano mai, perché una termina prima che parta l’altra. Il problema è un altro: quando il buffer di trasmissione è pieno, `Serial.print()` **aspetta** che si liberi, e a 115200 baud ogni carattere richiede circa 87 µs. Una raffica di righe di log può quindi allungare un giro del `loop()` di parecchi millisecondi.

La soluzione è la stessa del [paragrafo 5.7](#57-progettare-la-comunicazione-un-esempio): un unico **custode**. Gli altri task non scrivono sulla seriale, ma depositano le righe in una coda circolare di stringhe. Il task `taskRegistro()` ne stampa **una per giro**, e solo se `Serial.availableForWrite()` dice che c’è spazio sufficiente: così la stampa non blocca mai il `loop()`.

### Riepilogo

| Canale dello schema | In un super-loop | Rischio da controllare |
| --- | --- | --- |
| Ultimo valore | Variabile o `struct` con un solo scrittore | Dato vecchio: aggiungi l’istante |
| Evento | Flag (un evento alla volta) o contatore (tutti gli eventi) | Eventi persi con il flag; ordine delle chiamate |
| Sequenza di dati | Coda circolare non bloccante | Buffer pieno: dimensionalo e conta i dati persi |
| Risorsa condivisa | Un solo task custode, alimentato da una coda | Il custode non deve mai aspettare |

> 💻 Prova:
> - [`esempi/08_ultimo_valore_e_eventi.ino`](esempi/08_ultimo_valore_e_eventi.ino): una `struct` con un solo scrittore letta dal display, e un pulsante gestito con un flag o, con un `#define`, con un contatore. Premi due volte di seguito e confronta.
> - [`esempi/09_coda_circolare.ino`](esempi/09_coda_circolare.ino): il dimensionamento del [paragrafo 5.4](#54-un-modello-da-ricordare-produttore-e-consumatore) in pratica. Un produttore ogni 100 ms, un consumatore che ogni tanto resta occupato 350 ms; cambia la dimensione del buffer e osserva i dati persi.
> - [`esempi/10_custode_seriale.ino`](esempi/10_custode_seriale.ino): tre task che producono messaggi di log. Con un `#define` scrivono direttamente sulla seriale, altrimenti passano dal custode; confronta il tempo di ciclo massimo.

## Best practice

- **Disegna** task e canali di comunicazione prima di scrivere il codice.
- Ogni variabile condivisa ha **un solo scrittore**.
- Preferisci i **messaggi** alle variabili condivise quando i dati non devono andare persi.
- Ogni risorsa condivisa (seriale, bus, file) ha **un solo custode** oppure è protetta da un mutex.
- Ogni attesa ha un **timeout**: chiediti sempre “e se l’evento non arriva?”.
- Scambia il **minimo indispensabile**: meno dati condivisi, meno errori possibili.
- In un super-loop nessun canale deve **aspettare**: chi scrive in un buffer pieno o legge da un buffer vuoto riceve `false` e prosegue.

## Tip & trick

- Per ogni freccia del disegno chiediti: è un **dato** o un **evento**? Serve **tutta la sequenza** o basta **l’ultimo valore**? Le risposte scelgono quasi da sole lo strumento.
- Dai ai canali nomi che dicono che cosa trasportano (`codaMisure`, `eventoPulsante`), non come sono fatti (`coda1`, `flag2`).
- Annota accanto a ogni coda quanti posti ha e perché: è il primo numero da ricontrollare quando i dati si perdono.
- Conta sempre i dati scartati e l’occupazione massima di ogni coda circolare, e stampali ogni tanto: sono le misure che dicono se il buffer è dimensionato bene.

## Esercizi

1. ★ Per ciascuna interazione indica se si tratta di comunicazione, sincronizzazione o mutua esclusione: *a)* il task del GPS passa la posizione al task della mappa; *b)* due task devono scrivere sulla stessa scheda SD; *c)* il task di invio parte solo quando il Wi-Fi è connesso; *d)* un interrupt avvisa che è arrivato un byte dalla seriale.
2. ★ Trova nella vita quotidiana un esempio di comunicazione **sincrona** e uno di comunicazione **asincrona**, diversi da quelli del testo. Per ciascuno indica dove “aspettano” i messaggi.
3. ★★ Un distributore automatico ha questi task: lettura della tastiera, gettoniera, display, erogazione, registro delle vendite. Disegna lo schema dei task con le frecce e, per ogni freccia, scegli lo strumento più adatto motivando la scelta.
4. ★★ Un sensore produce un campione ogni 50 ms. Il task che li invia in rete ne trasmette uno in 10 ms, ma una volta al minuto deve riconnettersi e resta occupato per 800 ms. Quanti posti deve avere almeno la coda tra i due? Che cosa succederebbe se la trasmissione durasse sempre 60 ms?
5. ★★★ Nello schema del [paragrafo 5.7](#57-progettare-la-comunicazione-un-esempio) il display legge l’ultima misura da una variabile. Descrivi uno scenario in cui il display mostra un valore sbagliato se la misura è formata da due numeri (umidità e temperatura) scritti uno dopo l’altro. Come lo eviteresti con una coda? E con una sezione critica?
6. ★★ Con [`09_coda_circolare.ino`](esempi/09_coda_circolare.ino) trova la dimensione minima del buffer con cui nessun dato va perso, e confrontala con il calcolo del [paragrafo 5.4](#54-un-modello-da-ricordare-produttore-e-consumatore). Poi attiva `CONSUMATORE_LENTO`: perché nessuna dimensione basta più?
7. ★★ Nell’esempio [`08_ultimo_valore_e_eventi.ino`](esempi/08_ultimo_valore_e_eventi.ino) scambia l’ordine di `taskPulsante()` e `taskModalita()` nel `loop()`. Che cosa cambia, e di quanto? Misuralo stampando l’istante della pressione e quello del cambio di modo.
8. ★★★ Riscrivi [`07_irrigazione.ino`](esempi/07_irrigazione.ino) seguendo lo schema del [paragrafo 5.7](#57-progettare-la-comunicazione-un-esempio): coda circolare tra sensore e logica della pompa, `struct` con un solo scrittore per il display, contatore di eventi per il pulsante, custode per la seriale. Per ogni canale scrivi in un commento chi scrive e chi legge.

## Quiz di autovalutazione 5

**5.1** Due task devono scrivere sulla stessa seriale senza che i messaggi si mescolino. Di quale esigenza si tratta?

- A) Comunicazione
- B) Sincronizzazione
- C) Mutua esclusione
- D) Parallelismo

**5.2** Qual è una caratteristica dello scambio di messaggi rispetto alla memoria condivisa?

- A) È sempre più veloce, perché non copia i dati
- B) I task si passano copie dei dati e non scrivono sulle stesse variabili
- C) Non richiede alcuna memoria
- D) Funziona solo tra computer diversi

**5.3** In un super-loop, perché la ricezione di un messaggio deve essere **non bloccante**?

- A) Perché un’attesa bloccante fermerebbe tutte le altre attività del programma
- B) Perché i messaggi bloccanti occupano più memoria
- C) Perché il super-loop non può usare variabili globali
- D) Perché gli interrupt sono disabilitati

**5.4** In un produttore–consumatore il consumatore è **sempre** più lento del produttore. Che cosa succede?

- A) Basta un buffer abbastanza grande per risolvere il problema
- B) Il buffer prima o poi si riempie, qualunque sia la sua dimensione
- C) Il produttore rallenta da solo
- D) Non succede nulla, perché la coda copia i dati

**5.5** Il display ha bisogno solo dell’ultima misura del sensore, non di tutte. Quale strumento è più semplice e adatto?

- A) Una coda molto lunga
- B) Un mutex senza dati
- C) Una variabile condivisa scritta da un solo task
- D) Un semaforo contatore

**5.6** In un super-loop due funzioni chiamate dal `loop()` leggono e scrivono la stessa variabile globale. Può nascere una race condition tra loro?

- A) Sì, sempre: le variabili globali vanno sempre protette
- B) No: ogni funzione termina prima che inizi l’altra; il rischio nasce con gli interrupt o con un RTOS
- C) Solo se la variabile è di tipo `int`
- D) Solo se il `loop()` dura più di 1 ms

<details>
<summary>Soluzioni del quiz</summary>

- **5.1 – C)** Mutua esclusione: la seriale è una risorsa da usare un task alla volta.
- **5.2 – B)** I task si passano copie dei dati e non scrivono sulle stesse variabili.
- **5.3 – A)** Perché un’attesa bloccante fermerebbe tutte le altre attività del programma.
- **5.4 – B)** Il buffer prima o poi si riempie, qualunque sia la sua dimensione: un buffer assorbe i picchi, non una differenza costante di velocità.
- **5.5 – C)** Una variabile condivisa scritta da un solo task.
- **5.6 – B)** No: in un super-loop nessuna funzione può interrompere un’altra a metà. Il rischio nasce quando un task può essere interrotto in qualunque punto, da un’ISR o dallo scheduler di un RTOS.

</details>

---

[← Super-loop e polling](01-polling-e-super-loop.md) · [Indice del modulo](README.md) · [Interrupt →](../A.03-interrupt/01-interrupt.md)
