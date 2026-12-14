/*
 * Esempio 20 – Buffer limitato con due Condition (capitolo 3)
 *
 * Con wait()/notify() ogni oggetto ha UNA sola coda di attesa: produttori
 * e consumatori aspettano insieme, e notifyAll() li sveglia tutti, anche
 * quelli che non possono proseguire.
 *
 * Un ReentrantLock può creare più Condition, ognuna con la propria coda:
 *     nonPieno  → qui aspettano i produttori
 *     nonVuoto  → qui aspettano i consumatori
 * Così si sveglia solo chi può davvero proseguire, e basta signal()
 * (l'equivalente di notify()) invece di signalAll().
 *
 *   wait()      → condizione.await()
 *   notify()    → condizione.signal()
 *   notifyAll() → condizione.signalAll()
 *
 * Le regole restano le stesse: await() solo tenendo il lock, sempre in un while.
 *
 * Esecuzione:  java 20-condition.java
 */
import java.util.concurrent.locks.Condition;
import java.util.concurrent.locks.ReentrantLock;

class ConditionDemo {

    public static void main(String[] args) throws InterruptedException {
        BufferConCondition buffer = new BufferConCondition(5);
        final int PER_PRODUTTORE = 50_000;
        long[] sommeConsumate = new long[2];

        Thread[] produttori = new Thread[2];
        for (int p = 0; p < 2; p++) {
            produttori[p] = new Thread(() -> {
                try {
                    for (int i = 1; i <= PER_PRODUTTORE; i++) buffer.inserisci(i);
                } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
            });
        }
        Thread[] consumatori = new Thread[2];
        for (int c = 0; c < 2; c++) {
            final int id = c;
            consumatori[c] = new Thread(() -> {
                try {
                    for (int x; (x = buffer.preleva()) != -1; ) sommeConsumate[id] += x;
                } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
            });
        }
        long t0 = System.nanoTime();
        for (Thread t : produttori) t.start();
        for (Thread t : consumatori) t.start();
        for (Thread t : produttori) t.join();
        buffer.inserisci(-1);                       // una pillola avvelenata per consumatore
        buffer.inserisci(-1);
        for (Thread t : consumatori) t.join();

        long attesa = 2L * PER_PRODUTTORE * (PER_PRODUTTORE + 1) / 2;
        System.out.printf("Somma consumata %,d, attesa %,d → %s  (%d ms)%n",
                sommeConsumate[0] + sommeConsumate[1], attesa,
                sommeConsumate[0] + sommeConsumate[1] == attesa ? "OK" : "ERRORE",
                (System.nanoTime() - t0) / 1_000_000);
    }
}

class BufferConCondition {
    private final int[] dati;
    private int testa = 0, coda = 0, quanti = 0;
    private final ReentrantLock lock = new ReentrantLock();
    private final Condition nonPieno = lock.newCondition();
    private final Condition nonVuoto = lock.newCondition();

    BufferConCondition(int capacita) { dati = new int[capacita]; }

    void inserisci(int x) throws InterruptedException {
        lock.lock();
        try {
            while (quanti == dati.length) nonPieno.await();   // aspetta posto
            dati[coda] = x;
            coda = (coda + 1) % dati.length;
            quanti++;
            nonVuoto.signal();                                 // sveglia UN consumatore
        } finally {
            lock.unlock();
        }
    }

    int preleva() throws InterruptedException {
        lock.lock();
        try {
            while (quanti == 0) nonVuoto.await();              // aspetta un dato
            int x = dati[testa];
            testa = (testa + 1) % dati.length;
            quanti--;
            nonPieno.signal();                                 // sveglia UN produttore
            return x;
        } finally {
            lock.unlock();
        }
    }
}
