# Capitolo 14 – Progetto finale: centralina di monitoraggio ambientale con allarme

> [← Progettare, testare e fare debug di sistemi concorrenti](../A.10-progettazione_test_e_debug/01-progettazione-test-debug.md) · [Indice del modulo](README.md) · [Concorrenza nei sistemi embedded: tecniche, pattern e best practice →](02-riepilogo-tecniche-embedded.md)

## Obiettivi

Integrare tutte le tecniche del corso in un progetto reale su ESP32: acquisizione periodica, gestione di eventi urgenti, comunicazione di rete, logging e supervisione.

## 14.1 Specifica

La centralina deve:

1. Misurare **temperatura e umidità** ogni 100 ms (sensore I²C, ad esempio BME280) e **concentrazione di gas** tramite sensore con uscita a soglia collegata a un pin di interrupt.
2. Se la soglia di gas viene superata, attivare **entro 10 ms** un buzzer e un LED di allarme.
3. Mostrare i valori su un **display OLED I²C**, aggiornati due volte al secondo.
4. Inviare le medie ogni 5 secondi a un broker **MQTT** via Wi-Fi.
5. Registrare eventi e misure su **scheda SD**.
6. Consentire il **tacitamento** dell’allarme con un pulsante (con debounce).
7. Riavviarsi automaticamente in caso di blocco di uno dei task (watchdog con supervisore).

### Collegamenti suggeriti (ESP32 DevKit V1)

| Componente | GPIO | Note |
| --- | --- | --- |
| Sensore BME280 e display OLED | SDA 21, SCL 22 | Stesso bus I²C: va protetto con un mutex |
| Uscita digitale del sensore di gas | 33 | Interrupt su fronte di salita |
| LED di allarme | 25 | Il LED rosso del circuito comune |
| Buzzer | 4 | |
| Pulsante di tacitamento | 32 | Verso GND, `INPUT_PULLUP` |
| Scheda SD (bus SPI) | SCK 18, MISO 19, MOSI 23, CS 5 | Sono i pin SPI predefiniti dell’ESP32 |

La scheda SD occupa i GPIO 18, 19 e 23, che negli altri moduli usiamo per i pulsanti e il buzzer: per questo nel progetto finale pulsante e buzzer si spostano sui GPIO 32 e 4. In Wokwi la SD si simula con il componente *microSD card*.

## 14.2 Architettura proposta

| Task | Priorità | Trigger | Core | Note |
| --- | --- | --- | --- | --- |
| Allarme | 4 | Notifica da ISR (soglia gas) e da pulsante | 1 | Scadenza 10 ms; solo azioni sugli attuatori |
| Acquisizione | 3 | Periodico 100 ms (`vTaskDelayUntil`) | 1 | Legge sensori e inserisce nella coda misure |
| Elaborazione | 2 | Coda misure | 1 | Medie, filtri, controllo soglie di temperatura |
| Display | 1 | Periodico 500 ms | 1 | Usa il mutex del bus I²C |
| Comunicazione | 2 | Periodico 5 s + coda | 0 | Wi-Fi e MQTT, gestione riconnessione |
| Logger (gatekeeper) | 1 | Coda log | 0 | Unico task che scrive sulla SD |
| Supervisore | 5 | Periodico 2 s | 1 | Alimenta il watchdog se tutti i task hanno risposto |

**Flusso dei dati**

```
ISR gas ----notifica----> [Allarme] --> buzzer + LED
Pulsante --ISR/notifica-> [Allarme]
[Acquisizione] --coda misure--> [Elaborazione] --coda--> [Comunicazione] --> MQTT
                                       |                          |
                                       +------coda log----------> [Logger] --> SD
[Display] <-- ultimi valori (protetti da mutex) ---
Tutti i task --> bit "vivo" --> [Supervisore] --> watchdog
```

**Risorse condivise**: bus I²C (sensore e display) → mutex con ordine unico; SD → solo il Logger; ultimi valori per il display → struttura protetta da mutex o inviata con coda a lunghezza 1 (*mailbox*).

## 14.3 Fasi di sviluppo consigliate

1. **Tabella di progetto** (come al [paragrafo 13.1](../A.10-progettazione_test_e_debug/01-progettazione-test-debug.md#131-dal-requisito-ai-task-un-metodo-in-sei-passi)) con stime di C, T e D e verifica dell’utilizzazione.
2. **Prototipo bare metal** del solo allarme con interrupt: misura la latenza reale.
3. **Task di acquisizione + elaborazione** con coda; misura jitter e riempimento della coda.
4. Aggiunta del **display** e del mutex I²C; verifica assenza di conflitti.
5. **Comunicazione e logging**; test di disconnessione Wi-Fi e di rimozione della SD.
6. **Supervisore e watchdog**; test con deadlock simulato.
7. **Stress test** e prova di lunga durata (almeno 24 ore).

## 14.4 Criteri di valutazione

- **Correttezza** funzionale rispetto alle specifiche (25%).
- **Rispetto delle scadenze** dimostrato con misure (25%).
- **Qualità dell’architettura** e della documentazione (priorità, comunicazioni, risorse condivise) (20%).
- **Robustezza**: gestione di errori, timeout, watchdog (20%).
- **Test e analisi critica** dei risultati (10%).

## 14.5 Estensioni

- Aggiornamento del firmware via rete (OTA) in un task dedicato.
- Modalità a basso consumo con risveglio da interrupt.
- Interfaccia web locale per leggere i dati.
- Confronto di prestazioni tra la versione RTOS e una versione cooperativa con scheduler a tabella.

## Quiz di autovalutazione 14

**14.1** Perché nel progetto il task Allarme ha la priorità più alta tra quelli applicativi?

- A) Perché è il più frequente
- B) Perché usa più memoria
- C) Perché non comunica con altri task
- D) Perché ha la scadenza più stretta ed è critico per la sicurezza

**14.2** Perché il logging su SD è affidato a un solo task (gatekeeper)?

- A) Perché la SD funziona solo sul core 0
- B) Perché il logger ha la priorità più alta
- C) Per evitare accessi concorrenti alla SD senza dover usare mutex in ogni task
- D) Perché le code non possono contenere stringhe

**14.3** Come dovrebbe interagire l’ISR del sensore di gas con il resto del sistema?

- A) Scrivendo direttamente sul display
- B) Inviando una notifica al task Allarme (elaborazione differita)
- C) Chiamando `delay()` per attendere che il gas diminuisca
- D) Pubblicando il messaggio su MQTT

**14.4** Se la coda tra Acquisizione ed Elaborazione risulta sempre piena, qual è la causa più probabile?

- A) Il consumatore (Elaborazione) è troppo lento rispetto al produttore
- B) Il sensore è difettoso
- C) Il watchdog è disattivato
- D) La coda è stata creata con troppi elementi

<details>
<summary>Soluzioni del quiz</summary>

- **14.1 – D)** Perché ha la scadenza più stretta ed è critico per la sicurezza.
- **14.2 – C)** Per evitare accessi concorrenti alla SD senza dover usare mutex in ogni task.
- **14.3 – B)** Inviando una notifica al task Allarme (elaborazione differita).
- **14.4 – A)** Il consumatore (Elaborazione) è troppo lento rispetto al produttore.

</details>

---

[← Progettare, testare e fare debug di sistemi concorrenti](../A.10-progettazione_test_e_debug/01-progettazione-test-debug.md) · [Indice del modulo](README.md) · [Concorrenza nei sistemi embedded: tecniche, pattern e best practice →](02-riepilogo-tecniche-embedded.md)
