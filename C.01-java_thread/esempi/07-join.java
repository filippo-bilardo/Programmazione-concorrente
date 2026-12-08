/*
 * Esempio 07 – join(): aspettare che un thread finisca (capitolo 3)
 *
 * Problema: sommare i numeri di un grande array dividendo il lavoro tra
 * più thread. Ogni thread scrive il proprio risultato parziale in una
 * cella diversa; il main, DOPO join(), legge e somma i parziali.
 * Senza join() il main leggerebbe risultati non ancora calcolati.
 *
 * Esecuzione:  java 07-join.java
 */
class JoinDemo {

    public static void main(String[] args) throws InterruptedException {
        final int N = 50_000_000;
        final int NT = 4;                          // numero di thread
        int[] dati = new int[N];
        for (int i = 0; i < N; i++) dati[i] = i % 10;

        long[] parziali = new long[NT];            // una cella per thread: nessun conflitto
        Thread[] lavoratori = new Thread[NT];
        int fetta = N / NT;

        long t0 = System.nanoTime();
        for (int k = 0; k < NT; k++) {
            final int id = k;
            final int da = k * fetta;
            final int a = (k == NT - 1) ? N : da + fetta;   // l'ultimo prende il resto
            lavoratori[k] = new Thread(() -> {
                long somma = 0;
                for (int i = da; i < a; i++) somma += dati[i];
                parziali[id] = somma;
            });
            lavoratori[k].start();
        }

        for (Thread t : lavoratori) {
            t.join();                              // attende la fine di ciascun lavoratore
        }
        long totale = 0;
        for (long p : parziali) totale += p;
        System.out.printf("Somma con %d thread: %d in %.1f ms%n", NT, totale, (System.nanoTime() - t0) / 1e6);

        // join con timeout: aspetta al massimo 200 ms, poi prosegue comunque
        Thread lento = new Thread(() -> {
            try { Thread.sleep(1000); } catch (InterruptedException e) { }
        });
        lento.start();
        lento.join(200);
        System.out.println("Dopo join(200) il thread lento è ancora vivo? " + lento.isAlive());
        lento.join();
        System.out.println("Dopo join() il thread lento è ancora vivo? " + lento.isAlive());
    }
}
