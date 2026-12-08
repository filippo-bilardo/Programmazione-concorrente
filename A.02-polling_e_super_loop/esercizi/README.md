# A.02 – Esercitazione: super-loop e polling

Otto esercizi di laboratorio, numerati da 01 a 08, sul [capitolo 4](../01-polling-e-super-loop.md), in ordine di difficoltà: ★ base, ★★ intermedio, ★★★ avanzato. Si aggiungono agli [esercizi del capitolo](../01-polling-e-super-loop.md#esercizi).

**Regole valide per tutti gli esercizi**

- Scheda **ESP32 DevKit V1** (o [Wokwi](../../A.01-introduzione_alla_programmazione_concorrente/esempi/WOKWI_SETUP.md)), circuito comune: LED sui GPIO 25, 26, 27; pulsanti BTN1 e BTN2 sui GPIO 18 e 19 verso GND con `INPUT_PULLUP`; potenziometro sul GPIO 34; buzzer sul GPIO 23.
- **Niente `delay()`** e niente `while` di attesa, salvo dove il testo lo chiede esplicitamente: tutte le attività usano `millis()` e devono restare reattive.
- Ogni pulsante va letto **con debounce** ([paragrafo 4.4](../01-polling-e-super-loop.md#44-il-debounce-del-pulsante)).
- Monitor seriale a **115200 baud**.
- Gli esempi di riferimento sono nella cartella [`esempi/`](../esempi/) del modulo.

| N. | Esercizio | Livello | Concetti |
| --- | --- | --- | --- |
| 01 | [Semaforo pedonale](#esercizio-01--semaforo-pedonale) | ★ | Fasi temporizzate, evento registrato durante l’attesa |
| 02 | [Dimmer e lampeggio](#esercizio-02--dimmer-e-lampeggio) | ★ | Due attività periodiche, ADC a 12 bit, PWM |
| 03 | [Trova le istruzioni bloccanti](#esercizio-03--trova-le-istruzioni-bloccanti) | ★ | Codice bloccante nascosto, tempo di ciclo |
| 04 | [Pressione breve o lunga](#esercizio-04--pressione-breve-o-lunga) | ★★ | Durata di un evento misurata con `millis()` |
| 05 | [Cronometro](#esercizio-05--cronometro) | ★★ | Stato, due pulsanti, stampa periodica |
| 06 | [Comandi seriali](#esercizio-06--comandi-seriali) | ★★ | Lettura non bloccante della seriale, parsing |
| 07 | [Gioco dei riflessi](#esercizio-07--gioco-dei-riflessi) | ★★★ | Tempi casuali, fasi, misura della reazione |
| 08 | [Piccolo datalogger](#esercizio-08--piccolo-datalogger) | ★★★ | Media mobile, isteresi, statistiche, tempo di ciclo |

---

## Esercizio 01 – Semaforo pedonale

★ · *Concetti: fasi temporizzate, evento registrato durante l’attesa*

Il LED verde (GPIO 26), il LED giallo (usa il LED blu, GPIO 27) e il LED rosso (GPIO 25) simulano un semaforo per le auto:

- verde 5 s, giallo 2 s, rosso 5 s, poi di nuovo verde;
- BTN1 è la **chiamata pedonale**: se viene premuto durante il verde, il verde si accorcia e dopo **1 s** dalla pressione si passa al giallo;
- una pressione durante il giallo o il rosso viene **ricordata** e accorcia il verde successivo;
- a ogni cambio di fase stampa sul monitor seriale il nome della fase e l’istante.

**Verifica**: premi BTN1 a metà del verde (il giallo deve arrivare dopo 1 s) e poi durante il rosso (il verde successivo deve durare 1 s). Il pulsante deve essere registrato **subito**, anche se la fase dura ancora a lungo.

---

## Esercizio 02 – Dimmer e lampeggio

★ · *Concetti: due attività periodiche indipendenti, ADC a 12 bit, PWM*

- Ogni **20 ms** leggi il potenziometro (valori da 0 a 4095) e regola la luminosità del LED1 (GPIO 25) con `analogWrite()` (valori da 0 a 255).
- Il LED2 (GPIO 26) lampeggia con periodo fisso di **400 ms**, qualunque cosa succeda al potenziometro.
- Ogni **1 s** stampa il valore letto e la luminosità in percentuale.

**Verifica**: muovendo il potenziometro la luminosità cambia senza scatti e il lampeggio del LED2 non rallenta mai.

**Domanda**: perché leggere il potenziometro ogni 20 ms e non a ogni giro del `loop()`? Che cosa cambierebbe a leggerlo ogni 500 ms?

---

## Esercizio 03 – Trova le istruzioni bloccanti

★ · *Concetti: codice bloccante nascosto, tempo di ciclo*

Parti dallo sketch [`materiale/03_sketch_lento.ino`](materiale/03_sketch_lento.ino). Funziona, ma il `loop()` stampa la propria durata e i numeri non sono buoni.

1. Carica lo sketch e annota la **durata del giro** nelle situazioni seguenti: nessuna azione; pulsante premuto e subito rilasciato; pulsante tenuto premuto per 3 s; invio del comando `reset` dal monitor seriale.
2. Elenca **tutte** le istruzioni bloccanti dello sketch, comprese quelle “nascoste” ([paragrafo 4.2](../01-polling-e-super-loop.md#42-il-problema-del-codice-bloccante)).
3. Eliminale **una alla volta**, ricaricando lo sketch dopo ogni modifica, e compila una tabella:

| Modifica | Durata del giro prima | Durata del giro dopo | Che cosa migliora |
| --- | --- | --- | --- |
| … | … | … | … |

**Verifica**: alla fine il giro deve durare meno di **1 ms** in tutte le situazioni, e il comportamento visibile (lampeggio, stampe, pulsante, comando `reset`) deve restare quello di prima.

---

## Esercizio 04 – Pressione breve o lunga

★★ · *Concetti: durata di un evento misurata con `millis()`*

Lo stesso pulsante BTN1 fa due cose diverse a seconda di quanto resta premuto:

- **pressione breve** (meno di 0,5 s): accende o spegne il LED1 (GPIO 25);
- **pressione lunga** (più di 1 s): attiva o disattiva il **lampeggio veloce** del LED2 (GPIO 26), con periodo di 100 ms;
- una pressione tra 0,5 e 1 s viene **ignorata**;
- la pressione lunga deve agire **appena** si supera 1 s, senza aspettare il rilascio.

Stampa sul monitor seriale il tipo di pressione riconosciuto e la sua durata.

**Verifica**: mentre tieni premuto il pulsante il LED2, se attivo, continua a lampeggiare regolarmente.

---

## Esercizio 05 – Cronometro

★★ · *Concetti: stato, due pulsanti, stampa periodica*

- **BTN1**: avvia il cronometro; se è in corso lo ferma; se è fermo lo fa ripartire dal tempo raggiunto.
- **BTN2**: azzera il cronometro, ma solo quando è fermo.
- Mentre il cronometro è in corso, ogni **100 ms** stampa il tempo nel formato `mm:ss.cc` (minuti, secondi, centesimi).
- Il LED1 (GPIO 25) resta acceso mentre il cronometro è in corso.

**Verifica**: confronta il cronometro con quello del telefono per almeno un minuto. La differenza deve restare sotto 0,1 s.

**Domanda**: perché il tempo va calcolato come differenza tra `millis()` e l’istante di avvio, invece di sommare 100 ms a ogni stampa?

---

## Esercizio 06 – Comandi seriali

★★ · *Concetti: lettura non bloccante della seriale, parsing*

I tre LED lampeggiano con periodi iniziali di 500, 300 e 700 ms. Dal monitor seriale si possono inviare i comandi:

| Comando | Effetto |
| --- | --- |
| `periodo <led> <ms>` | Cambia il periodo del LED indicato (1, 2 o 3), da 50 a 5000 ms |
| `ferma <led>` | Spegne il LED e ne ferma il lampeggio |
| `avvia <led>` | Fa ripartire il lampeggio |
| `stato` | Stampa periodo e stato dei tre LED |

- I caratteri si leggono **uno alla volta** con `Serial.available()` e `Serial.read()`, come nell’esempio [`05_seriale_non_bloccante.ino`](../esempi/05_seriale_non_bloccante.ino).
- I comandi sbagliati o con valori fuori intervallo producono un messaggio di errore chiaro.

**Verifica**: mentre scrivi e invii i comandi, il lampeggio non si ferma mai, nemmeno per un istante.

---

## Esercizio 07 – Gioco dei riflessi

★★★ · *Concetti: tempi casuali, fasi, misura della reazione*

1. Il gioco parte premendo BTN1: il LED1 (GPIO 25) si spegne.
2. Dopo un tempo **casuale** tra 2 e 5 s (`random(2000, 5001)`) si accende il LED2 (GPIO 26).
3. Il giocatore deve premere BTN1 il più presto possibile: lo sketch stampa il **tempo di reazione** in millisecondi.
4. Se il giocatore preme **prima** che il LED2 si accenda, il tentativo è nullo: il buzzer (GPIO 23) suona per 300 ms e il LED3 (GPIO 27) lampeggia tre volte.
5. Lo sketch tiene il **record** della sessione e lo stampa a ogni nuovo record. Se non si preme entro 2 s, il tentativo è perso.
6. Il LED1 lampeggia lentamente quando il gioco è in attesa di una nuova partita.

Disegna **prima** il diagramma delle fasi (attesa, conto alla rovescia, reazione, risultato) e scrivi accanto a ogni freccia l’evento che la fa scattare.

**Verifica**: misura i tuoi tempi di reazione per dieci tentativi. Dato che il pulsante è letto in polling, di quanto può sbagliare la misura? Calcolalo con il tempo di ciclo del tuo `loop()`.

---

## Esercizio 08 – Piccolo datalogger

★★★ · *Concetti: media mobile, isteresi, statistiche, tempo di ciclo*

Il potenziometro simula un sensore di temperatura: 0–4095 diventa 0–50 °C.

- Ogni **200 ms** acquisisci un campione e calcola la **media mobile** degli ultimi 10 campioni (usa un array circolare).
- **Allarme con isteresi**: se la media supera la soglia alta (iniziale 35 °C) accendi il LED1 (GPIO 25) e fai suonare brevemente il buzzer; spegni l’allarme solo quando la media scende sotto la soglia bassa (iniziale 30 °C).
- Ogni **5 s** stampa minimo, massimo e media dei campioni dei 5 s precedenti, poi azzera le statistiche.
- Comandi seriali non bloccanti: `soglie <bassa> <alta>` (con bassa < alta) e `stato`.
- Ogni 5 s stampa anche il **tempo di ciclo massimo** del `loop()` (vedi l’esempio [`04_tempo_di_ciclo.ino`](../esempi/04_tempo_di_ciclo.ino)).

**Verifica**: il tempo di ciclo massimo resta sotto **1 ms**, escluso il giro in cui si stampano le statistiche. Spiega perché proprio quel giro è più lungo e come lo potresti accorciare.

---

## Consegna

Per ogni esercizio consegna lo sketch commentato e, dove richiesto, le risposte alle domande e le tabelle di misura. Per gli esercizi 07 e 08 allega anche il diagramma delle fasi o lo schema delle attività con i loro periodi.

---

[Indice del modulo A.02](../README.md) · [Capitolo 4 – Super-loop e polling](../01-polling-e-super-loop.md)
