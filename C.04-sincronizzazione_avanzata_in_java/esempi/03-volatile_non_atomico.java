/*
 * Esempio 03 – volatile NON rende atomico contatore++ (capitolo 1)
 *
 * volatile garantisce la VISIBILITÀ, non la MUTUA ESCLUSIONE.
 * contatore++ resta lettura + somma + scrittura: due thread possono leggere
 * lo stesso valore e perdere un incremento, esattamente come nel modulo 10.
 *
 * Confronto:
 *   volatile int      → incrementi persi
 *   synchronized      → corretto
 *   AtomicInteger     → corretto, senza lock (capitolo 3)
 *
 * Esecuzione:  java 03-volatile_non_atomico.java
 */
import java.util.concurrent.atomic.AtomicInteger;

class VolatileNonAtomico {

    static volatile int contatoreVolatile = 0;
    static int contatoreSync = 0;
    static final Object lock = new Object();
    static final AtomicInteger contatoreAtomico = new AtomicInteger();

    public static void main(String[] args) throws InterruptedException {
        final int GIRI = 1_000_000;
        Runnable lavoro = () -> {
            for (int i = 0; i < GIRI; i++) {
                contatoreVolatile++;                       // visibile ma NON atomico
                synchronized (lock) { contatoreSync++; }   // atomico e visibile
                contatoreAtomico.incrementAndGet();        // atomico e visibile, senza lock
            }
        };
        Thread a = new Thread(lavoro), b = new Thread(lavoro);
        a.start(); b.start();
        a.join();  b.join();

        System.out.printf("Atteso:         %,d%n", 2 * GIRI);
        System.out.printf("volatile:       %,d  ← incrementi persi%n", contatoreVolatile);
        System.out.printf("synchronized:   %,d%n", contatoreSync);
        System.out.printf("AtomicInteger:  %,d%n", contatoreAtomico.get());
    }
}
