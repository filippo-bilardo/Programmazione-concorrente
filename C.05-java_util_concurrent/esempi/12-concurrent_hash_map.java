/*
 * Esempio 12 – ConcurrentHashMap e le sue operazioni atomiche (capitolo 3)
 *
 * ConcurrentHashMap si può usare da molti thread senza lock esterni, e le
 * letture non si bloccano mai. Ma attenzione: get() seguito da put() resta
 * un controlla-poi-agisci NON atomico. Per aggiornare un valore si usano i
 * metodi atomici della mappa:
 *
 *   merge(k, v, f)           se k manca mette v, altrimenti f(vecchio, v)
 *   compute(k, f)            ricalcola il valore di k
 *   computeIfAbsent(k, f)    calcola e inserisce solo se k manca
 *   putIfAbsent(k, v)        inserisce solo se k manca
 *
 * Scenario: 4 thread contano le parole di un testo diviso in parti.
 *
 * Esecuzione:  java 12-concurrent_hash_map.java
 */
import java.util.*;
import java.util.concurrent.*;

class ConcurrentHashMapDemo {

    static final String[] PAROLE = {"thread", "lock", "java", "coda", "mappa", "pool"};

    public static void main(String[] args) throws Exception {
        // Un "testo" di 400.000 parole: ogni parola compare 400.000 / 6 volte circa
        String[] testo = new String[400_000];
        for (int i = 0; i < testo.length; i++) testo[i] = PAROLE[i % PAROLE.length];

        System.out.println("get + put: " + conta(testo, (m, p) -> {
            Integer v = m.get(p);                         // SBAGLIATO: due operazioni separate
            m.put(p, v == null ? 1 : v + 1);
        }));
        System.out.println("merge:     " + conta(testo, (m, p) -> m.merge(p, 1, Integer::sum)));   // GIUSTO
        System.out.println("compute:   " + conta(testo, (m, p) -> m.compute(p, (k, v) -> v == null ? 1 : v + 1)));

        // computeIfAbsent: una lista per chiave, creata una sola volta
        ConcurrentHashMap<Character, List<String>> perIniziale = new ConcurrentHashMap<>();
        for (String p : PAROLE)
            perIniziale.computeIfAbsent(p.charAt(0), k -> new CopyOnWriteArrayList<>()).add(p);
        System.out.println("per iniziale: " + new TreeMap<>(perIniziale));
    }

    interface Conteggio { void aggiungi(ConcurrentHashMap<String, Integer> m, String parola); }

    static String conta(String[] testo, Conteggio c) throws Exception {
        ConcurrentHashMap<String, Integer> m = new ConcurrentHashMap<>();
        ExecutorService pool = Executors.newFixedThreadPool(4);
        int fetta = testo.length / 4;
        for (int k = 0; k < 4; k++) {
            final int da = k * fetta, a = da + fetta;
            pool.execute(() -> { for (int i = da; i < a; i++) c.aggiungi(m, testo[i]); });
        }
        pool.shutdown();
        pool.awaitTermination(10, TimeUnit.SECONDS);
        int totale = m.values().stream().mapToInt(Integer::intValue).sum();
        return String.format("totale %6d su 400000  %s", totale, new TreeMap<>(m));
    }
}
