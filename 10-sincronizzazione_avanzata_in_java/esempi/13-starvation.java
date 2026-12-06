/*
 * Esempio 13 – Starvation: chi non ottiene mai il lock (capitolo 2)
 *
 * Quattro thread competono per lo stesso lock per un secondo. Ognuno tiene il
 * lock per 0,2 ms e, appena lo rilascia, prova subito a riprenderlo. Il lock di synchronized non
 * è EQUO: non serve i thread in ordine di arrivo, e spesso chi lo ha appena
 * rilasciato lo riprende prima che gli altri si sveglino.
 * Risultato: alcuni thread entrano molte più volte di altri. Le cifre
 * cambiano a ogni esecuzione e da una macchina all'altra: eseguilo più volte.
 *
 * Nel capitolo 3 (esempio 19) vedremo un lock equo, new ReentrantLock(true),
 * che serve i thread in ordine di arrivo, a costo di prestazioni minori.
 *
 * Esecuzione:  java 13-starvation.java
 */
class Starvation {

    static final Object lock = new Object();
    static volatile boolean fine = false;

    public static void main(String[] args) throws InterruptedException {
        long[] ingressi = new long[4];
        Thread[] t = new Thread[4];
        for (int i = 0; i < t.length; i++) {
            final int id = i;
            t[i] = new Thread(() -> {
                while (!fine) {
                    synchronized (lock) {
                        ingressi[id]++;
                        lavoro();
                    }
                }
            });
            t[i].start();
        }
        Thread.sleep(1000);
        fine = true;
        for (Thread x : t) x.join();

        long totale = 0;
        for (long n : ingressi) totale += n;
        for (int i = 0; i < ingressi.length; i++) {
            System.out.printf("Thread %d: %,6d ingressi (%5.1f%%)%n", i, ingressi[i], 100.0 * ingressi[i] / totale);
        }
        System.out.println("Con un lock equo ogni thread avrebbe circa il 25%.");
    }

    /** Lavoro di circa 0,2 ms dentro la sezione critica. */
    static void lavoro() {
        long fineLavoro = System.nanoTime() + 200_000;
        while (System.nanoTime() < fineLavoro) Thread.onSpinWait();
    }
}
