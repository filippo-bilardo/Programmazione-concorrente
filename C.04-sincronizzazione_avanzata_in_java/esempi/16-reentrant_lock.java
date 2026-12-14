/*
 * Esempio 16 – ReentrantLock: il lock esplicito (capitolo 3)
 *
 * ReentrantLock fa ciò che fa synchronized (mutua esclusione, visibilità,
 * rientranza) ma è un OGGETTO con dei metodi: lock(), unlock(), tryLock(),
 * lockInterruptibly(), newCondition()...
 *
 * Lo schema d'uso è SEMPRE questo:
 *
 *     lock.lock();
 *     try {
 *         // sezione critica
 *     } finally {
 *         lock.unlock();      // anche in caso di eccezione!
 *     }
 *
 * Il programma mostra un contatore protetto da ReentrantLock, la rientranza
 * (getHoldCount) e che cosa succede se si dimentica unlock().
 *
 * Esecuzione:  java 16-reentrant_lock.java
 */
import java.util.concurrent.TimeUnit;
import java.util.concurrent.locks.ReentrantLock;

class ReentrantLockDemo {

    public static void main(String[] args) throws InterruptedException {
        // 1) Contatore corretto
        ContatoreConLock c = new ContatoreConLock();
        Thread[] t = new Thread[4];
        for (int i = 0; i < t.length; i++) {
            t[i] = new Thread(() -> { for (int k = 0; k < 500_000; k++) c.incrementa(); });
            t[i].start();
        }
        for (Thread x : t) x.join();
        System.out.printf("1) Contatore: %,d (atteso 2.000.000)%n", c.valore());

        // 2) Rientranza: lo stesso thread può prendere più volte il lock
        c.incrementaDue();

        // 3) Un unlock() dimenticato: il lock resta preso per sempre
        ReentrantLock dimenticato = new ReentrantLock();
        Thread distratto = new Thread(() -> {
            dimenticato.lock();
            System.out.println("3) Il thread distratto prende il lock e termina SENZA unlock()");
        });
        distratto.start();
        distratto.join();
        boolean preso = dimenticato.tryLock(500, TimeUnit.MILLISECONDS);
        System.out.println("   Il main riesce a prendere il lock? " + preso
                + "  (isLocked = " + dimenticato.isLocked() + ")");
    }
}

class ContatoreConLock {
    private final ReentrantLock lock = new ReentrantLock();
    private long valore = 0;

    void incrementa() {
        lock.lock();
        try {
            valore++;
        } finally {
            lock.unlock();
        }
    }

    void incrementaDue() {
        lock.lock();
        try {
            System.out.println("2) Prese del lock dopo il primo lock(): " + lock.getHoldCount());
            lock.lock();                        // lo stesso thread lo riprende: nessun blocco
            try {
                System.out.println("   Dopo un secondo lock() dello stesso thread: " + lock.getHoldCount());
                incrementa();                   // e anche incrementa() rientra senza problemi
            } finally {
                lock.unlock();
            }
        } finally {
            lock.unlock();
        }
        System.out.println("   Dopo unlock(): " + lock.getHoldCount() + " (lock libero: " + !lock.isLocked() + ")");
    }

    long valore() {
        lock.lock();
        try { return valore; } finally { lock.unlock(); }
    }
}
