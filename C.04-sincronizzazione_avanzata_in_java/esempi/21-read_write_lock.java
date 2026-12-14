/*
 * Esempio 21 – ReentrantReadWriteLock: lettori in parallelo (capitolo 3)
 *
 * Un listino prezzi viene letto molto spesso e aggiornato di rado.
 * Un ReadWriteLock ha due lock collegati:
 *     readLock()   → condiviso: molti lettori insieme
 *     writeLock()  → esclusivo: uno scrittore, nessun lettore
 * È la soluzione pronta del problema lettori-scrittori (esempio 14).
 *
 * Il programma confronta i tempi di 8 lettori e 1 scrittore con:
 *   - un lock esclusivo (synchronized): anche i lettori si mettono in fila;
 *   - un ReentrantReadWriteLock: i lettori lavorano insieme.
 * Ogni lettura dura circa 1 ms (simula una ricerca lenta).
 *
 * Esecuzione:  java 21-read_write_lock.java
 */
import java.util.HashMap;
import java.util.Map;
import java.util.concurrent.locks.ReadWriteLock;
import java.util.concurrent.locks.ReentrantReadWriteLock;

class ReadWriteLockDemo {

    public static void main(String[] args) throws InterruptedException {
        System.out.printf("Lock esclusivo:  %5d ms%n", prova(new ListinoSync()));
        System.out.printf("ReadWriteLock:   %5d ms%n", prova(new ListinoRW()));
    }

    static long prova(Listino listino) throws InterruptedException {
        for (int i = 0; i < 100; i++) listino.aggiorna("prodotto" + i, i * 1.5);
        Thread[] t = new Thread[9];
        for (int i = 0; i < 8; i++) {
            t[i] = new Thread(() -> { for (int k = 0; k < 100; k++) listino.prezzo("prodotto" + (k % 100)); });
        }
        t[8] = new Thread(() -> {
            for (int k = 0; k < 10; k++) { listino.aggiorna("prodotto" + k, k * 2.0); pausa(5); }
        });
        long t0 = System.nanoTime();
        for (Thread x : t) x.start();
        for (Thread x : t) x.join();
        return (System.nanoTime() - t0) / 1_000_000;
    }

    static void pausa(int ms) {
        try { Thread.sleep(ms); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
    }
}

interface Listino {
    Double prezzo(String prodotto);
    void aggiorna(String prodotto, double prezzo);
}

class ListinoSync implements Listino {
    private final Map<String, Double> prezzi = new HashMap<>();

    public synchronized Double prezzo(String p) { ReadWriteLockDemo.pausa(1); return prezzi.get(p); }
    public synchronized void aggiorna(String p, double v) { prezzi.put(p, v); }
}

class ListinoRW implements Listino {
    private final Map<String, Double> prezzi = new HashMap<>();
    private final ReadWriteLock rw = new ReentrantReadWriteLock();

    public Double prezzo(String p) {
        rw.readLock().lock();                 // condiviso con gli altri lettori
        try {
            ReadWriteLockDemo.pausa(1);
            return prezzi.get(p);
        } finally {
            rw.readLock().unlock();
        }
    }

    public void aggiorna(String p, double v) {
        rw.writeLock().lock();                // esclusivo
        try {
            prezzi.put(p, v);
        } finally {
            rw.writeLock().unlock();
        }
    }
}
