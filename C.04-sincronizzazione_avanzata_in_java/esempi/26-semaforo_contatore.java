/*
 * Esempio 26 – Limitare gli accessi con un semaforo contatore (capitolo 4)
 *
 * Un laboratorio ha 3 PC e arrivano 8 studenti. Il semaforo parte con
 * 3 permessi: ogni studente fa acquire() prima di sedersi e release()
 * quando si alza. Al massimo 3 studenti sono dentro contemporaneamente;
 * gli altri aspettano in coda, bloccati in acquire().
 *
 * Il contatore "dentro" serve solo a verificare il limite: è un
 * AtomicInteger perché lo modificano più thread insieme.
 *
 * Prova: cambia PC in 1 (semaforo binario: uno alla volta) oppure in 8
 * (nessuna attesa) e confronta il tempo totale.
 *
 * Esecuzione:  java 26-semaforo_contatore.java
 */
import java.util.concurrent.Semaphore;
import java.util.concurrent.ThreadLocalRandom;
import java.util.concurrent.atomic.AtomicInteger;

class SemaforoContatore {

    static final int PC = 3, STUDENTI = 8;
    static final Semaphore postiLiberi = new Semaphore(PC);
    static final AtomicInteger dentro = new AtomicInteger();
    static final AtomicInteger massimo = new AtomicInteger();

    public static void main(String[] args) throws InterruptedException {
        long inizio = System.currentTimeMillis();
        Thread[] studenti = new Thread[STUDENTI];
        for (int i = 0; i < STUDENTI; i++) {
            final int id = i + 1;
            studenti[i] = new Thread(() -> usaUnPc(id), "studente-" + id);
            studenti[i].start();
        }
        for (Thread s : studenti) s.join();
        System.out.printf("Tempo totale: %d ms, massimo contemporaneo: %d su %d PC%n",
                System.currentTimeMillis() - inizio, massimo.get(), PC);
    }

    static void usaUnPc(int id) {
        try {
            postiLiberi.acquire();                       // P(): aspetta un PC libero
        } catch (InterruptedException e) {
            return;                                      // interrotto in coda: rinuncia
        }
        try {
            int n = dentro.incrementAndGet();
            massimo.accumulateAndGet(n, Math::max);
            System.out.printf("Studente %d si siede   (dentro: %d, PC liberi: %d)%n",
                    id, n, postiLiberi.availablePermits());
            Thread.sleep(ThreadLocalRandom.current().nextInt(200, 600));
            dentro.decrementAndGet();
            System.out.printf("Studente %d si alza%n", id);
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        } finally {
            postiLiberi.release();                       // V(): il PC torna libero
        }
    }
}
