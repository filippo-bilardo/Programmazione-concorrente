/*
 * Esempio 19 – Lock equo e lock non equo (capitolo 3)
 *
 * Lo stesso esperimento dell'esempio 13: quattro thread per un secondo
 * prendono il lock, lavorano 0,2 ms e lo riprendono subito.
 *
 *   new ReentrantLock()      → NON equo (predefinito): chi arriva può
 *                              "scavalcare" i thread in coda; più veloce
 *                              ma qualche thread può restare indietro.
 *   new ReentrantLock(true)  → EQUO: il lock va al thread che aspetta da
 *                              più tempo (ordine di arrivo). Niente starvation,
 *                              ma più cambi di contesto.
 *
 * Esecuzione:  java 19-lock_equo.java
 */
import java.util.concurrent.locks.ReentrantLock;

class LockEquo {

    static volatile boolean fine;

    public static void main(String[] args) throws InterruptedException {
        prova("Non equo", new ReentrantLock(false));
        prova("Equo    ", new ReentrantLock(true));
    }

    static void prova(String nome, ReentrantLock lock) throws InterruptedException {
        fine = false;
        long[] ingressi = new long[4];
        Thread[] t = new Thread[4];
        for (int i = 0; i < t.length; i++) {
            final int id = i;
            t[i] = new Thread(() -> {
                while (!fine) {
                    lock.lock();
                    try {
                        ingressi[id]++;
                        lavoro();
                    } finally {
                        lock.unlock();
                    }
                }
            });
            t[i].start();
        }
        Thread.sleep(1000);
        fine = true;
        for (Thread x : t) x.join();

        long min = Long.MAX_VALUE, max = 0, tot = 0;
        for (long n : ingressi) { min = Math.min(min, n); max = Math.max(max, n); tot += n; }
        System.out.printf("%s: ingressi per thread %s  totale %,d  (max/min = %.1f)%n",
                nome, java.util.Arrays.toString(ingressi), tot, (double) max / Math.max(min, 1));
    }

    static void lavoro() {
        long fineLavoro = System.nanoTime() + 200_000;
        while (System.nanoTime() < fineLavoro) Thread.onSpinWait();
    }
}
