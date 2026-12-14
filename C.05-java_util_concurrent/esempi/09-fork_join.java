/*
 * Esempio 09 – Dividi e conquista con il framework Fork/Join (capitolo 2)
 *
 * Un RecursiveTask<V> divide il proprio lavoro in due metà finché il pezzo
 * non è abbastanza piccolo (SOGLIA), poi lo calcola direttamente:
 *
 *   if (pezzo piccolo) calcola in sequenza
 *   else {
 *       sinistra.fork();             // affida una metà ad altri thread
 *       destra = destra.compute();   // calcola l'altra metà in questo thread
 *       return sinistra.join() + destra;
 *   }
 *
 * Il ForkJoinPool usa il "work stealing": un thread che ha finito il suo
 * lavoro RUBA compiti dalla coda degli altri, così tutti i core restano
 * occupati anche se i pezzi hanno durate diverse.
 *
 * Il calcolo: somma dei quadrati di 50 milioni di numeri. Confronta il
 * tempo sequenziale con quello parallelo (dipende dal numero di core).
 *
 * Esecuzione:  java 09-fork_join.java
 */
import java.util.concurrent.ForkJoinPool;
import java.util.concurrent.RecursiveTask;

class ForkJoinDemo {

    static class SommaQuadrati extends RecursiveTask<Long> {
        static final int SOGLIA = 100_000;
        final int[] dati;
        final int da, a;                                  // intervallo [da, a)

        SommaQuadrati(int[] dati, int da, int a) { this.dati = dati; this.da = da; this.a = a; }

        @Override
        protected Long compute() {
            if (a - da <= SOGLIA) {                       // caso base: calcolo diretto
                long s = 0;
                for (int i = da; i < a; i++) s += (long) dati[i] * dati[i];
                return s;
            }
            int meta = (da + a) / 2;
            SommaQuadrati sinistra = new SommaQuadrati(dati, da, meta);
            SommaQuadrati destra = new SommaQuadrati(dati, meta, a);
            sinistra.fork();                              // in parallelo
            long d = destra.compute();                    // in questo thread
            return sinistra.join() + d;
        }
    }

    static long sequenziale(int[] dati) {
        long s = 0;
        for (int x : dati) s += (long) x * x;
        return s;
    }

    public static void main(String[] args) {
        int[] dati = new int[50_000_000];
        for (int i = 0; i < dati.length; i++) dati[i] = i % 1000;

        for (int giro = 1; giro <= 3; giro++) {           // più giri: la JVM "si scalda"
            long t0 = System.nanoTime();
            long s1 = sequenziale(dati);
            long t1 = System.nanoTime();
            long s2 = ForkJoinPool.commonPool().invoke(new SommaQuadrati(dati, 0, dati.length));
            long t2 = System.nanoTime();
            System.out.printf("giro %d: sequenziale %4d ms, fork/join %4d ms, risultati uguali: %b%n",
                    giro, (t1 - t0) / 1_000_000, (t2 - t1) / 1_000_000, s1 == s2);
        }
        System.out.println("Core disponibili: " + Runtime.getRuntime().availableProcessors()
                + ", parallelismo del pool comune: " + ForkJoinPool.commonPool().getParallelism());
    }
}
