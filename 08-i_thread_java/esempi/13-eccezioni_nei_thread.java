/*
 * Esempio 13 – Eccezioni nei thread (capitolo 2)
 *
 * Un'eccezione non gestita in run() termina SOLO quel thread: il main e gli
 * altri thread continuano e il main non riceve l'eccezione (run() non può
 * lanciare eccezioni controllate e nessuno "chiama" run() da cui catturarla).
 * Per non perdere gli errori si usa un UncaughtExceptionHandler, oppure si
 * cattura l'eccezione dentro run() e si salva l'errore in un campo.
 *
 * Esecuzione:  java 13-eccezioni_nei_thread.java
 */
class EccezioniNeiThread {

    public static void main(String[] args) throws InterruptedException {
        Thread difettoso = new Thread(() -> {
            System.out.println("difettoso: divido per zero...");
            int divisore = 0;
            int x = 10 / divisore;                             // ArithmeticException
            System.out.println("non arrivo mai qui " + x);
        }, "difettoso");

        Thread sano = new Thread(() -> {
            for (int i = 1; i <= 3; i++) {
                System.out.println("sano: lavoro " + i);
                try { Thread.sleep(200); } catch (InterruptedException e) { return; }
            }
        }, "sano");

        // Gestore delle eccezioni non catturate (solo per questo thread)
        difettoso.setUncaughtExceptionHandler((t, e) ->
                System.out.println("GESTORE: il thread " + t.getName() + " è morto per " + e));

        difettoso.start();
        sano.start();
        difettoso.join();
        sano.join();
        System.out.println("main: continuo tranquillamente, lo stato di 'difettoso' è " + difettoso.getState());
    }
}
