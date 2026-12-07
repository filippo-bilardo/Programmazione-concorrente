/*
 * Esempio 01 – Sequenziale e concorrente a confronto (capitolo 1)
 *
 * Simuliamo tre "download" che passano quasi tutto il tempo ad ASPETTARE
 * la rete (qui l'attesa è simulata con Thread.sleep).
 * - Versione sequenziale: un download dopo l'altro → il tempo totale è la SOMMA.
 * - Versione concorrente: un thread per download → il tempo totale è circa
 *   quello del download più LUNGO, perché le attese si sovrappongono.
 *
 * Esecuzione:  java 01-sequenziale_vs_concorrente.java
 */
class SequenzialeVsConcorrente {

    static void scarica(String file, int millisecondi) {
        System.out.println("  inizio " + file + "  [" + Thread.currentThread().getName() + "]");
        try {
            Thread.sleep(millisecondi);           // attesa della "rete"
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
        System.out.println("  fine   " + file);
    }

    public static void main(String[] args) throws InterruptedException {
        String[] file = {"foto.jpg", "video.mp4", "musica.mp3"};
        int[] durata = {1000, 2000, 1500};

        System.out.println("=== Versione sequenziale ===");
        long t0 = System.currentTimeMillis();
        for (int i = 0; i < file.length; i++) {
            scarica(file[i], durata[i]);
        }
        System.out.println("Tempo totale: " + (System.currentTimeMillis() - t0) + " ms\n");

        System.out.println("=== Versione concorrente (un thread per download) ===");
        t0 = System.currentTimeMillis();
        Thread[] thread = new Thread[file.length];
        for (int i = 0; i < file.length; i++) {
            final int k = i;                      // le lambda vogliono variabili "effettivamente final"
            thread[i] = new Thread(() -> scarica(file[k], durata[k]), "download-" + k);
            thread[i].start();                    // parte SUBITO, il main prosegue
        }
        for (Thread t : thread) {
            t.join();                             // il main aspetta che tutti abbiano finito
        }
        System.out.println("Tempo totale: " + (System.currentTimeMillis() - t0) + " ms");
    }
}
