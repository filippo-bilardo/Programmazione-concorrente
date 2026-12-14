/*
 * Esempio 08 – Comporre più CompletableFuture (capitolo 2)
 *
 *   thenCompose(f)       il passo successivo è a sua volta asincrono
 *                        (come flatMap: evita CompletableFuture<CompletableFuture<T>>)
 *   allOf(cf...)         completato quando TUTTI sono completati
 *   anyOf(cf...)         completato quando il PRIMO è completato
 *   orTimeout(t, unità)  fallisce con TimeoutException se non finisce in tempo
 *   completeOnTimeout(v, t, unità)  usa il valore v se non finisce in tempo
 *
 * Gli stessi passi possono girare su un executor scelto da noi
 * (supplyAsync(fornitore, executor)): qui uno con virtual thread.
 *
 * Esecuzione:  java 08-completable_future_composizione.java
 */
import java.util.List;
import java.util.concurrent.*;

class ComposizioneDemo {

    static final ExecutorService ES = Executors.newVirtualThreadPerTaskExecutor();

    static CompletableFuture<String> chiedi(String servizio, String risposta, int ms) {
        return CompletableFuture.supplyAsync(() -> {
            try { Thread.sleep(ms); } catch (InterruptedException e) { throw new CompletionException(e); }
            return risposta;
        }, ES);
    }

    // Due passi che dipendono uno dall'altro: prima l'utente, poi i suoi ordini
    static CompletableFuture<String> cercaUtente(String email) { return chiedi("utenti", "utente-42", 300); }
    static CompletableFuture<List<String>> ordiniDi(String utente) {
        return CompletableFuture.supplyAsync(() -> List.of("ordine-7", "ordine-9"), ES);
    }

    public static void main(String[] args) {
        // 1) thenCompose: il secondo passo usa il risultato del primo
        List<String> ordini = cercaUtente("anna@example.org")
                .thenCompose(ComposizioneDemo::ordiniDi)
                .join();
        System.out.println("1) ordini trovati: " + ordini);

        // 2) allOf: tre servizi meteo, si aspetta che rispondano tutti
        long inizio = System.currentTimeMillis();
        CompletableFuture<String> a = chiedi("meteo-A", "18 °C", 400);
        CompletableFuture<String> b = chiedi("meteo-B", "19 °C", 700);
        CompletableFuture<String> c = chiedi("meteo-C", "17 °C", 200);
        CompletableFuture.allOf(a, b, c).join();
        System.out.printf("2) allOf dopo %d ms: %s, %s, %s%n",
                System.currentTimeMillis() - inizio, a.join(), b.join(), c.join());

        // 3) anyOf: vince il più veloce
        inizio = System.currentTimeMillis();
        Object primo = CompletableFuture.anyOf(chiedi("A", "risposta di A", 400),
                chiedi("B", "risposta di B", 150), chiedi("C", "risposta di C", 600)).join();
        System.out.printf("3) anyOf dopo %d ms: %s%n", System.currentTimeMillis() - inizio, primo);

        // 4) Timeout: un servizio troppo lento
        String lento = chiedi("lento", "dato fresco", 2000)
                .completeOnTimeout("dato in cache", 500, TimeUnit.MILLISECONDS)
                .join();
        System.out.println("4) con completeOnTimeout: " + lento);
        try {
            chiedi("lento", "dato fresco", 2000).orTimeout(500, TimeUnit.MILLISECONDS).join();
        } catch (CompletionException e) {
            System.out.println("4) con orTimeout: " + e.getCause().getClass().getSimpleName());
        }
        ES.shutdownNow();
    }
}
