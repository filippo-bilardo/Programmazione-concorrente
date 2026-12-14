/*
 * Esempio 25 – Lock o atomic? Confronto delle prestazioni (capitolo 3)
 *
 * Lo stesso contatore condiviso, incrementato da 1, 2 e 4 thread, con:
 *   synchronized      → lock intrinseco
 *   ReentrantLock     → lock esplicito
 *   AtomicLong        → CAS, senza lock
 *   LongAdder         → un contatore per thread "sparpagliato", sommato
 *                       solo quando si legge: il più veloce sotto contesa
 *
 * Tutti danno il risultato corretto; cambiano i tempi. I numeri dipendono
 * molto dalla macchina: conta l'ORDINE, non il valore assoluto.
 * Ogni misura è ripetuta 3 volte e si tiene la migliore.
 *
 * Esecuzione:  java 25-confronto_contatori.java
 */
import java.util.concurrent.atomic.AtomicLong;
import java.util.concurrent.atomic.LongAdder;
import java.util.concurrent.locks.ReentrantLock;

class ConfrontoContatori {

    static final int TOTALE = 8_000_000;          // incrementi totali, divisi tra i thread

    interface Contatore { void inc(); long get(); }

    static class Sync implements Contatore {
        private long n;
        public synchronized void inc() { n++; }
        public synchronized long get() { return n; }
    }
    static class Lock implements Contatore {
        private final ReentrantLock l = new ReentrantLock();
        private long n;
        public void inc() { l.lock(); try { n++; } finally { l.unlock(); } }
        public long get() { l.lock(); try { return n; } finally { l.unlock(); } }
    }
    static class Atomic implements Contatore {
        private final AtomicLong n = new AtomicLong();
        public void inc() { n.incrementAndGet(); }
        public long get() { return n.get(); }
    }
    static class Adder implements Contatore {
        private final LongAdder n = new LongAdder();
        public void inc() { n.increment(); }
        public long get() { return n.sum(); }
    }

    public static void main(String[] args) throws InterruptedException {
        String[] nomi = {"synchronized", "ReentrantLock", "AtomicLong", "LongAdder"};
        System.out.printf("%-14s %10s %10s %10s%n", "", "1 thread", "2 thread", "4 thread");
        for (String nome : nomi) {
            System.out.printf("%-14s", nome);
            for (int nThread : new int[]{1, 2, 4}) {
                long migliore = Long.MAX_VALUE;
                for (int r = 0; r < 3; r++) migliore = Math.min(migliore, misura(nome, nThread));
                System.out.printf(" %7d ms", migliore);
            }
            System.out.println();
        }
    }

    static long misura(String nome, int nThread) throws InterruptedException {
        Contatore c = switch (nome) {
            case "synchronized" -> new Sync();
            case "ReentrantLock" -> new Lock();
            case "AtomicLong" -> new Atomic();
            default -> new Adder();
        };
        Thread[] t = new Thread[nThread];
        long t0 = System.nanoTime();
        for (int i = 0; i < nThread; i++) {
            t[i] = new Thread(() -> { for (int k = 0; k < TOTALE / nThread; k++) c.inc(); });
            t[i].start();
        }
        for (Thread x : t) x.join();
        long ms = (System.nanoTime() - t0) / 1_000_000;
        if (c.get() != TOTALE) throw new AssertionError(nome + ": " + c.get());
        return ms;
    }
}
