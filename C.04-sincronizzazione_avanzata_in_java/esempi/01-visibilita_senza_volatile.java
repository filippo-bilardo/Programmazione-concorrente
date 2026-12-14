/*
 * Esempio 01 – Un thread che non vede la modifica (capitolo 1)
 *
 * Il thread "lavoratore" gira finché il flag "fermati" è false.
 * Dopo mezzo secondo il main mette fermati = true... ma il lavoratore
 * spesso NON si ferma MAI: il compilatore JIT, vedendo che nel ciclo
 * nessuno modifica il flag, legge il valore una volta sola e trasforma
 * il ciclo in un ciclo infinito. È legale: senza volatile o synchronized
 * il Java Memory Model non garantisce che una scrittura di un thread
 * diventi visibile a un altro.
 *
 * Il risultato dipende dalla JVM e dalla macchina: se il thread si ferma,
 * esegui di nuovo. Il main aspetta al massimo 3 secondi, poi termina comunque
 * (il lavoratore è daemon).
 *
 * Esecuzione:  java 01-visibilita_senza_volatile.java
 */
class VisibilitaSenzaVolatile {

    static boolean fermati = false;        // NON volatile: è proprio questo il problema

    public static void main(String[] args) throws InterruptedException {
        Thread lavoratore = new Thread(() -> {
            long giri = 0;
            while (!fermati) {
                giri++;                    // nessuna sincronizzazione nel ciclo
            }
            System.out.println("Lavoratore: mi fermo dopo " + giri + " giri");
        });
        lavoratore.setDaemon(true);
        lavoratore.start();

        Thread.sleep(500);                 // lascia tempo al JIT di ottimizzare il ciclo
        fermati = true;
        System.out.println("Main: fermati = true");

        lavoratore.join(3000);
        if (lavoratore.isAlive()) {
            System.out.println("Dopo 3 secondi il lavoratore gira ancora: non ha mai visto fermati = true!");
            System.out.println("Stato del lavoratore: " + lavoratore.getState());
        } else {
            System.out.println("Questa volta il lavoratore si è fermato: prova a eseguire di nuovo.");
        }
    }
}
