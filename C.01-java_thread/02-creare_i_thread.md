# Capitolo 2 – Creare i thread

*In Java il codice di un thread si può scrivere in quattro modi: estendendo `Thread`, implementando `Runnable`, con una classe anonima o con una lambda. Il capitolo li presenta uno alla volta, con esempi, vantaggi e svantaggi, e chiarisce la differenza fondamentale tra `start()` e `run()`.*

> [← Dai processi ai thread](01-dai_processi_ai_thread.md) · [Indice](README.md) · [Quiz →](03-quiz.md)

## Obiettivi

- Creare thread estendendo `Thread`, implementando `Runnable`, con una classe anonima e con le lambda.
- Confrontare i quattro modi e scegliere quello adatto.
- Spiegare perché l’output di più thread cambia da un’esecuzione all’altra.
- Spiegare la differenza tra `start()` e `run()`.

---

## Introduzione

In Java, esistono principalmente due modi per creare e avviare un thread:

1. Estendere la classe `Thread`
2. Implementare l'interfaccia `Runnable`

Entrambi gli approcci hanno i loro vantaggi e svantaggi. In questo capitolo, esploreremo entrambi i metodi e vedremo anche come utilizzare le classi anonime e le espressioni lambda (introdotte in Java 8) per creare thread in modo più conciso.

## 2.1 Primo modo: estendere `Thread`

Si crea una sottoclasse di `java.lang.Thread` e si ridefinisce il metodo `run()`, che contiene il codice da eseguire nel nuovo thread.

### Esempio Base

```java
public class MioThread extends Thread {
    @Override
    public void run() {
        System.out.println("Il thread è in esecuzione!");
        // Codice da eseguire nel thread
    }
}
 
public class TestCreazioneThread {
    public static void main(String[] args) {
        MioThread thread = new MioThread();
        thread.start(); // Avvia il thread
    }
}
```

- Il metodo `run()` contiene il codice che verrà eseguito nel nuovo thread
- Il metodo `start()` avvia effettivamente il thread, creando un nuovo thread di esecuzione
- **Non chiamare direttamente** il metodo `run()`, altrimenti il codice verrà eseguito nel thread corrente
- Ogni oggetto `Thread` può essere avviato una sola volta
  
### Altro Esempio

```java
class ContaFinoA extends Thread {
    private final int fino;

    ContaFinoA(String nome, int fino) {
        super(nome);                         // nome del thread
        this.fino = fino;
    }

    @Override
    public void run() {                      // il "main" del nuovo thread
        for (int i = 1; i <= fino; i++) {
            System.out.println(getName() + " conta " + i);
        }
    }
}

// nel main:
ContaFinoA a = new ContaFinoA("A", 5);
ContaFinoA b = new ContaFinoA("B", 5);
a.start();                                   // avvia il thread A
b.start();                                   // avvia il thread B
```

Output possibile:

```
B conta 1
B conta 2
B conta 3
B conta 4
B conta 5
A conta 1
A conta 2
A conta 3
A conta 4
A conta 5
```

Dopo `start()` ci sono **tre** thread che avanzano insieme: `main`, `A` e `B`. L’ordine delle righe stampate cambia da un’esecuzione all’altra: lo decide lo scheduler.

### Output a blocchi o alternato?

Gli esempi 04 e 05 sono lo stesso programma con una sola differenza: nel secondo, dopo ogni stampa, ciascun thread esegue un ciclo vuoto di circa un miliardo di giri.

```java
// esempio 04                                   // esempio 05
for (int i = 1; i <= max; i++) {                for (int i = 1; i <= max; i++) {
    System.out.println(nome + ": " + i);            System.out.println(nome + ": " + i);
}                                                   for (int j = 1; j <= 999888999; j++) {;}
                                                }
```

> 💻 **Esempio 04** – [`04-esempio_base_a.java`](esempi/04-esempio_base_a.java): due thread contano da 1 a 5 senza pause.
>
> 💻 **Esempio 05** – [`05-esempio_base_b.java`](esempi/05-esempio_base_b.java): gli stessi due thread, con un ciclo vuoto dopo ogni stampa.

<table>
<tr><th>Output possibile dell’esempio 04</th><th>Output possibile dell’esempio 05</th></tr>
<tr><td>

```
A: 1
A: 2
A: 3
A: 4
A: 5
B: 1
B: 2
B: 3
B: 4
B: 5
```

</td><td>

```
B: 1
A: 1
A: 2
B: 2
A: 3
B: 3
A: 4
B: 4
A: 5
B: 5
```

</td></tr>
<tr><td>Le righe escono <b>a blocchi</b>: prima tutte quelle di un thread, poi tutte quelle dell’altro. A volte parte per primo <code>B</code>, a volte un blocco si spezza in un punto qualsiasi. Il programma termina subito.</td>
<td>Le righe si <b>alternano</b>: un numero di <code>A</code>, uno di <code>B</code>, e così via; dentro ogni coppia l’ordine cambia da un’esecuzione all’altra. Il programma impiega qualche secondo.</td></tr>
</table>

**Perché l’output è diverso?** Il codice dei due thread è identico; cambia **quanto dura** il lavoro di ciascuno rispetto ai tempi dello scheduler.

- **Esempio 04: il lavoro è troppo breve per sovrapporsi.** Cinque `println` richiedono pochi microsecondi, mentre `start()` deve chiedere al sistema operativo di creare un nuovo thread e attendere che lo scheduler lo metta in esecuzione: un’operazione molto più lenta. Così, quando `B` comincia a lavorare, spesso `A` ha già finito (o viceversa, se lo scheduler fa partire prima `B`). I thread sono davvero concorrenti, ma le loro vite **non si sovrappongono** quasi mai.
- **Esempio 05: il lavoro dura abbastanza da sovrapporsi.** Il ciclo vuoto tiene ogni thread occupato per qualche decimo di secondo dopo ogni stampa, un tempo enorme rispetto all’avvio di un thread. Ora `A` e `B` sono in esecuzione **nello stesso momento**: su un computer con più core girano davvero in parallelo, uno per core; con un solo core lo scheduler li alterna, dando a ciascuno un quanto di tempo di pochi millisecondi. In entrambi i casi procedono più o meno alla stessa velocità, quindi le stampe si intrecciano: `A: 1`, `B: 1`, `A: 2`, `B: 2`…

La lezione: **l’ordine delle istruzioni di thread diversi non è garantito**. Dipende dalla durata del lavoro, dal numero di core, dal carico del computer e dalle decisioni dello scheduler. Un programma concorrente corretto non deve mai contare su un ordine particolare: se l’ordine conta va imposto esplicitamente, con gli strumenti dei moduli 9 e 10 (per esempio `join()`).

Il ciclo vuoto dell’esempio 05 serve solo a “perdere tempo” e lo fa nel modo peggiore: consuma il 100% di un core senza fare nulla di utile (**attesa attiva**), e la sua durata cambia da un computer all’altro. Inoltre il compilatore JIT della JVM potrebbe accorgersi che il ciclo non fa niente ed eliminarlo. Per mettere in pausa un thread si usa `Thread.sleep()`, che non consuma CPU: è quello che fa l’esempio 06, dove le righe si alternano anche con pause di soli 100 ms.

> 💻 **Esempio 06** – [`06-estendere_thread.java`](esempi/06-estendere_thread.java): la versione completa dell’altro esempio, con il `main` che aspetta `A` e `B` e una pausa di 100 ms (`Thread.sleep()`) dopo ogni stampa.

<details>
<summary>Output possibile dell’esempio 06</summary>

```
main: ho avviato A e B e continuo per conto mio
A conta 1
B conta 1
A conta 2
B conta 2
A conta 3
B conta 3
B conta 4
A conta 4
B conta 5
A conta 5
main: A e B hanno finito
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

### Vantaggi

- Approccio diretto e intuitivo
- Accesso diretto ai metodi della classe `Thread` (come `getName()`, `getPriority()`, ecc.)

### Svantaggi

- Java non supporta l’ereditarietà multipla, quindi se la classe estende già un’altra classe, non può estendere anche `Thread`
- Mescola il "cosa fare" (logica di business) con il "come farlo" (meccanismo di threading)

## 2.2 Secondo modo: implementare `Runnable`

`Runnable` è un’interfaccia con un solo metodo, `void run()`. Rappresenta il **compito** da svolgere, separato dal **thread** che lo esegue.

### Esempio Base

```java
public class MioRunnable implements Runnable {
    @Override
    public void run() {
        System.out.println("Il thread è in esecuzione!");
        // Codice da eseguire nel thread
    }
}

public class TestCreazioneThread {
    public static void main(String[] args) {
        //Thread thread1 = new Thread(new MioRunnable());
        MioRunnable runnable = new MioRunnable();
        Thread thread1 = new Thread(runnable);
        thread1.start(); // Avvia il thread
    }
}
```

### Punti chiave

- L’interfaccia `Runnable` ha un solo metodo: `run()`
- L’oggetto `Runnable` viene passato al costruttore di `Thread`
- È ancora necessario chiamare `start()` sull’oggetto `Thread` per avviare un nuovo thread

### Altro Esempio

```java
class Stampatore implements Runnable {
    private final String messaggio;
    Stampatore(String messaggio) { this.messaggio = messaggio; }

    @Override
    public void run() {
        System.out.println(messaggio + " [" + Thread.currentThread().getName() + "]");
    }
}

Thread t = new Thread(new Stampatore("ciao"), "t1");   // compito + nome del thread
t.start();
```

Output possibile:

```
ciao [t1]
```

Tra parentesi quadre c’è il nome del thread che ha eseguito `run()`, ottenuto con `Thread.currentThread().getName()`.

Dentro un `Runnable` non si può chiamare `getName()` direttamente: per sapere quale thread sta eseguendo si usa `Thread.currentThread()`.

È il modo **consigliato**:

- la classe resta libera di estendere un’altra classe (Java non ha l’ereditarietà multipla): lo vedi in pratica nell’[esercizio 08](esercizi/01-base.md#esercizio-08--un-sensore-è-già-un-dispositivo);
- lo stesso compito può essere eseguito da più thread, oppure passato a un *thread pool* ([modulo 12](../C.05-java_util_concurrent/README.md)) senza modifiche;
- separa *che cosa* fare da *come* eseguirlo.

### Vantaggi

- Separa il "cosa fare" (l’implementazione di `Runnable`) dal "come farlo" (la classe `Thread`)
- La classe può estendere un’altra classe se necessario
- Lo stesso oggetto `Runnable` può essere utilizzato da più thread
- Più adatto al pattern di design orientato agli oggetti

### Svantaggi

- Sintassi leggermente più verbosa
- Nessun accesso diretto ai metodi di `Thread` (è necessario utilizzare `Thread.currentThread()`)

## 2.3 Terzo modo: classe anonima

Una **classe anonima** è una classe senza nome, dichiarata e istanziata nello stesso punto. È utile quando il compito serve una volta sola e non vale la pena scrivere una classe a parte. Si può usare con entrambi i modi visti finora.

### Esempio Base

```java
public class ThreadClasseAnonima {
    public static void main(String[] args) {
        // Classe anonima che implementa Runnable
        Thread thread1 = new Thread(new Runnable() {
            @Override
            public void run() {
                System.out.println("Il thread è in esecuzione con una classe anonima!");
                // Codice da eseguire nel thread
            }
        });
        thread1.start();

        // Classe anonima che estende Thread
        Thread thread2 = new Thread() {
            @Override
            public void run() {
                System.out.println("Sono " + getName() + ", una sottoclasse anonima di Thread");
            }
        };
        thread2.start();
    }
}
```

Output possibile:

```
Il thread è in esecuzione con una classe anonima!
Sono Thread-1, una sottoclasse anonima di Thread
```

Le due righe possono comparire in ordine inverso. `Thread-1` è il nome assegnato automaticamente: i thread senza nome si chiamano `Thread-0`, `Thread-1`, … nell’ordine in cui vengono creati.

### Punti chiave

- `new Runnable() { ... }` crea **un oggetto** di una classe senza nome che implementa `Runnable`; `new Thread() { ... }` crea un oggetto di una sottoclasse senza nome di `Thread`
- Il compilatore genera comunque una classe, con un nome del tipo `ThreadClasseAnonima$1`
- Come per le lambda, le variabili locali del metodo esterno si possono usare solo se sono **effettivamente final**
- Dentro la classe anonima `this` indica l’oggetto anonimo, non l’oggetto della classe che lo contiene
- Serve sempre `start()` per avviare il thread

### Vantaggi

- Non serve dichiarare una classe separata per un compito usato una sola volta
- Il codice del thread sta vicino al punto in cui il thread viene creato
- A differenza della lambda, può avere **campi** propri (uno stato) e più metodi, e funziona anche con classi astratte o interfacce con più metodi
- Funziona con tutte le versioni di Java, anche precedenti a Java 8

### Svantaggi

- Sintassi verbosa: molte righe di "contorno" per poche righe di codice utile (per questo, da Java 8, per `Runnable` si preferisce la lambda)
- Non si può riusare: non avendo un nome, non si può istanziare in altri punti del programma
- Con codice lungo il metodo che la contiene diventa difficile da leggere
- Se estende `Thread` ne eredita gli svantaggi (§ 2.1)

## 2.4 Quarto modo: lambda e method reference

`Runnable` è un’interfaccia funzionale, quindi al posto della classe anonima del [§ 2.3](#23-terzo-modo-classe-anonima) si può scrivere una **lambda**. È la forma più usata per compiti brevi.

### Esempio Base

```java
public class ThreadLambda {
    public static void main(String[] args) {
        // Utilizzo di lambda expression
        Thread thread = new Thread(() -> {
            System.out.println("Il thread è in esecuzione con lambda!");
            // Codice da eseguire nel thread
        });

        thread.start();
    }
}
```

Output possibile:

```
Il thread è in esecuzione con lambda!
```

### Altro Esempio

```java
Thread t = new Thread(() -> {
    for (int i = 0; i < 3; i++) {
        System.out.println("giro " + i);
    }
}, "lavoratore");
t.start();

Thread s = new Thread(MiaClasse::saluta);    // method reference a un metodo statico void saluta()
s.start();
```

Output possibile:

```
giro 0
giro 1
giro 2
ciao da saluta()
```

Supponendo che `saluta()` stampi `ciao da saluta()`. La riga di `saluta()` può comparire anche prima o in mezzo alle righe del `lavoratore`.

Una lambda può usare le variabili locali del metodo che la contiene solo se sono **effettivamente final** (mai riassegnate). Per passare l’indice di un ciclo si copia in una variabile final:

```java
for (int i = 0; i < 3; i++) {
    final int id = i;                        // copia final per la lambda
    new Thread(() -> System.out.println("sono il thread " + id)).start();
}
```

Output possibile:

```
sono il thread 1
sono il thread 2
sono il thread 0
```

I tre thread partono in ordine 0, 1, 2, ma l’ordine delle stampe non è garantito.

> 💻 **Esempio 07** – [`07-implementare_runnable.java`](esempi/07-implementare_runnable.java): classe `Runnable`, lambda, method reference e lo stesso `Runnable` eseguito da due thread.

<details>
<summary>Output possibile dell’esempio 07</summary>

```
Ciao dal metodo saluta() [t3]
condiviso #0 [t5]
condiviso #1 [t5]
Lambda, giro 0 [t2]
Lambda, giro 1 [t2]
Lambda, giro 2 [t2]
condiviso #0 [t4]
condiviso #1 [t4]
Pippo #0 [t1]
Pippo #1 [t1]
Pippo #2 [t1]
```

*Ordine delle righe, tempi e numeri possono cambiare da un’esecuzione all’altra e da un computer all’altro.*

</details>

### Vantaggi

- Sintassi compatta: il compito si scrive sul posto, senza creare una classe apposta
- Il codice del thread è vicino al punto in cui il thread viene creato e avviato
- Conserva tutti i vantaggi di `Runnable`: la classe resta libera di estenderne un’altra e il compito è separato dal thread
- Si integra con le API moderne (*thread pool*, `CompletableFuture`, virtual thread) che accettano lambda

### Svantaggi

- Adatta solo a compiti brevi: una lambda lunga diventa difficile da leggere e da testare
- Non ha un nome né campi propri: il compito non si può riusare altrove e non può conservare uno stato tra un’esecuzione e l’altra
- Può usare solo variabili locali **effettivamente final**
- Come con `Runnable`, per i metodi del thread serve `Thread.currentThread()`
- Negli *stack trace* compare con nomi generati (`lambda$main$0`), meno chiari di quelli di una classe

| Modo | Quando usarlo |
| --- | --- |
| `extends Thread` | Esempi semplici; quando il thread ha uno stato proprio da esporre (es. un risultato) |
| `implements Runnable` | Compiti riutilizzabili, classi che estendono già altro, codice da passare a un pool |
| Classe anonima | Compiti usati una sola volta che hanno bisogno di uno stato o di più metodi; codice precedente a Java 8 |
| Lambda | Compiti brevi definiti sul posto |

## 2.5 `start()` non è `run()`

`run()` è un metodo come gli altri: se lo chiami direttamente viene eseguito **nel thread corrente**, in sequenza, e nessun nuovo thread viene creato. Solo `start()` chiede alla JVM di creare un nuovo thread, che poi eseguirà `run()`.

```java
Thread t = new Thread(lavoro);
t.run();      // SBAGLIATO: esegue lavoro nel main, nessuna concorrenza
t.start();    // GIUSTO: nuovo thread
```

Inoltre un thread si può avviare **una sola volta**: un secondo `start()` lancia `IllegalThreadStateException`. Per ripetere un lavoro si crea un nuovo `Thread`.

> 💻 **Esempio 08** – [`08-start_vs_run.java`](esempi/08-start_vs_run.java): con `run()` due lavori da 500 ms durano 1 s ed eseguono nel thread `main`; con `start()` durano 0,5 s.

<details>
<summary>Output possibile dell’esempio 08</summary>

```
1) Chiamo run() due volte:
  lavoro eseguito dal thread: main
  lavoro eseguito dal thread: main
   durata: 1001 ms (sequenziale)

2) Chiamo start() due volte:
  lavoro eseguito dal thread: worker-A
  lavoro eseguito dal thread: worker-B
   durata: 501 ms (concorrente)

3) Un thread non si può avviare due volte:
   IllegalThreadStateException: un thread terminato non riparte
```

</details>

---

## Best practice

- Preferisci `Runnable` o le lambda all’estensione di `Thread`.
- Usa le lambda per i compiti brevi e una classe con un nome per i compiti lunghi o riutilizzati.
- Avvia con `start()`, mai con `run()`.

## Errori frequenti

- Chiamare `run()` invece di `start()`: il programma “funziona” ma è sequenziale.
- Chiamare `start()` due volte sullo stesso oggetto: si ottiene `IllegalThreadStateException`. Per ripetere il lavoro si crea un nuovo `Thread`.
- Usare dentro una lambda o una classe anonima una variabile locale che cambia, per esempio l’indice di un ciclo: il programma non compila. Si copia il valore in una variabile final.

---

## Esercizi

Gli esercizi di questo capitolo sono nella cartella [`esercizi/`](esercizi/README.md), divisi in tre file per livello ([base](esercizi/01-base.md), [intermedio](esercizi/02-intermedio.md), [avanzato](esercizi/03-avanzato.md)). Ogni esercizio ha una spiegazione dettagliata, il codice di partenza e le domande a cui rispondere.

| N. | Esercizio | Livello |
| --- | --- | --- |
| 07 | [Saluti](esercizi/01-base.md#esercizio-07--saluti) | ★ base |
| 08 | [Un sensore è già un dispositivo](esercizi/01-base.md#esercizio-08--un-sensore-è-già-un-dispositivo) | ★ base |

---

## Domande di verifica

1. Quali sono i modi per definire il codice di un thread? Quale è preferibile e perché?
2. Che cosa succede se chiami `run()` invece di `start()`? E se chiami `start()` due volte?
3. Che differenza c’è tra una classe anonima e una lambda? Quando serve ancora la classe anonima?

<details>
<summary>Risposte</summary>

1. Estendere `Thread`, implementare `Runnable`, usare una classe anonima oppure una lambda (o un method reference). È preferibile `Runnable`/lambda: separa il compito dal thread, lascia libera l’ereditarietà e il compito si può passare anche a un thread pool.
2. Con `run()` il codice è eseguito nel thread corrente, senza concorrenza. Un secondo `start()` lancia `IllegalThreadStateException`.
3. Sono entrambe definite sul posto, ma la lambda è più compatta e si può usare solo con un’interfaccia funzionale (un solo metodo astratto), come `Runnable`. La classe anonima serve quando il compito deve avere campi propri (uno stato) o più metodi, o quando si estende una classe come `Thread`.

</details>

---

## Conclusione del modulo

Ora sai che cos’è un thread e sai crearlo e avviarlo in quattro modi diversi; hai visto anche che l’ordine in cui lavorano più thread non è prevedibile. Nel [modulo 9](../C.02-ciclo_di_vita_dei_thread/README.md) seguiremo un thread lungo tutto il suo ciclo di vita, dalla creazione alla terminazione: vedremo i suoi stati e come aspettarlo, sospenderlo e fermarlo.

Prima di proseguire, mettiti alla prova con il [quiz del modulo](03-quiz.md): 30 domande a scelta multipla sui capitoli 1 e 2, con le soluzioni.

---

[← Dai processi ai thread](01-dai_processi_ai_thread.md) · [Indice](README.md) · [Quiz →](03-quiz.md)
