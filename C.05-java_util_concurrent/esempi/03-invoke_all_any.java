/*
 * Esempio 03 – invokeAll() e invokeAny() (capitolo 1)
 *
 * invokeAll(compiti)  esegue tutti i compiti e restituisce la lista dei
 *                     Future quando sono TUTTI finiti (come submit + get).
 * invokeAny(compiti)  restituisce il risultato del PRIMO compito che
 *                     finisce con successo e annulla gli altri.
 *
 * Scenario: chiediamo il prezzo di un prodotto a tre negozi online (tempi
 * di risposta casuali). Con invokeAll confrontiamo tutti i prezzi; con
 * invokeAny scarichiamo un file dal primo dei tre server che risponde.
 *
 * Esecuzione:  java 03-invoke_all_any.java
 */
import java.util.List;
import java.util.concurrent.*;

class InvokeAllAny {

    static Callable<String> negozio(String nome, int prezzo) {
        return () -> {
            int ms = ThreadLocalRandom.current().nextInt(100, 800);
            Thread.sleep(ms);
            return String.format("%-10s %3d euro (risposta in %d ms)", nome, prezzo, ms);
        };
    }

    static Callable<String> server(String nome) {
        return () -> {
            int ms = ThreadLocalRandom.current().nextInt(100, 800);
            try {
                Thread.sleep(ms);
            } catch (InterruptedException e) {
                System.out.println("   " + nome + ": annullato, non serve più");
                throw e;
            }
            return nome + " ha inviato il file in " + ms + " ms";
        };
    }

    public static void main(String[] args) throws Exception {
        ExecutorService pool = Executors.newFixedThreadPool(3);

        long inizio = System.currentTimeMillis();
        List<Future<String>> risposte = pool.invokeAll(List.of(
                negozio("ElettroUno", 329), negozio("MegaShop", 315), negozio("TuttoTech", 342)));
        System.out.println("invokeAll: tutte le risposte dopo "
                + (System.currentTimeMillis() - inizio) + " ms");
        for (Future<String> f : risposte) System.out.println("   " + f.get());   // già pronte

        inizio = System.currentTimeMillis();
        String primo = pool.invokeAny(List.of(server("mirror-it"), server("mirror-de"), server("mirror-fr")));
        System.out.println("invokeAny dopo " + (System.currentTimeMillis() - inizio) + " ms: " + primo);

        pool.shutdown();
        pool.awaitTermination(2, TimeUnit.SECONDS);
    }
}
