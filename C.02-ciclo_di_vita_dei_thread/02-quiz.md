# Quiz – Il ciclo di vita dei thread

*Trenta domande a scelta multipla sul modulo 9: gli stati di un thread e le transizioni tra di essi, `sleep()`, `join()`, `interrupt()`, i thread daemon, la fine di un thread e le sue eccezioni, i virtual thread. Ogni domanda ha una sola risposta corretta.*

> [← Il ciclo di vita di un thread](01-ciclo_di_vita_di_un_thread.md) · [Indice](README.md) · [Modulo 10 – Comunicazione e sincronizzazione di base →](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md)

**Come usarlo**: rispondi a tutte le domande di una parte senza guardare il testo, poi apri le soluzioni. Ogni soluzione indica il paragrafo da ripassare se hai sbagliato.

| Parte | Domande | Paragrafi del [capitolo 1](01-ciclo_di_vita_di_un_thread.md) |
| --- | --- | --- |
| 1 – Gli stati e l’avvio | 1–10 | § 1.1–1.3 |
| 2 – Le attese | 11–20 | § 1.4–1.6 |
| 3 – Interruzione, terminazione e virtual thread | 21–30 | § 1.7–1.10 |

---

## Parte 1 – Gli stati e l’avvio

**1.** Quale elenco contiene esattamente gli stati di `Thread.State`?

- A) `NEW`, `READY`, `RUNNING`, `BLOCKED`, `TERMINATED`
- B) `NEW`, `RUNNABLE`, `BLOCKED`, `WAITING`, `TIMED_WAITING`, `TERMINATED`
- C) `CREATED`, `STARTED`, `SLEEPING`, `STOPPED`
- D) `NEW`, `RUNNABLE`, `SUSPENDED`, `WAITING`, `DEAD`

**2.** Da quale stato un thread non esce mai?

- A) `NEW`
- B) `BLOCKED`
- C) `WAITING`
- D) `TERMINATED`

**3.** `t.getState()` restituisce `RUNNABLE`. Che cosa significa?

- A) Che `t` sta sicuramente usando la CPU in questo istante
- B) Che `t` aspetta di entrare in un blocco `synchronized`
- C) Che `t` è in esecuzione oppure è pronto e aspetta la CPU: Java non distingue i due casi
- D) Che `t` ha finito `run()` ma non è ancora stato chiuso

**4.** Un thread esce da un’attesa, per esempio perché il tempo di `sleep()` è scaduto. In quale stato passa?

- A) In `RUNNABLE`: riprenderà a eseguire quando lo scheduler gli assegnerà la CPU
- B) Direttamente in esecuzione, togliendo la CPU al thread che la stava usando
- C) In `NEW`, pronto per un nuovo `start()`
- D) In `BLOCKED`, finché lo scheduler non lo sceglie

**5.** Che cosa stampa questo codice?

```java
Thread t = new Thread(compito);
System.out.println(t.getState() + " " + t.isAlive());
```

- A) `RUNNABLE true`
- B) `NEW true`
- C) `NEW false`
- D) `TERMINATED false`

**6.** Quale di queste impostazioni si può fare **solo** mentre il thread è in `NEW`?

- A) `setName("lavoratore")`
- B) `setDaemon(true)`
- C) `getState()`
- D) `getName()`

**7.** Quale affermazione sulla priorità dei thread è corretta?

- A) Un thread con priorità 10 finisce sempre prima di uno con priorità 1
- B) La priorità va da 0 a 100 e il valore predefinito è 50
- C) La priorità si può impostare solo dopo `start()`
- D) È solo un suggerimento per lo scheduler: su Linux di solito non ha effetto, e la correttezza di un programma non deve dipenderne

**8.** Il `main` termina mentre un thread **daemon** sta ancora eseguendo il suo ciclo. Che cosa succede?

- A) La JVM termina e il daemon viene chiuso bruscamente, in qualunque punto si trovi
- B) La JVM aspetta che il daemon finisca il suo ciclo
- C) Il daemon diventa un thread normale e continua da solo
- D) Il daemon riceve una `InterruptedException` e chiude i suoi file

**9.** Per quale di questi lavori **non** si deve usare un thread daemon?

- A) Il monitoraggio periodico della memoria
- B) Il salvataggio automatico di una copia di sicurezza ogni pochi minuti
- C) La scrittura su file di un risultato che deve essere completata
- D) La pulizia periodica di una cache

**10.** Che cosa succede chiamando `setDaemon(true)` su un thread già avviato?

- A) La chiamata viene ignorata
- B) Il thread diventa daemon dal prossimo cambio di contesto
- C) Il thread riparte da capo come daemon
- D) Viene lanciata `IllegalThreadStateException`

<details>
<summary>Soluzioni della parte 1</summary>

- **1 – B)** I sei stati sono `NEW`, `RUNNABLE`, `BLOCKED`, `WAITING`, `TIMED_WAITING` e `TERMINATED`. Java non ha stati separati per “pronto” e “in esecuzione”. ([§ 1.1](01-ciclo_di_vita_di_un_thread.md#11-il-ciclo-di-vita-in-breve))
- **2 – D)** Il ciclo di vita ha una sola uscita: un thread `TERMINATED` non può essere riavviato. ([§ 1.1](01-ciclo_di_vita_di_un_thread.md#11-il-ciclo-di-vita-in-breve))
- **3 – C)** `RUNNABLE` riunisce il thread in esecuzione e quello pronto che aspetta la CPU. Il passaggio tra i due lo decide lo scheduler e il programma non lo vede. ([§ 1.3](01-ciclo_di_vita_di_un_thread.md#13-da-new-a-runnable-start))
- **4 – A)** Dagli stati di attesa si torna sempre in `RUNNABLE`, non direttamente in esecuzione. Per questo una pausa può durare un po’ più del previsto. ([§ 1.1](01-ciclo_di_vita_di_un_thread.md#11-il-ciclo-di-vita-in-breve))
- **5 – C)** Dopo `new` esiste solo l’oggetto Java: il thread è in `NEW` e `isAlive()` restituisce `false` finché non si chiama `start()`. ([§ 1.2](01-ciclo_di_vita_di_un_thread.md#12-new-il-thread-appena-creato))
- **6 – B)** `setDaemon()` funziona solo in `NEW`. Nome e priorità di solito si impostano in `NEW`, ma si possono cambiare anche dopo; `getState()` e `getName()` leggono soltanto. ([§ 1.2](01-ciclo_di_vita_di_un_thread.md#12-new-il-thread-appena-creato))
- **7 – D)** La priorità va da 1 (`MIN_PRIORITY`) a 10 (`MAX_PRIORITY`), con 5 come valore predefinito, ed è solo un suggerimento. Lo mostra l’esempio 05. ([§ 1.2](01-ciclo_di_vita_di_un_thread.md#12-new-il-thread-appena-creato))
- **8 – A)** La JVM termina quando tutti i thread **non daemon** sono terminati. I daemon ancora attivi vengono chiusi senza preavviso, come nell’esempio 04. ([§ 1.2](01-ciclo_di_vita_di_un_thread.md#12-new-il-thread-appena-creato))
- **9 – C)** Un daemon può essere chiuso in qualunque momento, anche a metà della scrittura. I lavori che devono completarsi vanno affidati a thread normali. ([§ 1.2](01-ciclo_di_vita_di_un_thread.md#12-new-il-thread-appena-creato))
- **10 – D)** Dopo `start()` il thread non è più in `NEW`, e `setDaemon()` lancia `IllegalThreadStateException`. ([§ 1.2](01-ciclo_di_vita_di_un_thread.md#12-new-il-thread-appena-creato), [Errori frequenti](01-ciclo_di_vita_di_un_thread.md#errori-frequenti))

</details>

---

## Parte 2 – Le attese

**11.** In quale stato si trova un thread che esegue `Thread.sleep(500)`?

- A) `WAITING`
- B) `TIMED_WAITING`
- C) `BLOCKED`
- D) `RUNNABLE`, perché continua a controllare l’orologio

**12.** Il `main` esegue `t.sleep(1000)`, dove `t` è un altro thread. Quale thread si addormenta?

- A) Il thread `t`
- B) Sia `main` sia `t`
- C) Il `main`: `sleep()` è un metodo statico e addormenta sempre il thread che lo chiama
- D) Nessuno: il codice non compila

**13.** Perché `Thread.sleep()` va messo in un `try`/`catch` (oppure il metodo va dichiarato con `throws`)?

- A) Perché può lanciare `InterruptedException`, un’eccezione controllata
- B) Perché lancia `IllegalThreadStateException` se il thread non è avviato
- C) Perché il compilatore richiede un `try` per ogni metodo statico
- D) Perché altrimenti il thread non torna mai in `RUNNABLE`

**14.** Quanto dura la pausa di `Thread.sleep(500)`?

- A) Esattamente 500 ms
- B) Al massimo 500 ms
- C) Dipende dalla priorità: da 50 ms a 500 ms
- D) Almeno 500 ms: allo scadere il thread torna in `RUNNABLE` e deve aspettare che lo scheduler gli dia la CPU

**15.** Il `main` chiama `t.join()` mentre `t` sta ancora lavorando. In quale stato si trova il `main`?

- A) `BLOCKED`
- B) `WAITING`, finché `t` non arriva in `TERMINATED`
- C) `TIMED_WAITING`
- D) `RUNNABLE`, perché controlla di continuo se `t` ha finito

**16.** Che problema ha questo codice?

```java
for (Thread t : lista) {
    t.start();
    t.join();
}
```

- A) Non compila: `join()` si può chiamare solo fuori da un ciclo
- B) Lancia `IllegalThreadStateException` al secondo giro
- C) I thread vengono eseguiti uno alla volta: il programma diventa sequenziale
- D) Nessuno: è il modo corretto di avviare e aspettare più thread

**17.** Perché il `main` deve chiamare `join()` prima di leggere i risultati calcolati da un thread?

- A) Perché senza `join()` il thread non parte
- B) Perché `join()` copia i risultati nel thread `main`
- C) Perché `join()` porta il thread in `NEW` e ne congela i campi
- D) Perché senza `join()` potrebbe leggere un risultato non ancora calcolato; inoltre `join()` garantisce che le scritture del thread siano visibili a chi ha atteso

**18.** Il `main` esegue `t.join(200)` e la chiamata termina. Che cosa sa il `main` del thread `t`?

- A) Che `t` è sicuramente terminato
- B) Che `t` è stato interrotto
- C) Che `t` è terminato oppure sono passati 200 ms: per saperlo bisogna controllare `t.isAlive()`
- D) Che `t` è ripartito da capo

**19.** `run()` è `void`. Qual è il modo più semplice, visto in questo modulo, per ottenere il risultato calcolato da un thread?

- A) Il thread lo scrive in un suo campo o in una cella di un array, che il `main` legge **dopo** `join()`
- B) Il `main` legge il valore restituito da `start()`
- C) Il thread lo stampa e il `main` lo legge dallo schermo
- D) Il `main` chiama `run()` una seconda volta per ottenerlo

**20.** In quale situazione un thread va in `BLOCKED`?

- A) Quando chiama `Thread.sleep()`
- B) Quando chiama `join()` su un altro thread
- C) Quando riceve una `InterruptedException`
- D) Quando prova a entrare in un blocco `synchronized` già occupato da un altro thread

<details>
<summary>Soluzioni della parte 2</summary>

- **11 – B)** `sleep(ms)` è un’attesa con un limite di tempo: porta il thread in `TIMED_WAITING` senza consumare CPU. ([§ 1.4](01-ciclo_di_vita_di_un_thread.md#14-timed_waiting-threadsleep))
- **12 – C)** Un thread può mettere in attesa solo sé stesso. Scrivere `t.sleep()` è fuorviante: si scrive sempre `Thread.sleep()`. ([§ 1.4](01-ciclo_di_vita_di_un_thread.md#14-timed_waiting-threadsleep))
- **13 – A)** `InterruptedException` è il modo in cui un altro thread può svegliare chi dorme prima del tempo (§ 1.7). È un’eccezione controllata, quindi va gestita. ([§ 1.4](01-ciclo_di_vita_di_un_thread.md#14-timed_waiting-threadsleep))
- **14 – D)** La pausa dura almeno il tempo richiesto: allo scadere il thread torna pronto, ma riprende solo quando lo scheduler gli assegna di nuovo la CPU. ([§ 1.4](01-ciclo_di_vita_di_un_thread.md#14-timed_waiting-threadsleep))
- **15 – B)** `join()` senza timeout è un’attesa senza limite di tempo: il chiamante va in `WAITING` finché il thread atteso non termina. ([§ 1.5](01-ciclo_di_vita_di_un_thread.md#15-waiting-aspettare-un-altro-thread-con-join))
- **16 – C)** Il `main` aspetta la fine di ogni thread prima di avviare il successivo. Prima si avviano tutti i thread, poi in un secondo ciclo si aspettano tutti. ([Errori frequenti](01-ciclo_di_vita_di_un_thread.md#errori-frequenti))
- **17 – D)** `join()` serve sia ad aspettare la fine del calcolo sia a rendere visibili al `main` i valori scritti dal thread. ([§ 1.5](01-ciclo_di_vita_di_un_thread.md#15-waiting-aspettare-un-altro-thread-con-join))
- **18 – C)** `join(ms)` aspetta *al massimo* il tempo indicato. Nell’esempio 01, dopo `join(200)` il thread lento è ancora vivo. ([§ 1.5](01-ciclo_di_vita_di_un_thread.md#15-waiting-aspettare-un-altro-thread-con-join))
- **19 – A)** Ogni thread scrive nella sua cella o nel suo campo, e il `main` legge dopo `join()`, quando il thread è `TERMINATED`. `Callable` e `Future` arrivano nel modulo 12. ([§ 1.5](01-ciclo_di_vita_di_un_thread.md#15-waiting-aspettare-un-altro-thread-con-join))
- **20 – D)** `BLOCKED` è l’attesa di un lock. `sleep()` e `join()` portano invece in `TIMED_WAITING` o `WAITING`. ([§ 1.6](01-ciclo_di_vita_di_un_thread.md#16-blocked-in-attesa-di-un-lock))

</details>

---

## Parte 3 – Interruzione, terminazione e virtual thread

**21.** Perché il metodo `stop()` è deprecato?

- A) Perché ferma il thread in un punto qualsiasi, magari a metà dell’aggiornamento di un oggetto, lasciando i dati in uno stato incoerente
- B) Perché è troppo lento rispetto a `interrupt()`
- C) Perché funziona solo sui thread daemon
- D) Perché è stato sostituito da `run()`

**22.** Un thread sta eseguendo `Thread.sleep(10000)` e un altro thread gli invia `interrupt()`. Che cosa succede?

- A) Niente finché non sono passati i 10 secondi
- B) Il thread torna subito in `RUNNABLE` e riceve una `InterruptedException`
- C) Il thread va subito in `TERMINATED` senza eseguire altro codice
- D) Il thread passa in `BLOCKED`

**23.** Un thread sta facendo un lungo calcolo, senza `sleep()` né altre attese, e riceve `interrupt()`. Che cosa succede?

- A) Viene solo impostato il flag di interruzione: il thread deve controllarlo con `Thread.currentThread().isInterrupted()`
- B) Il calcolo si ferma subito con una `InterruptedException`
- C) Il thread viene terminato dalla JVM
- D) La chiamata a `interrupt()` lancia un’eccezione nel thread che l’ha fatta

**24.** Che effetto ha `interrupt()` su un thread in `BLOCKED`?

- A) Il thread riceve subito una `InterruptedException`
- B) Nessun effetto immediato: viene impostato il flag, ma il thread continua ad aspettare il lock
- C) Il thread ottiene subito il lock
- D) Il thread passa in `TERMINATED`

**25.** Che cosa c’è di sbagliato in questo codice?

```java
try {
    Thread.sleep(100);
} catch (InterruptedException e) { }
```

- A) Non compila
- B) La richiesta di interruzione va persa: l’eccezione azzera il flag e il thread continua come se niente fosse
- C) Il thread termina subito dopo il `catch`
- D) Niente: è il modo consigliato di gestire l’interruzione

**26.** In `run()` viene lanciata un’eccezione che nessuno cattura. Che cosa succede?

- A) Termina l’intero programma
- B) Il `main` riceve l’eccezione alla riga dello `start()`
- C) Solo quel thread va in `TERMINATED`, con la stampa dello stack trace; il resto del programma continua
- D) Il thread riparte automaticamente da capo

**27.** Come si evita di perdere l’errore di un thread terminato per un’eccezione?

- A) Si registra un gestore con `setUncaughtExceptionHandler()` prima di `start()`, oppure si cattura l’eccezione in `run()` e la si salva in un campo da controllare dopo `join()`
- B) Si mette un `try`/`catch` intorno a `t.start()` nel `main`
- C) Si chiama `join()`, che rilancia l’eccezione nel `main`
- D) Si rende il thread daemon

**28.** Quando termina la JVM?

- A) Quando finisce il metodo `main()`
- B) Quando tutti i thread non daemon sono in `TERMINATED`
- C) Quando tutti i thread, daemon compresi, sono in `TERMINATED`
- D) Quando il thread `main` chiama `join()` sull’ultimo thread

**29.** Che cosa cambia nel ciclo di vita di un virtual thread rispetto a un platform thread?

- A) Ha uno stato in più, `PARKED`
- B) Non può usare `sleep()` né `join()`
- C) Non passa mai per lo stato `NEW`
- D) Niente: stessi sei stati, stesse transizioni e stessi metodi; cambia solo che cosa fa la JVM quando il thread aspetta

**30.** In quale situazione conviene usare i virtual thread?

- A) Con moltissimi compiti che passano gran parte del tempo ad aspettare la rete o il disco, per esempio un server con migliaia di connessioni
- B) Con un calcolo intensivo che deve sfruttare tutti i core
- C) Quando servono thread che tengano in vita il programma (non daemon)
- D) Quando si vuole dare a un thread una priorità più alta

<details>
<summary>Soluzioni della parte 3</summary>

- **21 – A)** Per fermare un thread si usa un meccanismo **cooperativo**: si chiede con `interrupt()` e il thread arriva da solo alla fine di `run()`, in modo ordinato. ([§ 1.7](01-ciclo_di_vita_di_un_thread.md#17-uscire-da-unattesa-e-fermarsi-interrupt))
- **22 – B)** `interrupt()` fa uscire subito un thread da `WAITING` e `TIMED_WAITING`; `sleep()` lancia `InterruptedException` e il flag viene azzerato. ([§ 1.7](01-ciclo_di_vita_di_un_thread.md#17-uscire-da-unattesa-e-fermarsi-interrupt))
- **23 – A)** Un thread `RUNNABLE` non viene fermato dall’esterno: deve controllare il flag nel suo ciclo, come il “calcolatore” dell’esempio 02. ([§ 1.7](01-ciclo_di_vita_di_un_thread.md#17-uscire-da-unattesa-e-fermarsi-interrupt))
- **24 – B)** È una differenza importante tra `BLOCKED` e gli stati di attesa: l’attesa di un lock `synchronized` non si interrompe. ([§ 1.6](01-ciclo_di_vita_di_un_thread.md#16-blocked-in-attesa-di-un-lock), [§ 1.7](01-ciclo_di_vita_di_un_thread.md#17-uscire-da-unattesa-e-fermarsi-interrupt))
- **25 – B)** Un `catch` vuoto ignora la richiesta. Le scelte corrette sono terminare, rilanciare l’eccezione oppure ripristinare il flag con `Thread.currentThread().interrupt()`. ([§ 1.7](01-ciclo_di_vita_di_un_thread.md#17-uscire-da-unattesa-e-fermarsi-interrupt))
- **26 – C)** L’eccezione termina solo il thread in cui è avvenuta, e il `main` non se ne accorge. Lo mostra l’esempio 07. ([§ 1.8](01-ciclo_di_vita_di_un_thread.md#18-terminated-la-fine-di-run))
- **27 – A)** Il `try`/`catch` intorno a `start()` non serve: l’eccezione avviene in un altro thread, dopo che `start()` è già terminato. Neanche `join()` la rilancia. ([§ 1.8](01-ciclo_di_vita_di_un_thread.md#18-terminated-la-fine-di-run))
- **28 – B)** Non basta che finisca il `main`: se altri thread normali lavorano ancora, il programma resta in esecuzione. I daemon non vengono aspettati. ([§ 1.8](01-ciclo_di_vita_di_un_thread.md#18-terminated-la-fine-di-run))
- **29 – D)** Quando un virtual thread aspetta, la JVM lo “parcheggia” e usa il thread del sistema operativo per un altro virtual thread. Stati e metodi restano gli stessi. ([§ 1.9](01-ciclo_di_vita_di_un_thread.md#19-i-virtual-thread-java-21))
- **30 – A)** I virtual thread costano pochissimo e se ne possono avere milioni, ma non aggiungono core: per il calcolo intensivo non danno vantaggi. Inoltre sono sempre daemon. ([§ 1.9](01-ciclo_di_vita_di_un_thread.md#19-i-virtual-thread-java-21))

</details>

---

[← Il ciclo di vita di un thread](01-ciclo_di_vita_di_un_thread.md) · [Indice](README.md) · [Modulo 10 – Comunicazione e sincronizzazione di base →](../C.03-comunicazione_e_sincronizzazione_tra_thread/README.md)
