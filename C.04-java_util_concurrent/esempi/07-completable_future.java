/*
 * Esempio 07 – CompletableFuture: una catena di passi asincroni (capitolo 2)
 *
 * Con un Future bisogna chiamare get() e BLOCCARSI per avere il risultato.
 * Con un CompletableFuture si descrive invece che cosa fare QUANDO il
 * risultato arriva, senza bloccarsi:
 *
 *   supplyAsync(fornitore)   avvia un calcolo asincrono che produce un valore
 *   thenApply(funzione)      trasforma il risultato              (come map)
 *   thenAccept(consumatore)  usa il risultato, non produce nulla
 *   thenCombine(altro, f)    combina i risultati di DUE calcoli indipendenti
 *   exceptionally(f)         valore di ripiego se un passo fallisce
 *   join()                   aspetta la fine (come get(), ma senza eccezioni controllate)
 *
 * Scenario: un ordine online. Si leggono in parallelo il prezzo del
 * prodotto e lo sconto del cliente, poi si calcola il totale e si stampa.
 *
 * Esecuzione:  java 07-completable_future.java
 */
import java.util.concurrent.CompletableFuture;

class CompletableFutureDemo {

    static void attendi(int ms) {
        try { Thread.sleep(ms); } catch (InterruptedException e) { throw new RuntimeException(e); }
    }

    static void log(String s) {
        System.out.printf("[%-28s] %s%n", Thread.currentThread().getName(), s);
    }

    public static void main(String[] args) {
        long inizio = System.currentTimeMillis();

        CompletableFuture<Double> prezzo = CompletableFuture.supplyAsync(() -> {
            log("leggo il prezzo dal catalogo...");
            attendi(800);
            return 120.0;
        });
        CompletableFuture<Integer> sconto = CompletableFuture.supplyAsync(() -> {
            log("leggo lo sconto del cliente...");
            attendi(500);
            return 15;                                    // per cento
        });

        CompletableFuture<Void> ordine = prezzo
                .thenCombine(sconto, (p, s) -> p * (100 - s) / 100)   // aspetta ENTRAMBI
                .thenApply(totale -> totale + 5.0)                   // spese di spedizione
                .thenAccept(totale -> log(String.format("totale da pagare: %.2f euro", totale)));

        log("main: l'ordine è in elaborazione, intanto faccio altro");
        ordine.join();                                    // solo per non far finire main
        System.out.printf("Tempo: %d ms (i due accessi sono avvenuti in parallelo)%n%n",
                System.currentTimeMillis() - inizio);

        // Un passo che fallisce: exceptionally fornisce un valore di ripiego
        String meteo = CompletableFuture
                .supplyAsync(() -> {
                    if (true) throw new IllegalStateException("servizio meteo non raggiungibile");
                    return "sole";
                })
                .thenApply(String::toUpperCase)           // saltato: il passo prima è fallito
                .exceptionally(e -> {
                    log("errore: " + e.getCause().getMessage());
                    return "previsioni non disponibili";
                })
                .join();
        log("meteo: " + meteo);
    }
}
