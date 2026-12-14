/*
 * Esempio 14 – Il problema dei lettori-scrittori (capitolo 2)
 *
 * Un documento condiviso viene letto spesso e modificato di rado.
 *   - Più LETTORI possono leggere contemporaneamente (non modificano nulla).
 *   - Uno SCRITTORE deve essere da solo: niente altri scrittori né lettori.
 *
 * Con un semplice synchronized anche i lettori si escluderebbero a vicenda,
 * sprecando parallelismo. Il monitor qui sotto tiene il conto di lettori
 * attivi e scrittori, e dà PRIORITÀ agli scrittori in attesa: altrimenti un
 * flusso continuo di lettori potrebbe lasciarli in starvation.
 *
 * Il programma verifica le regole (mai lettori e scrittori insieme, mai due
 * scrittori) e stampa il massimo di lettori contemporanei.
 *
 * Esecuzione:  java 14-lettori_scrittori.java
 */
import java.util.concurrent.ThreadLocalRandom;

class LettoriScrittori {

    public static void main(String[] args) throws InterruptedException {
        Documento doc = new Documento();
        Thread[] t = new Thread[7];
        for (int i = 0; i < 5; i++) {
            t[i] = new Thread(() -> {
                for (int k = 0; k < 20; k++) {
                    try {
                        doc.inizioLettura();
                        try { pausa(20); } finally { doc.fineLettura(); }   // legge
                        pausa(ThreadLocalRandom.current().nextInt(5, 20));
                    } catch (InterruptedException e) { return; }
                }
            }, "Lettore-" + i);
        }
        for (int i = 5; i < 7; i++) {
            t[i] = new Thread(() -> {
                for (int k = 0; k < 5; k++) {
                    try {
                        pausa(ThreadLocalRandom.current().nextInt(50, 150));
                        doc.inizioScrittura();
                        try { pausa(30); } finally { doc.fineScrittura(); } // scrive
                    } catch (InterruptedException e) { return; }
                }
            }, "Scrittore-" + i);
        }
        for (Thread x : t) x.start();
        for (Thread x : t) x.join();
        System.out.println("Massimo di lettori contemporanei: " + doc.maxLettori());
        System.out.println("Violazioni delle regole: " + doc.violazioni());
    }

    static void pausa(int ms) {
        try { Thread.sleep(ms); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
    }
}

class Documento {
    private int lettoriAttivi = 0;
    private boolean scrittoreAttivo = false;
    private int scrittoriInAttesa = 0;
    private int maxLettori = 0, violazioni = 0;

    synchronized void inizioLettura() throws InterruptedException {
        // Aspetta se c'è uno scrittore attivo O in attesa (priorità agli scrittori)
        while (scrittoreAttivo || scrittoriInAttesa > 0) wait();
        lettoriAttivi++;
        maxLettori = Math.max(maxLettori, lettoriAttivi);
    }

    synchronized void fineLettura() {
        lettoriAttivi--;
        if (lettoriAttivi == 0) notifyAll();          // forse uno scrittore può entrare
    }

    synchronized void inizioScrittura() throws InterruptedException {
        scrittoriInAttesa++;
        try {
            while (scrittoreAttivo || lettoriAttivi > 0) wait();
        } finally {
            scrittoriInAttesa--;
        }
        scrittoreAttivo = true;
        System.out.println(Thread.currentThread().getName() + " scrive (lettori attivi: " + lettoriAttivi + ")");
        if (lettoriAttivi > 0) violazioni++;
    }

    synchronized void fineScrittura() {
        scrittoreAttivo = false;
        notifyAll();                                  // lettori e scrittori in attesa
    }

    synchronized int maxLettori() { return maxLettori; }
    synchronized int violazioni() { return violazioni; }
}
