/*
 * Esempio 18 – Attendere un lock in modo interrompibile (capitolo 3)
 *
 * Un thread in attesa di entrare in un blocco synchronized (stato BLOCKED)
 * NON reagisce a interrupt(): resta in attesa finché il lock non si libera.
 * Con ReentrantLock.lockInterruptibly() invece l'attesa si può annullare:
 * interrupt() la interrompe con InterruptedException.
 *
 * In entrambe le prove il main tiene il lock per 2 secondi, mentre un
 * thread "impaziente" prova a prenderlo; dopo 300 ms il main lo interrompe.
 *
 * Esecuzione:  java 18-lock_interrompibile.java
 */
import java.util.concurrent.locks.ReentrantLock;

class LockInterrompibile {

    public static void main(String[] args) throws InterruptedException {
        // --- 1) synchronized
        Object monitor = new Object();
        Thread t1 = new Thread(() -> {
            synchronized (monitor) {
                System.out.println("   synchronized: impaziente entra solo ora. Interrotto? "
                        + Thread.currentThread().isInterrupted());
            }
        });
        long t0 = System.currentTimeMillis();
        synchronized (monitor) {
            t1.start();
            Thread.sleep(300);
            System.out.println("1) synchronized: interrompo l'impaziente (stato " + t1.getState() + ")");
            t1.interrupt();
            Thread.sleep(1700);                        // tengo ancora il lock
        }
        t1.join();
        System.out.println("   l'impaziente ha aspettato " + (System.currentTimeMillis() - t0) + " ms comunque");

        // --- 2) lockInterruptibly
        ReentrantLock lock = new ReentrantLock();
        Thread t2 = new Thread(() -> {
            try {
                lock.lockInterruptibly();
                try {
                    System.out.println("   impaziente: ho il lock");
                } finally {
                    lock.unlock();
                }
            } catch (InterruptedException e) {
                System.out.println("   lockInterruptibly: attesa annullata dall'interruzione, rinuncio");
            }
        });
        t0 = System.currentTimeMillis();
        lock.lock();
        try {
            t2.start();
            Thread.sleep(300);
            System.out.println("2) lockInterruptibly: interrompo l'impaziente (stato " + t2.getState() + ")");
            t2.interrupt();
            t2.join();
            System.out.println("   l'impaziente ha smesso di aspettare dopo " + (System.currentTimeMillis() - t0) + " ms");
            Thread.sleep(1700);
        } finally {
            lock.unlock();
        }
    }
}
