/*
 * Esempio 05 – Dentro un thread pool: ThreadPoolExecutor (capitolo 1)
 *
 * Executors.newFixedThreadPool() & co. sono scorciatoie per costruire un
 * ThreadPoolExecutor. Qui lo configuriamo a mano:
 *
 *   core = 2      thread sempre attivi
 *   max  = 4      thread massimi, creati solo quando la coda è PIENA
 *   coda = 2      compiti che possono aspettare (ArrayBlockingQueue limitata)
 *
 * Arrivano 9 compiti lenti tutti insieme:
 *   compiti 1-2  → i 2 thread "core"
 *   compiti 3-4  → in coda
 *   compiti 5-6  → coda piena: si creano altri 2 thread (fino a max = 4)
 *   compiti 7-9  → tutto pieno: RIFIUTATI, secondo la politica scelta
 *
 * Politiche di rifiuto (RejectedExecutionHandler):
 *   AbortPolicy          (predefinita) lancia RejectedExecutionException
 *   CallerRunsPolicy     il compito lo esegue il thread che lo ha inviato:
 *                        rallenta chi produce troppo (contropressione)
 *   DiscardPolicy        scarta in silenzio
 *   DiscardOldestPolicy  scarta il compito più vecchio in coda
 *
 * Con CallerRunsPolicy il compito 7 viene eseguito dal thread main: mentre
 * lo esegue, main non può inviare altri compiti, e intanto il pool smaltisce
 * la coda. getCompletedTaskCount() conta solo i compiti eseguiti dai thread
 * del pool, quindi non conta quello eseguito da main.
 *
 * Esecuzione:  java 05-thread_pool_executor.java
 */
import java.util.concurrent.*;

class ThreadPoolExecutorDemo {

    public static void main(String[] args) throws InterruptedException {
        prova("AbortPolicy", new ThreadPoolExecutor.AbortPolicy());
        prova("CallerRunsPolicy", new ThreadPoolExecutor.CallerRunsPolicy());
    }

    static void prova(String nome, RejectedExecutionHandler politica) throws InterruptedException {
        System.out.println("=== " + nome + " ===");
        ThreadPoolExecutor pool = new ThreadPoolExecutor(
                2, 4,                                    // core, max
                10, TimeUnit.SECONDS,                    // i thread extra muoiono dopo 10 s di ozio
                new ArrayBlockingQueue<>(2),             // coda limitata a 2 compiti
                politica);

        for (int i = 1; i <= 9; i++) {
            final int id = i;
            try {
                pool.execute(() -> {
                    System.out.printf("  compito %d su %s%n", id, Thread.currentThread().getName());
                    try { Thread.sleep(400); } catch (InterruptedException e) { }
                });
                System.out.printf("inviato %d -> thread nel pool: %d, in coda: %d%n",
                        id, pool.getPoolSize(), pool.getQueue().size());
            } catch (RejectedExecutionException e) {
                System.out.printf("inviato %d -> RIFIUTATO%n", id);
            }
        }
        pool.shutdown();
        pool.awaitTermination(5, TimeUnit.SECONDS);
        System.out.println("compiti completati: " + pool.getCompletedTaskCount() + "\n");
    }
}
