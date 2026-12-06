/*
 * Esempio 08 – Fermare un thread in modo pulito con interrupt() (capitolo 2)
 *
 * Un thread NON si ferma dall'esterno con la forza (stop() è deprecato e
 * pericoloso). Si chiede gentilmente con interrupt(): il thread controlla
 * il proprio flag di interruzione e decide come chiudere.
 * - Se il thread sta dormendo (sleep, wait, join) riceve InterruptedException.
 * - Se sta calcolando, deve controllare isInterrupted() di tanto in tanto.
 *
 * Esecuzione:  java 08-sleep_e_interrupt.java
 */
class SleepEInterrupt {

    public static void main(String[] args) throws InterruptedException {
        // Caso 1: thread che dorme
        Thread dormiglione = new Thread(() -> {
            try {
                System.out.println("dormiglione: dormo 10 secondi...");
                Thread.sleep(10_000);
                System.out.println("dormiglione: mi sono svegliato da solo");
            } catch (InterruptedException e) {
                System.out.println("dormiglione: svegliato da un interrupt, chiudo");
            }
        });

        // Caso 2: thread che calcola e controlla il flag
        Thread calcolatore = new Thread(() -> {
            long n = 0;
            while (!Thread.currentThread().isInterrupted()) {
                n++;                                   // lavoro "infinito"
            }
            System.out.println("calcolatore: interrotto dopo " + n + " giri, chiudo");
        });

        // Caso 3: thread che alterna lavoro e attese (il caso più comune)
        Thread lavoratore = new Thread(() -> {
            int pezzi = 0;
            try {
                while (!Thread.currentThread().isInterrupted()) {
                    pezzi++;                           // produce un pezzo
                    Thread.sleep(100);                 // ...e riposa
                }
            } catch (InterruptedException e) {
                // sleep() AZZERA il flag quando lancia l'eccezione: se il codice
                // chiamante deve saperlo, va ripristinato.
                Thread.currentThread().interrupt();
            }
            System.out.println("lavoratore: prodotti " + pezzi + " pezzi, flag = "
                    + Thread.currentThread().isInterrupted());
        });

        dormiglione.start();
        calcolatore.start();
        lavoratore.start();

        Thread.sleep(1000);                            // lasciamoli lavorare un secondo
        System.out.println("main: invio interrupt() a tutti");
        dormiglione.interrupt();
        calcolatore.interrupt();
        lavoratore.interrupt();

        dormiglione.join();
        calcolatore.join();
        lavoratore.join();
        System.out.println("main: tutti terminati");
    }
}
