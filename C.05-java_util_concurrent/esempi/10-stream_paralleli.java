/*
 * Esempio 10 – Stream paralleli: comodi, ma con qualche trappola (capitolo 2)
 *
 * Basta .parallel() (o parallelStream()) per far eseguire uno stream dal
 * ForkJoinPool comune, diviso tra tutti i core. Funziona bene quando:
 *   - i dati sono tanti e le operazioni costose;
 *   - le funzioni passate allo stream NON modificano stato condiviso.
 *
 * Parte 1: contare i numeri primi sotto 5 milioni, in sequenza e in parallelo.
 * Parte 2: la trappola. forEach che aggiunge a un ArrayList condiviso da
 *          più thread: elementi persi o eccezioni. La versione corretta usa
 *          collect(), che unisce in modo sicuro i risultati parziali.
 *
 * Esecuzione:  java 10-stream_paralleli.java
 */
import java.util.ArrayList;
import java.util.List;
import java.util.stream.Collectors;
import java.util.stream.IntStream;

class StreamParalleli {

    static boolean primo(int n) {
        if (n < 2) return false;
        for (int d = 2; (long) d * d <= n; d++) if (n % d == 0) return false;
        return true;
    }

    public static void main(String[] args) {
        int N = 5_000_000;
        for (int giro = 1; giro <= 2; giro++) {
            long t0 = System.nanoTime();
            long seq = IntStream.range(0, N).filter(StreamParalleli::primo).count();
            long t1 = System.nanoTime();
            long par = IntStream.range(0, N).parallel().filter(StreamParalleli::primo).count();
            long t2 = System.nanoTime();
            System.out.printf("giro %d: %d primi; sequenziale %d ms, parallelo %d ms%n",
                    giro, seq, (t1 - t0) / 1_000_000, (t2 - t1) / 1_000_000);
        }

        // ---- Parte 2: la trappola dello stato condiviso ----
        List<Integer> sbagliata = new ArrayList<>();
        try {
            IntStream.range(0, 100_000).parallel().forEach(sbagliata::add);   // SBAGLIATO
            System.out.println("forEach su ArrayList condiviso: " + sbagliata.size()
                    + " elementi su 100000");
        } catch (RuntimeException e) {
            System.out.println("forEach su ArrayList condiviso: " + e.getClass().getSimpleName());
        }
        List<Integer> giusta = IntStream.range(0, 100_000).parallel().boxed()
                .collect(Collectors.toList());                                 // GIUSTO
        System.out.println("collect(): " + giusta.size() + " elementi su 100000");
    }
}
