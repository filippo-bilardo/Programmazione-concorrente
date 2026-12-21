# Quiz – I thread in Java: le basi

*Trenta domande a scelta multipla sui due capitoli del modulo 8: che cos’è un thread, che cosa condivide con gli altri thread, quanto costa, come si crea in Java e perché l’ordine dei thread non è prevedibile. Ogni domanda ha una sola risposta corretta.*

> [← Creare i thread](02-creare_i_thread.md) · [Indice](README.md) · [Modulo 9 – Il ciclo di vita dei thread →](../C.02-ciclo_di_vita_dei_thread/README.md)

**Come usarlo**: rispondi a tutte le domande di una parte senza guardare il testo, poi apri le soluzioni. Ogni soluzione indica il paragrafo da ripassare se hai sbagliato.

| Parte | Domande | Capitolo |
| --- | --- | --- |
| 1 | 1–15 | [Dai processi ai thread](01-dai_processi_ai_thread.md) |
| 2 | 16–30 | [Creare i thread](02-creare_i_thread.md) |

---

## Parte 1 – Dai processi ai thread

**1.** Che cos’è un thread?

- A) Un processo figlio creato con `fork()`
- B) Un flusso di esecuzione indipendente all’interno di un processo, che ne condivide la memoria
- C) Un programma salvato su disco, pronto per essere eseguito
- D) Uno dei core del processore

**2.** Quale di questi elementi è **privato** di ciascun thread?

- A) Lo heap
- B) I campi `static`
- C) Lo stack, con le variabili locali e i parametri dei metodi
- D) I file aperti dal processo

**3.** Quale di questi elementi è **condiviso** da tutti i thread di un processo?

- A) Il program counter
- B) Le variabili locali dei metodi
- C) I registri della CPU
- D) Gli oggetti creati con `new`

**4.** Due thread eseguono il metodo `lavora()` passando **lo stesso oggetto** `c`. Quali variabili sono condivise tra i due thread?

```java
class Contatore {
    static int totale = 0;
    int parziale = 0;
}

void lavora(Contatore c) {
    int passi = 10;
    c.parziale += passi;
    Contatore.totale += passi;
}
```

- A) `parziale` e `totale`
- B) Solo `passi`
- C) Solo `totale`
- D) Tutte e tre

**5.** Perché il cambio di contesto tra due thread dello stesso processo è più rapido di quello tra due processi?

- A) Perché i thread non hanno registri da salvare
- B) Perché i thread dello stesso processo girano sempre sullo stesso core
- C) Perché lo spazio di indirizzi resta lo stesso: non si cambia la tabella delle pagine e le cache restano utili
- D) Perché i thread Java non passano dallo scheduler del sistema operativo

**6.** Quale affermazione sul confronto tra thread e processi è corretta?

- A) Un thread che esaurisce la memoria non coinvolge gli altri thread del processo
- B) I thread di un processo comunicano solo tramite pipe e segnali
- C) Ogni thread ha un proprio heap, separato da quello degli altri thread
- D) Creare un thread costa meno che creare un processo, ma un errore grave in un thread può far cadere l’intero processo

**7.** In quale di questi casi conviene usare **processi** separati invece di thread?

- A) Un server che gestisce molte richieste sugli stessi dati in memoria
- B) Un browser che esegue ogni scheda in modo isolato, per sicurezza
- C) Un calcolo su un grande array diviso in quattro parti
- D) Un elaboratore di testi che controlla l’ortografia mentre scrivi

**8.** Su Linux, quale comando mostra i thread di un processo Java in esecuzione?

- A) `ps -T -p <PID>`
- B) `kill -l <PID>`
- C) `ps` senza opzioni
- D) `javac -threads <PID>`

**9.** Tre download durano 1 s, 2 s e 1,5 s. Se ciascuno viene eseguito in un thread separato, quanto dura circa il programma?

- A) 4,5 s
- B) 1,5 s
- C) 0,5 s
- D) 2 s

**10.** Nella domanda precedente il tempo si riduce anche su un computer con **un solo core**. Perché?

- A) Perché i download passano quasi tutto il tempo ad aspettare la rete, e le attese dei tre thread si sovrappongono
- B) Perché il sistema operativo assegna un core virtuale a ogni thread
- C) Perché la JVM comprime i dati scaricati
- D) Non è vero: con un solo core il tempo resta 4,5 s

**11.** Quale di questi **non** è un costo dei thread?

- A) La memoria riservata allo stack di ogni thread
- B) I cambi di contesto, quando i thread sono più dei core
- C) Una copia del codice del programma per ogni thread
- D) Il non determinismo: lo stesso codice può produrre output diversi

**12.** Un programma deve eseguire migliaia di compiti molto brevi. Che cosa conviene fare invece di creare un thread per ogni compito?

- A) Creare un processo per ogni compito con `fork()`
- B) Usare un thread pool oppure, da Java 21, i virtual thread
- C) Chiamare `run()` invece di `start()`
- D) Dichiarare `static` tutti i campi

**13.** Un programma Java non crea nessun thread. Quanti thread ci sono nella JVM mentre è in esecuzione?

- A) Nessuno: i thread esistono solo se li crea il programmatore
- B) Uno solo, il thread `main`
- C) Il thread `main` più alcuni thread di servizio, per esempio `Reference Handler`, `Finalizer` e quelli del garbage collector
- D) Esattamente uno per ogni core del processore

**14.** Un programma con 8 thread gira su un processore con **un solo core**. Come si comporta?

- A) È parallelo ma non concorrente
- B) Non è né concorrente né parallelo
- C) È concorrente e parallelo
- D) È concorrente ma non parallelo

**15.** Un programma concorrente è stato eseguito 100 volte e ha sempre dato il risultato giusto. Che cosa si può concludere?

- A) Che è corretto
- B) Niente di sicuro: gli errori di concorrenza dipendono dai tempi e possono comparire raramente o su un altro computer
- C) Che è corretto solo sui computer con 2 core
- D) Che contiene sicuramente un errore nascosto

<details>
<summary>Soluzioni della parte 1</summary>

- **1 – B)** Un thread è un flusso di esecuzione *dentro* un processo e ne condivide la memoria. Un processo ne contiene almeno uno. ([§ 1.1](01-dai_processi_ai_thread.md#11-un-programma-molte-attività))
- **2 – C)** Ogni thread ha il proprio stack (variabili locali, parametri), il proprio program counter e i propri registri. Heap, campi `static` e file aperti appartengono al processo. ([§ 1.2](01-dai_processi_ai_thread.md#12-che-cosa-condividono-i-thread))
- **3 – D)** Gli oggetti creati con `new`, compresi gli array, stanno nello heap, che è condiviso. Program counter, registri e variabili locali sono privati. ([§ 1.2](01-dai_processi_ai_thread.md#12-che-cosa-condividono-i-thread))
- **4 – A)** `passi` è una variabile locale: ogni thread ne ha una copia sul proprio stack. `parziale` è un campo dell’oggetto `c`, che i due thread condividono; `totale` è `static`, quindi è sempre condiviso. ([§ 1.2](01-dai_processi_ai_thread.md#12-che-cosa-condividono-i-thread))
- **5 – C)** Cambiando thread nello stesso processo lo spazio di indirizzi non cambia: non serve caricare un’altra tabella delle pagine né svuotare il TLB, e i dati in cache restano validi. ([§ 1.3](01-dai_processi_ai_thread.md#13-processi-e-thread-a-confronto))
- **6 – D)** Un thread richiede solo un nuovo stack e poche strutture, ma condivide tutto con gli altri thread: un errore che termina il processo li coinvolge tutti. ([§ 1.3](01-dai_processi_ai_thread.md#13-processi-e-thread-a-confronto))
- **7 – B)** I processi servono quando conta l’**isolamento**: il crash di una scheda non deve far cadere le altre. Negli altri casi le attività lavorano sugli stessi dati e i thread sono la scelta naturale. ([§ 1.3](01-dai_processi_ai_thread.md#13-processi-e-thread-a-confronto))
- **8 – A)** Su Linux ogni thread Java è un thread del kernel; `ps -T -p <PID>` (oppure `top -H`) li elenca. ([§ 1.3](01-dai_processi_ai_thread.md#13-processi-e-thread-a-confronto))
- **9 – D)** Con un thread per download il tempo totale scende dalla *somma* delle durate (4,5 s) alla *più lunga* (2 s). ([§ 1.4](01-dai_processi_ai_thread.md#14-perché-usare-i-thread))
- **10 – A)** Mentre un thread aspetta la rete non usa la CPU, e gli altri possono lavorare. Per questo i thread aiutano anche con un solo core, quando il lavoro è fatto soprattutto di attese. ([§ 1.4](01-dai_processi_ai_thread.md#14-perché-usare-i-thread))
- **11 – C)** Il codice è condiviso da tutti i thread e non viene copiato. Stack, cambi di contesto e non determinismo sono invece costi reali. ([§ 1.5](01-dai_processi_ai_thread.md#15-i-costi))
- **12 – B)** Creare un thread richiede memoria e una chiamata al sistema operativo: per tanti compiti brevi si riusano pochi thread con un pool (modulo 12) o si usano i virtual thread (modulo 9). ([§ 1.5](01-dai_processi_ai_thread.md#15-i-costi))
- **13 – C)** Il codice di `main()` è eseguito dal thread `main`, e accanto a lui la JVM avvia sempre alcuni thread di servizio. Lo mostra l’esempio 02. ([§ 1.6](01-dai_processi_ai_thread.md#16-la-jvm-è-già-multithread))
- **14 – D)** Con un solo core i thread si alternano rapidamente: c’è concorrenza, ma in ogni istante ne gira uno solo, quindi non c’è parallelismo. ([§ 1.7](01-dai_processi_ai_thread.md#17-concorrenza-e-parallelismo-con-i-thread))
- **15 – B)** Gli errori di concorrenza dipendono da come lo scheduler alterna i thread: possono comparire una volta su mille o solo su una macchina con più core. Le prove non bastano a dimostrare che il programma è corretto. ([§ 1.5](01-dai_processi_ai_thread.md#15-i-costi), [Errori frequenti](01-dai_processi_ai_thread.md#errori-frequenti))

</details>

---

## Parte 2 – Creare i thread

**16.** Quando si estende la classe `Thread`, quale metodo si ridefinisce per indicare il codice che il nuovo thread deve eseguire?

- A) `start()`
- B) `main()`
- C) `run()`
- D) `execute()`

**17.** Che cosa succede se si chiama `t.run()` invece di `t.start()`?

- A) Il codice di `run()` è eseguito nel thread corrente e nessun nuovo thread viene creato
- B) Viene creato un nuovo thread, che però resta fermo
- C) Viene lanciata un’eccezione
- D) Il codice di `run()` viene eseguito due volte

**18.** Che cosa succede se si chiama `start()` due volte sullo stesso oggetto `Thread`?

- A) Il thread riparte dall’inizio
- B) La seconda chiamata viene ignorata senza errori
- C) Il codice di `run()` viene eseguito due volte in parallelo
- D) La seconda chiamata lancia `IllegalThreadStateException`

**19.** `lavoro` è un `Runnable` che lavora per 500 ms. Quanto dura circa questo codice, e quale thread esegue il lavoro?

```java
Thread t1 = new Thread(lavoro);
Thread t2 = new Thread(lavoro);
t1.run();
t2.run();
```

- A) Circa 0,5 s; il lavoro è eseguito da due nuovi thread
- B) Circa 1 s; il lavoro è eseguito tutto dal thread `main`
- C) Circa 0,5 s; il lavoro è eseguito tutto dal thread `main`
- D) Circa 1 s; il lavoro è eseguito da due nuovi thread, uno dopo l’altro

**20.** Perché implementare `Runnable` è il modo consigliato per scrivere il codice di un thread?

- A) Perché un `Runnable` è più veloce di una sottoclasse di `Thread`
- B) Perché separa il compito dal thread che lo esegue e lascia la classe libera di estendere un’altra classe
- C) Perché un `Runnable` non ha bisogno di `start()`
- D) Perché i thread creati con un `Runnable` hanno una priorità più alta

**21.** Nel metodo `run()` di una classe che implementa `Runnable`, come si ottiene il nome del thread che lo sta eseguendo?

- A) `getName()`
- B) `this.getName()`
- C) `Thread.currentThread().getName()`
- D) `Runnable.getName()`

**22.** La classe `Sensore` deve diventare il compito di un thread. Perché non può estendere `Thread`?

```java
class Sensore extends Dispositivo implements Runnable {
    @Override
    public void run() { /* legge il sensore */ }
}
```

- A) Perché Java non permette a una classe di estendere più di una classe
- B) Perché `Runnable` e `Thread` non si possono usare nello stesso programma
- C) Perché una classe che estende `Thread` non può avere campi
- D) Perché `Dispositivo` dovrebbe a sua volta implementare `Runnable`

**23.** Che cosa succede con questo codice?

```java
for (int i = 0; i < 3; i++) {
    new Thread(() -> System.out.println(i)).start();
}
```

- A) Stampa `0`, `1`, `2` sempre in quest’ordine
- B) Stampa tre volte `3`
- C) Non compila: la lambda usa `i`, che non è effettivamente final
- D) Stampa `0`, `1`, `2` in un ordine qualsiasi

**24.** In quale caso si usa ancora una **classe anonima** invece di una lambda?

- A) Quando il compito è breve
- B) Quando il compito va passato a un thread pool
- C) Quando il compito deve usare una variabile locale che cambia
- D) Quando il compito deve avere campi propri (uno stato) o più di un metodo

**25.** Perché al posto di un oggetto `Runnable` si può scrivere una lambda?

- A) Perché ogni lambda crea automaticamente un nuovo thread
- B) Perché `Runnable` è un’interfaccia funzionale: ha un solo metodo astratto, `run()`
- C) Perché le lambda sono sottoclassi di `Thread`
- D) Perché da Java 8 `Runnable` è una classe astratta

**26.** `a` e `b` sono due thread che contano fino a 5. Senza contare i thread di servizio della JVM, quanti thread eseguono il codice del programma subito dopo queste righe del `main`?

```java
a.start();
b.start();
```

- A) 1
- B) 2
- C) 3
- D) 4

**27.** Nell’esempio 04 due thread stampano cinque numeri ciascuno, senza pause, e l’output esce quasi sempre **a blocchi** (prima tutte le righe di un thread, poi quelle dell’altro). Perché?

- A) Perché la JVM esegue sempre un thread alla volta, nell’ordine in cui sono stati avviati
- B) Perché `println` blocca gli altri thread finché il thread corrente non termina
- C) Perché il secondo thread aspetta automaticamente che il primo finisca
- D) Perché cinque stampe richiedono meno tempo dell’avvio di un thread, quindi le vite dei due thread quasi non si sovrappongono

**28.** Nell’esempio 05 i due thread eseguono un ciclo vuoto di circa un miliardo di giri dopo ogni stampa, e l’output si **alterna** (`A: 1`, `B: 1`, `A: 2`…). Perché?

- A) Perché il ciclo vuoto tiene i thread occupati abbastanza a lungo da farli lavorare nello stesso momento, in parallelo o a turno, e le stampe si intrecciano
- B) Perché il ciclo vuoto sincronizza i due thread
- C) Perché lo scheduler esegue sempre i thread a turni di una stampa ciascuno
- D) Perché il ciclo vuoto obbliga la JVM a usare un solo core

**29.** Perché il ciclo vuoto dell’esempio 05 **non** è un buon modo per mettere in pausa un thread?

- A) Perché non compila con Java 21
- B) Perché blocca anche tutti gli altri thread del programma
- C) Perché termina il thread prima del tempo
- D) Perché è un’attesa attiva: consuma CPU, la durata cambia da un computer all’altro e il compilatore JIT potrebbe eliminarlo

**30.** Quale regola vale per un programma concorrente corretto?

- A) Non deve mai contare su un ordine particolare tra le istruzioni di thread diversi: se l’ordine conta, va imposto esplicitamente
- B) Deve avviare i thread nell’ordine in cui vuole che stampino
- C) Deve usare sempre cicli vuoti per alternare i thread
- D) Deve creare tanti thread quanti sono i core

<details>
<summary>Soluzioni della parte 2</summary>

- **16 – C)** Il codice del thread va in `run()`. `start()` è il metodo che si chiama per avviare il thread e non si ridefinisce. ([§ 2.1](02-creare_i_thread.md#21-primo-modo-estendere-thread))
- **17 – A)** `run()` è un metodo come gli altri: chiamato direttamente gira nel thread corrente, in sequenza. Solo `start()` crea un nuovo thread. ([§ 2.5](02-creare_i_thread.md#25-start-non-è-run))
- **18 – D)** Un thread si avvia una sola volta. Per ripetere il lavoro si crea un nuovo oggetto `Thread`. ([§ 2.5](02-creare_i_thread.md#25-start-non-è-run))
- **19 – B)** Con `run()` non nasce nessun thread: i due lavori sono eseguiti dal `main` uno dopo l’altro e durano 0,5 + 0,5 s. Con `start()` durerebbero circa 0,5 s. È l’esempio 08. ([§ 2.5](02-creare_i_thread.md#25-start-non-è-run))
- **20 – B)** Il `Runnable` rappresenta *che cosa* fare, il `Thread` *come* eseguirlo. La classe resta libera di estenderne un’altra e lo stesso compito si può passare a più thread o a un thread pool. ([§ 2.2](02-creare_i_thread.md#22-secondo-modo-implementare-runnable))
- **21 – C)** Un `Runnable` non è un `Thread` e non ha il metodo `getName()`: il thread che lo esegue si ottiene con `Thread.currentThread()`. ([§ 2.2](02-creare_i_thread.md#22-secondo-modo-implementare-runnable))
- **22 – A)** `Sensore` estende già `Dispositivo`, e Java non ha l’ereditarietà multipla tra classi. Implementare `Runnable` è la soluzione. È l’esercizio 08. ([§ 2.2](02-creare_i_thread.md#22-secondo-modo-implementare-runnable))
- **23 – C)** Una lambda può usare solo variabili locali effettivamente final, e `i` cambia a ogni giro. Si copia il valore in una variabile final: `final int id = i;`. ([§ 2.4](02-creare_i_thread.md#24-quarto-modo-lambda-e-method-reference))
- **24 – D)** Una lambda non ha campi propri e implementa un solo metodo. La classe anonima serve quando il compito ha uno stato o più metodi, o quando si estende una classe come `Thread`. ([§ 2.3](02-creare_i_thread.md#23-terzo-modo-classe-anonima))
- **25 – B)** Una lambda può prendere il posto di qualsiasi interfaccia funzionale, cioè con un solo metodo astratto. La lambda definisce il compito; il thread va comunque creato e avviato con `start()`. ([§ 2.4](02-creare_i_thread.md#24-quarto-modo-lambda-e-method-reference))
- **26 – C)** Dopo i due `start()` avanzano insieme tre thread: `main`, `A` e `B`. ([§ 2.1](02-creare_i_thread.md#21-primo-modo-estendere-thread))
- **27 – D)** I thread sono davvero concorrenti, ma il lavoro di ciascuno dura pochi microsecondi, meno del tempo che serve per creare e avviare l’altro thread. ([Output a blocchi o alternato?](02-creare_i_thread.md#output-a-blocchi-o-alternato))
- **28 – A)** Ora ogni thread lavora per qualche secondo: i due thread sono in esecuzione nello stesso momento (su più core in parallelo, su un core a turno) e procedono più o meno alla stessa velocità. ([Output a blocchi o alternato?](02-creare_i_thread.md#output-a-blocchi-o-alternato))
- **29 – D)** Il ciclo vuoto occupa il 100% di un core senza fare nulla di utile. Per una pausa si usa `Thread.sleep()`, che non consuma CPU (esempio 06 e modulo 9). ([Output a blocchi o alternato?](02-creare_i_thread.md#output-a-blocchi-o-alternato))
- **30 – A)** L’ordine dipende dalla durata del lavoro, dal numero di core, dal carico e dallo scheduler. Se conta, si impone con gli strumenti dei moduli 9 e 10, per esempio `join()`. ([Output a blocchi o alternato?](02-creare_i_thread.md#output-a-blocchi-o-alternato))

</details>

---

[← Creare i thread](02-creare_i_thread.md) · [Indice](README.md) · [Modulo 9 – Il ciclo di vita dei thread →](../C.02-ciclo_di_vita_dei_thread/README.md)
