/*
 * Esempio 22 – StampedLock e lettura ottimistica (capitolo 3)
 *
 * StampedLock (Java 8) aggiunge una terza modalità ai lock di lettura e
 * scrittura: la LETTURA OTTIMISTICA. Il lettore non prende alcun lock:
 *   1) chiede un "timbro" (stamp) con tryOptimisticRead();
 *   2) copia i campi in variabili locali;
 *   3) con validate(stamp) controlla che nel frattempo nessuno abbia scritto;
 *   4) se il controllo fallisce, rilegge con un vero lock di lettura.
 * Quando le scritture sono rare, quasi tutte le letture riescono senza lock.
 *
 * Attenzione: StampedLock NON è rientrante e non ha Condition.
 *
 * Esecuzione:  java 22-stamped_lock.java
 */
import java.util.concurrent.atomic.LongAdder;
import java.util.concurrent.locks.StampedLock;

class StampedLockDemo {

    public static void main(String[] args) throws InterruptedException {
        Posizione drone = new Posizione();
        Thread pilota = new Thread(() -> {
            for (int i = 0; i < 2_000; i++) { drone.sposta(1, 1); Thread.onSpinWait(); }
        });
        Thread[] osservatori = new Thread[3];
        for (int i = 0; i < osservatori.length; i++) {
            osservatori[i] = new Thread(() -> {
                for (int k = 0; k < 1_000_000; k++) {
                    if (drone.distanzaDallOrigine() < 0) System.out.println("impossibile");
                }
            });
        }
        pilota.start();
        for (Thread o : osservatori) o.start();
        pilota.join();
        for (Thread o : osservatori) o.join();

        long ott = drone.ottimistiche.sum(), rip = drone.ripetute.sum();
        System.out.printf("Letture: %,d ottimistiche riuscite, %,d ripetute con il lock (%.3f%%)%n",
                ott, rip, 100.0 * rip / (ott + rip));
        System.out.println("Posizione finale: " + drone.distanzaDallOrigine());
    }
}

class Posizione {
    private double x, y;
    private final StampedLock sl = new StampedLock();
    final LongAdder ottimistiche = new LongAdder(), ripetute = new LongAdder();

    void sposta(double dx, double dy) {
        long stamp = sl.writeLock();
        try {
            x += dx;
            y += dy;
        } finally {
            sl.unlockWrite(stamp);
        }
    }

    double distanzaDallOrigine() {
        long stamp = sl.tryOptimisticRead();          // 1) nessun lock
        double cx = x, cy = y;                        // 2) copia locale
        if (sl.validate(stamp)) {                     // 3) nessuno ha scritto?
            ottimistiche.increment();
        } else {
            ripetute.increment();
            stamp = sl.readLock();                    // 4) ripiego: lock di lettura
            try {
                cx = x;
                cy = y;
            } finally {
                sl.unlockRead(stamp);
            }
        }
        return Math.sqrt(cx * cx + cy * cy);
    }
}
