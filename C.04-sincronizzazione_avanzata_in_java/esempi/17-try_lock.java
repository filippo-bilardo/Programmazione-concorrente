/*
 * Esempio 17 – tryLock: niente deadlock con un tentativo a tempo (capitolo 3)
 *
 * Lo stesso scenario dell'esempio 09 (Anna prende stampante poi scanner,
 * Bruno scanner poi stampante), ma con tryLock(tempo): se il secondo lock
 * non arriva entro 50 ms, il thread RILASCIA il primo, aspetta un tempo
 * casuale e riprova. La condizione di "possesso e attesa" viene rotta e
 * il deadlock non può durare.
 *
 * L'attesa casuale prima di riprovare evita il livelock (esempio 12):
 * se entrambi riprovassero dopo lo stesso tempo, potrebbero scontrarsi
 * all'infinito.
 *
 * Esecuzione:  java 17-try_lock.java
 */
import java.util.concurrent.ThreadLocalRandom;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.locks.ReentrantLock;

class TryLockDemo {

    static final ReentrantLock stampante = new ReentrantLock();
    static final ReentrantLock scanner = new ReentrantLock();

    public static void main(String[] args) throws InterruptedException {
        Thread anna  = new Thread(() -> lavora(stampante, "stampante", scanner, "scanner"), "Anna");
        Thread bruno = new Thread(() -> lavora(scanner, "scanner", stampante, "stampante"), "Bruno");
        anna.start(); bruno.start();
        anna.join();  bruno.join();
        System.out.println("Entrambi hanno finito: nessun deadlock.");
    }

    static void lavora(ReentrantLock primo, String nome1, ReentrantLock secondo, String nome2) {
        String chi = Thread.currentThread().getName();
        int lavoriFatti = 0, rinunce = 0;
        try {
            while (lavoriFatti < 3) {
                primo.lock();
                try {
                    Thread.sleep(20);                                  // usa la prima risorsa
                    if (secondo.tryLock(50, TimeUnit.MILLISECONDS)) {
                        try {
                            lavoriFatti++;
                            System.out.println(chi + ": uso " + nome1 + " e " + nome2 + " (lavoro " + lavoriFatti + ")");
                        } finally {
                            secondo.unlock();
                        }
                    } else {
                        rinunce++;
                        System.out.println(chi + ": " + nome2 + " occupato, lascio " + nome1 + " e riprovo");
                    }
                } finally {
                    primo.unlock();
                }
                Thread.sleep(ThreadLocalRandom.current().nextInt(10, 100));   // backoff casuale
            }
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
        System.out.println(chi + ": finito con " + rinunce + " rinunce");
    }
}
