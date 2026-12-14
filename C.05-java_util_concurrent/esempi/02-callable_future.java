/*
 * Esempio 02 – Compiti con un risultato: Callable e Future (capitolo 1)
 *
 * Un Callable<V> è come un Runnable, ma il suo metodo call() RESTITUISCE
 * un valore e può lanciare eccezioni controllate. submit() restituisce
 * subito un Future<V>: una "ricevuta" con cui ritirare il risultato.
 *
 *   future.get()              aspetta il risultato (blocca il chiamante)
 *   future.get(t, unità)      aspetta al massimo t, poi TimeoutException
 *   future.isDone()           il compito è finito?
 *   future.cancel(true)       annulla il compito (interrompendolo se è in corso)
 *
 * Se call() lancia un'eccezione, get() la rilancia avvolta in una
 * ExecutionException: l'errore non va perso come con i thread "a mano".
 *
 * Esecuzione:  java 02-callable_future.java
 */
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.*;

class CallableFutureDemo {

    public static void main(String[] args) throws Exception {
        ExecutorService pool = Executors.newFixedThreadPool(4);

        // 1) Somma di 1..100.000.000 divisa in 4 parti
        long n = 100_000_000L, fetta = n / 4;
        List<Future<Long>> parziali = new ArrayList<>();
        for (int k = 0; k < 4; k++) {
            final long da = k * fetta + 1, a = (k + 1) * fetta;
            Callable<Long> parte = () -> {
                long s = 0;
                for (long i = da; i <= a; i++) s += i;
                return s;                                // il risultato del compito
            };
            parziali.add(pool.submit(parte));            // submit() non blocca
        }
        long totale = 0;
        for (Future<Long> f : parziali) totale += f.get();   // qui si aspetta
        System.out.printf("1) Somma: %d (attesa %d)%n", totale, n * (n + 1) / 2);

        // 2) Un compito troppo lento: get con timeout e cancel
        Future<String> lento = pool.submit(() -> {
            Thread.sleep(5000);
            return "finalmente!";
        });
        try {
            System.out.println("2) " + lento.get(500, TimeUnit.MILLISECONDS));
        } catch (TimeoutException e) {
            lento.cancel(true);                          // interrompe lo sleep
            System.out.println("2) dopo 500 ms rinuncio: cancellato? " + lento.isCancelled());
        }

        // 3) Un compito che fallisce: l'eccezione arriva a chi chiama get()
        Future<Integer> difettoso = pool.submit(() -> 10 / 0);
        try {
            difettoso.get();
        } catch (ExecutionException e) {
            System.out.println("3) il compito è fallito: " + e.getCause());
        }

        pool.shutdown();
    }
}
