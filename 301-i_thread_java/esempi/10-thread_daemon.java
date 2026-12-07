/*
 * Esempio 10 – Thread daemon (capitolo 2)
 *
 * La JVM termina quando sono finiti tutti i thread NON daemon.
 * I thread daemon sono "di servizio" (es. salvataggio automatico, monitor):
 * vengono chiusi bruscamente quando l'ultimo thread normale termina.
 *
 * Esecuzione:  java 10-thread_daemon.java
 *   Prova poi a commentare setDaemon(true): il programma non terminerà più
 *   da solo (fermalo con Ctrl+C).
 */
class ThreadDaemon {

    public static void main(String[] args) throws InterruptedException {
        Thread autosalvataggio = new Thread(() -> {
            int n = 0;
            while (true) {                                 // ciclo infinito!
                System.out.println("  [autosave] salvataggio n. " + (++n));
                try { Thread.sleep(300); } catch (InterruptedException e) { return; }
            }
        }, "autosave");
        autosalvataggio.setDaemon(true);                   // va impostato PRIMA di start()
        autosalvataggio.start();

        for (int i = 1; i <= 3; i++) {
            System.out.println("main: scrivo il paragrafo " + i);
            Thread.sleep(400);
        }
        System.out.println("main: finito. La JVM termina e chiude anche il daemon.");
        // Attenzione: un daemon può essere interrotto a metà di un'operazione
        // (es. a metà di un file). Non usarlo per lavori che devono completarsi.
    }
}
