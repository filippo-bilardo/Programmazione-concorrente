/*
 * Esempio 01 – Un thread pool al posto di new Thread() (capitolo 1)
 *
 * Dieci compiti, ma solo 3 thread: il pool (newFixedThreadPool) li crea una
 * volta e li riusa. I compiti in più aspettano nella coda interna del pool.
 * Osserva i nomi dei thread: compaiono solo pool-1-thread-1, -2 e -3.
 *
 * Alla fine:
 *   shutdown()          non accetta nuovi compiti, ma finisce quelli in coda
 *   awaitTermination()  aspetta (al massimo il tempo indicato) che finiscano
 * Senza shutdown() i thread del pool restano vivi e il programma NON termina.
 *
 * Esecuzione:  java 01-executor_service.java
 */
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;

class ExecutorServiceDemo {

    public static void main(String[] args) throws InterruptedException {
        ExecutorService pool = Executors.newFixedThreadPool(3);
        long inizio = System.currentTimeMillis();

        for (int i = 1; i <= 10; i++) {
            final int compito = i;
            pool.execute(() -> {                         // un Runnable: nessun risultato
                String thread = Thread.currentThread().getName();
                System.out.printf("compito %2d eseguito da %s%n", compito, thread);
                try {
                    Thread.sleep(300);                   // simula un lavoro di 300 ms
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                }
            });
        }
        System.out.println("main: ho consegnato 10 compiti al pool");

        pool.shutdown();                                 // niente compiti nuovi
        if (pool.awaitTermination(5, TimeUnit.SECONDS)) {
            System.out.printf("Tutti finiti in %d ms (10 compiti x 300 ms su 3 thread)%n",
                    System.currentTimeMillis() - inizio);
        } else {
            System.out.println("Tempo scaduto: forzo la chiusura");
            pool.shutdownNow();                          // interrompe i compiti in corso
        }
    }
}
