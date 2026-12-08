/*
 * Esempio 15 – Altre strutture concorrenti (capitolo 3)
 *
 * 1) PriorityBlockingQueue: una coda bloccante che estrae per PRIORITÀ,
 *    non per ordine di arrivo. Qui: le chiamate a un pronto soccorso.
 * 2) ConcurrentSkipListMap: una mappa ORDINATA e thread-safe (la versione
 *    concorrente di TreeMap). Qui: la classifica di una gara, aggiornata
 *    da più thread e letta in ordine.
 * 3) ConcurrentLinkedQueue: una coda NON bloccante e senza lock (usa il
 *    Compare-And-Swap del modulo 10): poll() restituisce null se è vuota.
 *
 * Esecuzione:  java 15-altre_strutture.java
 */
import java.util.concurrent.*;

class AltreStrutture {

    record Chiamata(String paziente, int urgenza) {}      // 1 = massima urgenza

    public static void main(String[] args) throws InterruptedException {
        // 1) PriorityBlockingQueue
        PriorityBlockingQueue<Chiamata> triage =
                new PriorityBlockingQueue<>(10, (a, b) -> Integer.compare(a.urgenza(), b.urgenza()));
        triage.put(new Chiamata("Rossi (distorsione)", 4));
        triage.put(new Chiamata("Bianchi (infarto)", 1));
        triage.put(new Chiamata("Verdi (frattura)", 3));
        triage.put(new Chiamata("Neri (ustione grave)", 2));
        System.out.println("1) Ordine di visita al pronto soccorso:");
        while (!triage.isEmpty()) System.out.println("   " + triage.take());

        // 2) ConcurrentSkipListMap: tempo in ms → atleta, sempre ordinata
        ConcurrentSkipListMap<Integer, String> classifica = new ConcurrentSkipListMap<>();
        ExecutorService pool = Executors.newFixedThreadPool(4);
        String[] atleti = {"Ada", "Bea", "Carlo", "Dario", "Elia", "Fede", "Gaia", "Hugo"};
        for (String a : atleti) {
            pool.execute(() -> {
                int tempo = ThreadLocalRandom.current().nextInt(9_500, 11_000);
                classifica.put(tempo, a);                 // inserito già al posto giusto
                // (con due tempi identici il secondo sostituirebbe il primo: in un
                //  programma reale la chiave conterrebbe anche il nome)
            });
        }
        pool.shutdown();
        pool.awaitTermination(5, TimeUnit.SECONDS);
        System.out.println("2) Podio: ");
        classifica.entrySet().stream().limit(3).forEach(e ->
                System.out.printf("   %-6s %.3f s%n", e.getValue(), e.getKey() / 1000.0));
        System.out.println("   ultimo: " + classifica.lastEntry().getValue());

        // 3) ConcurrentLinkedQueue: non si blocca mai
        ConcurrentLinkedQueue<String> log = new ConcurrentLinkedQueue<>();
        Thread[] t = new Thread[3];
        for (int i = 0; i < 3; i++) {
            final int id = i;
            t[i] = new Thread(() -> { for (int k = 0; k < 1000; k++) log.offer("T" + id + ":" + k); });
            t[i].start();
        }
        for (Thread x : t) x.join();
        int letti = 0;
        while (log.poll() != null) letti++;               // null = coda vuota, nessuna attesa
        System.out.println("3) Messaggi di log raccolti senza lock: " + letti + " su 3000");
    }
}
