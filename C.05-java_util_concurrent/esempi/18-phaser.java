/*
 * Esempio 18 – Phaser: fasi successive con partecipanti variabili (capitolo 4)
 *
 * Un Phaser è una barriera riutilizzabile in cui il numero di partecipanti
 * può CAMBIARE durante l'esecuzione:
 *   register()                  un nuovo partecipante
 *   arriveAndAwaitAdvance()     arriva alla fine della fase e aspetta gli altri
 *   arriveAndDeregister()       arriva e lascia il gruppo (non aspetta)
 *   onAdvance(fase, n)          eseguito a ogni cambio di fase (n = partecipanti
 *                               ancora iscritti); se restituisce true il Phaser termina
 *
 * Scenario: una gita scolastica in tre tappe (museo, pranzo, parco). A ogni
 * tappa il gruppo aspetta che siano arrivati tutti. Uno studente torna a
 * casa dopo il pranzo (si cancella) e uno si unisce al gruppo per il parco.
 *
 * Esecuzione:  java 18-phaser.java
 */
import java.util.concurrent.*;

class PhaserDemo {

    static final String[] TAPPE = {"museo", "pranzo", "parco"};

    public static void main(String[] args) throws InterruptedException {
        Phaser gita = new Phaser(1) {                     // 1 = il professore (il main)
            @Override
            protected boolean onAdvance(int fase, int partecipanti) {
                System.out.printf("== tappa \"%s\" completata; iscritti alla gita da qui in poi: %d ==%n",
                        TAPPE[fase], partecipanti);
                return fase == TAPPE.length - 1;          // dopo l'ultima tappa: fine
            }
        };

        for (String nome : new String[]{"Anna", "Bruno", "Carla"}) avvia(gita, nome, 3);
        avvia(gita, "Dario", 2);                          // torna a casa dopo il pranzo

        gita.arriveAndAwaitAdvance();                     // il professore: museo
        gita.arriveAndAwaitAdvance();                     // il professore: pranzo
        avvia(gita, "Elena", 1);                          // si unisce per il parco
        gita.arriveAndAwaitAdvance();                     // il professore: parco
        System.out.println("Gita finita. Phaser terminato? " + gita.isTerminated());
    }

    static void avvia(Phaser gita, String nome, int tappe) {
        gita.register();                                  // un partecipante in più
        new Thread(() -> {
            for (int t = 0; t < tappe; t++) {
                try { Thread.sleep(ThreadLocalRandom.current().nextInt(100, 400)); }
                catch (InterruptedException e) { return; }
                int fase = gita.getPhase();
                System.out.printf("  %-6s arriva alla tappa \"%s\"%n", nome, TAPPE[fase]);
                if (t == tappe - 1) {
                    gita.arriveAndDeregister();           // ultima tappa per lui: lascia il gruppo
                } else {
                    gita.arriveAndAwaitAdvance();
                }
            }
        }).start();
    }
}
