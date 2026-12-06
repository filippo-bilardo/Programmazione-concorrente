/*
 * Esempio 06 – start() oppure run()? (capitolo 2)
 *
 * run() è un metodo normale: chiamarlo direttamente lo esegue nel thread
 * CORRENTE, in modo sequenziale. Solo start() crea un nuovo thread.
 * Errore classico dei principianti!
 *
 * Esecuzione:  java 06-start_vs_run.java
 */
class StartVsRun {

    public static void main(String[] args) throws InterruptedException {
        Runnable lavoro = () -> {
            System.out.println("  lavoro eseguito dal thread: " + Thread.currentThread().getName());
            try { Thread.sleep(500); } catch (InterruptedException e) { }
        };

        System.out.println("1) Chiamo run() due volte:");
        long t0 = System.currentTimeMillis();
        new Thread(lavoro, "worker-A").run();     // SBAGLIATO: nessun nuovo thread
        new Thread(lavoro, "worker-B").run();
        System.out.println("   durata: " + (System.currentTimeMillis() - t0) + " ms (sequenziale)\n");

        System.out.println("2) Chiamo start() due volte:");
        t0 = System.currentTimeMillis();
        Thread a = new Thread(lavoro, "worker-A");
        Thread b = new Thread(lavoro, "worker-B");
        a.start();                                 // GIUSTO: due nuovi thread
        b.start();
        a.join();
        b.join();
        System.out.println("   durata: " + (System.currentTimeMillis() - t0) + " ms (concorrente)\n");

        System.out.println("3) Un thread non si può avviare due volte:");
        try {
            a.start();
        } catch (IllegalThreadStateException e) {
            System.out.println("   IllegalThreadStateException: un thread terminato non riparte");
        }
    }
}
