/*
 * Esempio 11 – Perché ArrayList e HashMap non sono thread-safe (capitolo 3)
 *
 * Quattro thread aggiungono 25.000 elementi ciascuno a una collezione
 * condivisa. Le collezioni "normali" non sono sincronizzate: le modifiche
 * concorrenti si perdono, oppure la struttura interna si rompe e si
 * ottengono eccezioni (ArrayIndexOutOfBoundsException, ...).
 *
 * Collections.synchronizedList/Map avvolgono la collezione e rendono
 * synchronized OGNI metodo: il conteggio torna giusto. Ma l'iterazione
 * (for-each) è fatta di tante chiamate separate: va protetta a mano con
 * synchronized (lista) { ... }, altrimenti ConcurrentModificationException.
 *
 * Esecuzione:  java 11-collezioni_non_thread_safe.java
 */
import java.util.*;

class CollezioniNonThreadSafe {

    static void quattroThread(Runnable compito) throws InterruptedException {
        Thread[] t = new Thread[4];
        for (int i = 0; i < 4; i++) { t[i] = new Thread(compito); t[i].start(); }
        for (Thread x : t) x.join();
    }

    public static void main(String[] args) throws InterruptedException {
        // 1) ArrayList condiviso
        List<Integer> lista = new ArrayList<>();
        try {
            quattroThread(() -> { for (int i = 0; i < 25_000; i++) lista.add(i); });
        } catch (Exception e) { }
        System.out.println("ArrayList:            " + lista.size() + " elementi su 100000");

        // 2) HashMap condivisa: conteggio con get + put
        Map<String, Integer> mappa = new HashMap<>();
        quattroThread(() -> {
            for (int i = 0; i < 25_000; i++) {
                String k = "k" + (i % 10);
                Integer v = mappa.get(k);
                mappa.put(k, v == null ? 1 : v + 1);      // controlla-poi-agisci
            }
        });
        int somma = mappa.values().stream().mapToInt(Integer::intValue).sum();
        System.out.println("HashMap get+put:      " + somma + " conteggi su 100000");

        // 3) Collections.synchronizedList: ogni metodo è synchronized
        List<Integer> sincr = Collections.synchronizedList(new ArrayList<>());
        quattroThread(() -> { for (int i = 0; i < 25_000; i++) sincr.add(i); });
        System.out.println("synchronizedList:     " + sincr.size() + " elementi su 100000");

        // 4) ...ma l'iterazione va protetta a mano
        Thread scrittore = new Thread(() -> { for (int i = 0; i < 200_000; i++) sincr.add(i); });
        scrittore.start();
        try {
            long s = 0;
            for (int x : sincr) s += x;                   // SBAGLIATO: iterazione non protetta
            System.out.println("iterazione non protetta: per caso è andata bene");
        } catch (ConcurrentModificationException e) {
            System.out.println("iterazione non protetta: ConcurrentModificationException");
        }
        synchronized (sincr) {                            // GIUSTO: lock della lista per tutto il ciclo
            long s = 0;
            for (int x : sincr) s += x;
            System.out.println("iterazione dentro synchronized (lista): ok, " + sincr.size() + " elementi");
        }
        scrittore.join();
    }
}
