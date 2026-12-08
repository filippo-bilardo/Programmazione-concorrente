/*
 * Esempio 06 – Un virtual thread per ogni compito (capitolo 1)
 *
 * Con i platform thread un pool serve a NON creare troppi thread costosi.
 * Con i virtual thread (Java 21) creare un thread costa pochissimo: non
 * serve un pool, si crea un virtual thread per ogni compito.
 *
 *   Executors.newVirtualThreadPerTaskExecutor()
 *
 * Da Java 19 un ExecutorService è AutoCloseable: nel try-with-resources
 * la close() chiama shutdown() e aspetta che tutti i compiti finiscano.
 *
 * 10.000 compiti che aspettano 1 s (come richieste di rete):
 *   - pool fisso di 1.000 platform thread: 10 "turni" da 1 s, circa 10 s
 *   - un virtual thread per compito: tutti insieme, circa 1 s
 *
 * Esecuzione:  java 06-executor_virtual_thread.java
 */
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicInteger;

class ExecutorVirtualThread {

    static long esegui(ExecutorService pool, int compiti) {
        AtomicInteger fatti = new AtomicInteger();
        long inizio = System.currentTimeMillis();
        try (pool) {                                     // close() = shutdown + attesa
            for (int i = 0; i < compiti; i++) {
                pool.submit(() -> {
                    Thread.sleep(1000);                  // un'attesa, non un calcolo
                    return fatti.incrementAndGet();
                });
            }
        }
        long ms = System.currentTimeMillis() - inizio;
        System.out.printf("   compiti completati: %d%n", fatti.get());
        return ms;
    }

    public static void main(String[] args) {
        int n = 10_000;
        System.out.println("Pool fisso di 1.000 platform thread, " + n + " compiti da 1 s:");
        System.out.printf("   tempo: %d ms%n", esegui(Executors.newFixedThreadPool(1000), n));
        System.out.println("Un virtual thread per compito, " + n + " compiti da 1 s:");
        System.out.printf("   tempo: %d ms%n", esegui(Executors.newVirtualThreadPerTaskExecutor(), n));
    }
}
