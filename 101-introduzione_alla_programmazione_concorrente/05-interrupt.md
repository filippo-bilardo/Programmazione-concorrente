# Capitolo 5 – Interrupt

> [← Super-loop e polling](04-polling-e-super-loop.md) · [Indice](README.md) · [Multitasking cooperativo e macchine a stati →](06-multitasking-cooperativo-fsm.md)

## Obiettivi

- Spiegare come funziona un interrupt a livello hardware e software.
- Scrivere ISR corrette e brevi.
- Condividere dati tra ISR e programma principale senza errori.

## 5.1 Il meccanismo

Un **interrupt** è un segnale hardware che chiede alla CPU di sospendere ciò che sta facendo per eseguire subito una routine di servizio (ISR). Al termine la CPU riprende dal punto in cui era stata interrotta.

Sequenza tipica:

1. Si verifica l’evento (fronte su un pin, overflow di un timer, byte ricevuto, conversione ADC completata).
2. La periferica alza una **richiesta di interrupt**.
3. La CPU termina l’istruzione in corso e **salva il contesto** (program counter, flag, registri).
4. Salta all’indirizzo indicato dalla **tabella dei vettori**.
5. Esegue l’ISR.
6. Ripristina il contesto e prosegue il programma.

Il tempo tra i punti 1 e 5 è la **latenza di interrupt**: di norma da pochi cicli di clock a qualche microsecondo, molto meno del polling.

Nei core ARM Cortex-M il controller **NVIC** gestisce priorità e annidamento (*nesting*): un interrupt a priorità più alta può interrompere un’ISR a priorità più bassa. Sugli AVR di default durante un’ISR gli altri interrupt sono disabilitati.

```
Programma principale  ███████████▌          ▐████████████
                                 │          │
ISR                              ▐██████████▌
                                 ↑          ↑
                     evento: salva contesto  ripristina contesto e riprende
```

### Sorgenti di interrupt su Arduino Uno (ATmega328P)

| Sorgente | Quando scatta | Uso tipico |
| --- | --- | --- |
| **INT0 / INT1** (pin 2 e 3) | Fronte o livello sul pin | Pulsanti, encoder, sensori con uscita digitale |
| **Pin change** (PCINT, quasi tutti i pin) | Qualsiasi cambio su un gruppo di pin | Più ingressi quando INT0/INT1 non bastano |
| **Timer 0, 1, 2** | Overflow o confronto con un valore | Attività periodiche, PWM, `millis()` (usa il Timer 0) |
| **USART** | Byte ricevuto, buffer di trasmissione vuoto | La `Serial` di Arduino li usa internamente |
| **ADC** | Conversione completata | Campionamento senza attendere |
| **Watchdog** | Scadenza del watchdog | Risveglio periodico dallo sleep, reset di sicurezza |

Con `attachInterrupt(digitalPinToInterrupt(pin), isr, modo)` si sceglie **quando** scatta un interrupt esterno:

| Modo | Scatta quando il pin… |
| --- | --- |
| `LOW` | è a livello basso (continua a scattare finché resta basso) |
| `CHANGE` | cambia, in entrambe le direzioni |
| `RISING` | passa da LOW a HIGH |
| `FALLING` | passa da HIGH a LOW (pressione di un pulsante con `INPUT_PULLUP`) |

## 5.2 Primo esempio: pulsante con interrupt

```cpp
const uint8_t LED = 13;
const uint8_t BTN = 2;           // pin con supporto interrupt (INT0 su Uno)

volatile bool pulsanteSegnalato = false;
volatile unsigned long ultimoIrq = 0;

void isrPulsante() {             // ISR: brevissima!
  unsigned long t = millis();
  if (t - ultimoIrq > 50) {      // debounce software
    pulsanteSegnalato = true;
    ultimoIrq = t;
  }
}

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(BTN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN), isrPulsante, FALLING);
}

void loop() {
  if (pulsanteSegnalato) {       // elaborazione "differita" nel loop
    pulsanteSegnalato = false;
    digitalWrite(LED, !digitalRead(LED));
  }
  // altre attività non bloccanti...
}
```

Nota il pattern **ISR breve + elaborazione differita**: l’ISR si limita a segnalare l’evento, il lavoro vero si fa fuori.

## 5.3 Regole d’oro per scrivere ISR

1. **Breve e veloce**: pochi microsecondi, niente cicli lunghi.
2. **Niente `delay()`**, niente `Serial.print()` lunghi, niente allocazione dinamica, niente funzioni bloccanti.
3. **`volatile`** per ogni variabile condivisa con il resto del programma, perché il compilatore non la ottimizzi tenendola in un registro.
4. **Atomicità**: le variabili più larghe del dato nativo della CPU (es. 16 o 32 bit su AVR a 8 bit) vengono lette in più istruzioni e un’ISR potrebbe intervenire a metà.
5. Su ESP32 le ISR vanno marcate `IRAM_ATTR` e non devono usare funzioni non presenti in IRAM.

## 5.4 Sezioni critiche e dati condivisi

```cpp
volatile uint32_t impulsi = 0;

void isrContatore() { impulsi++; }

uint32_t leggiImpulsi() {
  noInterrupts();                 // inizio sezione critica
  uint32_t copia = impulsi;       // lettura coerente di 4 byte
  interrupts();                   // fine sezione critica
  return copia;
}
```

Senza `noInterrupts()`, su un AVR a 8 bit l’ISR potrebbe incrementare il contatore *tra* la lettura di un byte e quella del successivo, producendo un valore mai esistito. Se il contatore passa da 255 (`0x00FF`) a 256 (`0x0100`) proprio durante la lettura, il programma può leggere **511** (`0x01FF`, byte basso vecchio e byte alto nuovo) oppure **0** (`0x0000`, il contrario). Il problema dell’atomicità è approfondito nel [capitolo 9](09-problemi-della-concorrenza.md#92-atomicità).

## 5.5 Interrupt da timer: attività periodiche precise

Per ottenere periodi esatti si usa un **timer hardware** che genera un interrupt a intervalli regolari (ad esempio 1 ms). L’ISR incrementa un contatore o segnala al loop che è scaduto un “tick”; il programma principale esegue l’attività.

```cpp
volatile bool tick1ms = false;
// ISR agganciata al timer configurato per 1 ms (dipende dalla piattaforma)
void isrTimer() { tick1ms = true; }

void loop() {
  if (tick1ms) {
    tick1ms = false;
    // attività da eseguire ogni millisecondo
  }
}
```

Il tick periodico è anche la base di funzionamento dello scheduler di un RTOS (capitolo 7).

> 💻 Prova:
> - [`esempi/03_led_interrupt_essenziale.ino`](esempi/03_led_interrupt_essenziale.ino): un solo interrupt da timer ogni 100 ms, un contatore di tick decide quali LED commutare (200, 500 e 1000 ms). Il `loop()` è vuoto.
> - [`esempi/03_led_interrupt.ino`](esempi/03_led_interrupt.ino): la stessa idea, commentata in dettaglio, con la libreria TimerOne.
> - [`esempi/03_interrupt_task_separati.ino`](esempi/03_interrupt_task_separati.ino): **due** ISR (timer e pulsante) che si limitano ad alzare un flag; il `loop()` copia e azzera i flag in una sezione critica e poi esegue i task. È il pattern “ISR breve + elaborazione differita” completo, con debounce non bloccante.

Nell’esempio essenziale il lavoro (commutare i LED) è fatto direttamente nell’ISR: va bene perché è brevissimo. Appena il lavoro cresce, si passa al modello del terzo esempio.

## 5.6 Polling o interrupt?

| Criterio | Polling | Interrupt |
| --- | --- | --- |
| Latenza | Dipende dal ciclo | Molto bassa e prevedibile |
| Uso della CPU | Continuo, anche senza eventi | Solo quando serve; la CPU può dormire |
| Complessità | Bassa | Maggiore: dati condivisi, priorità |
| Debug | Semplice | Più difficile (comportamento asincrono) |
| Adatto a | Eventi lenti e non critici | Eventi rapidi, urgenti o rari |

Analogie utili: il polling è come aprire la cassetta delle lettere ogni ora per vedere se c’è posta, l’interrupt è il postino che suona il campanello. Il cuoco che controlla la carne ogni 5 minuti fa polling, il timer del forno che suona è un interrupt.

Spesso la soluzione migliore è **ibrida**: interrupt per catturare l’evento, polling/loop o task per elaborarlo.

## Best practice

- ISR corte; il lavoro pesante in `loop()` o in un task.
- Dichiara `volatile` e proteggi con sezioni critiche brevi ogni variabile condivisa.
- Preferisci passare **eventi** (flag, code, notifiche) piuttosto che condividere molte variabili.
- Documenta per ogni ISR: sorgente, priorità, tempo massimo di esecuzione, dati condivisi.

## Tip & trick

- Per misurare la durata di un’ISR, alza un pin all’ingresso e abbassalo all’uscita, poi osservalo con l’oscilloscopio.
- Un `millis()` letto dentro un’ISR non avanza durante l’ISR stessa: non usarlo per attese.
- Le sezioni critiche lunghe peggiorano la latenza di *tutti* gli altri interrupt: rendile più brevi possibile.

## Esercizi

1. ★ Cambia l’esempio 5.2 in modo che ogni pressione commuti un LED e incrementi un contatore stampato sulla seriale dal `loop()`.
2. ★★ Misura con un pin di debug la durata dell’ISR del contatore e confrontala con quella di un’ISR che chiama `Serial.println()`. Commenta il risultato.
3. ★★ Usa l’interrupt per contare gli impulsi di un sensore a effetto Hall e calcola i giri al minuto nel `loop()` ogni secondo.
4. ★★★ Implementa un buffer circolare riempito da un’ISR (ad esempio dati seriali) e svuotato dal `loop()`. Dove servono le sezioni critiche?

## Quiz di autovalutazione 5

**5.1** Come va dichiarata una variabile condivisa tra ISR e programma principale?

- A) `static`
- B) `volatile`
- C) `const`
- D) `register`

**5.2** Quale operazione va evitata dentro un’ISR?

- A) Chiamare `delay()` o stampare lunghe stringhe sulla seriale
- B) Impostare un flag
- C) Incrementare un contatore
- D) Registrare l’istante dell’evento

**5.3** Perché la lettura di un contatore a 32 bit su un AVR a 8 bit richiede una sezione critica?

- A) Perché `volatile` non funziona su AVR
- B) Perché il contatore potrebbe superare 32 bit
- C) Perché la lettura richiede più istruzioni e l’ISR potrebbe interromperla a metà
- D) Perché gli interrupt non possono modificare variabili globali

**5.4** Che cosa significa “elaborazione differita” (*deferred processing*)?

- A) Ritardare l’avvio del programma
- B) Eseguire l’ISR dopo un `delay()`
- C) Disabilitare gli interrupt fino alla fine del ciclo
- D) L’ISR segnala l’evento e il lavoro pesante è svolto fuori dall’ISR, nel loop o in un task

---

[← Super-loop e polling](04-polling-e-super-loop.md) · [Indice](README.md) · [Multitasking cooperativo e macchine a stati →](06-multitasking-cooperativo-fsm.md)
