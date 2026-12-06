/*
 * Esempio 02 – Il flag volatile (capitolo 1)
 *
 * Lo stesso programma dell'esempio 01 con una sola parola in più:
 *     static volatile boolean fermati
 * Una variabile volatile:
 *   - viene sempre letta dalla memoria condivisa (il JIT non può "congelarla");
 *   - ogni scrittura è visibile alle letture successive degli altri thread;
 *   - le scritture fatte PRIMA di scriverla sono visibili a chi la legge DOPO
 *     (relazione happens-before).
 * Ora il lavoratore si ferma sempre, subito.
 *
 * Esecuzione:  java 02-flag_volatile.java
 */
class FlagVolatile {

    static volatile boolean fermati = false;

    public static void main(String[] args) throws InterruptedException {
        Thread lavoratore = new Thread(() -> {
            long giri = 0;
            while (!fermati) {
                giri++;
            }
            System.out.printf("Lavoratore: mi fermo dopo %,d giri%n", giri);
        });
        lavoratore.start();

        Thread.sleep(500);
        long t0 = System.nanoTime();
        fermati = true;
        lavoratore.join();
        System.out.printf("Main: il lavoratore si è fermato %.3f ms dopo la richiesta%n",
                (System.nanoTime() - t0) / 1e6);
    }
}
