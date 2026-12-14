/*
 * Esempio 14 – Produttore-consumatore con una BlockingQueue (capitolo 3)
 *
 * Una BlockingQueue fa da sola tutto quello che nel modulo 10 abbiamo
 * scritto con wait()/notifyAll() e nel modulo 11 con Condition e semafori:
 *
 *   put(x)    inserisce, ASPETTANDO se la coda è piena
 *   take()    estrae, ASPETTANDO se la coda è vuota
 *   offer(x, t, u) / poll(t, u)   come put/take, ma con un tempo massimo
 *
 * Per fermare i consumatori si usa la "pillola avvelenata" (poison pill):
 * un valore speciale che significa "non arriverà altro". Quando tutti i
 * produttori hanno finito, il main mette in coda una pillola per ogni
 * consumatore: chi la estrae termina il proprio ciclo.
 *
 * Esecuzione:  java 14-blocking_queue.java
 */
import java.util.concurrent.*;
import java.util.concurrent.atomic.AtomicLong;

class BlockingQueueDemo {

    static final String PILLOLA = "<<FINE>>";             // confrontata con ==: è proprio questo oggetto

    public static void main(String[] args) throws InterruptedException {
        BlockingQueue<String> coda = new ArrayBlockingQueue<>(5);   // al massimo 5 elementi
        AtomicLong elaborati = new AtomicLong();

        Thread[] produttori = new Thread[2];
        for (int p = 0; p < 2; p++) {
            final int id = p;
            produttori[p] = new Thread(() -> {
                try {
                    for (int i = 1; i <= 10; i++) {
                        coda.put("ordine " + id + "-" + i);           // aspetta se la coda è piena
                        Thread.sleep(ThreadLocalRandom.current().nextInt(20, 60));
                    }
                } catch (InterruptedException e) { }
            }, "produttore-" + p);
        }
        Thread[] consumatori = new Thread[3];
        for (int c = 0; c < 3; c++) {
            consumatori[c] = new Thread(() -> {
                try {
                    while (true) {
                        String ordine = coda.take();                  // aspetta se la coda è vuota
                        if (ordine == PILLOLA) break;                 // non arriverà altro
                        Thread.sleep(ThreadLocalRandom.current().nextInt(50, 120));
                        elaborati.incrementAndGet();
                        System.out.printf("%-13s ha elaborato %-12s (in coda: %d)%n",
                                Thread.currentThread().getName(), ordine, coda.size());
                    }
                    System.out.println(Thread.currentThread().getName() + " termina");
                } catch (InterruptedException e) { }
            }, "consumatore-" + c);
        }
        for (Thread t : produttori) t.start();
        for (Thread t : consumatori) t.start();

        for (Thread t : produttori) t.join();                         // i produttori hanno finito:
        for (int c = 0; c < consumatori.length; c++) coda.put(PILLOLA); // una pillola per consumatore
        for (Thread t : consumatori) t.join();
        System.out.println("Ordini elaborati: " + elaborati.get() + " su 20");
    }
}
