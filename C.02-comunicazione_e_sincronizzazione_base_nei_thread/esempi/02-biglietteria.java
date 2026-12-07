/*
 * Esempio 02 – Controlla-poi-agisci (check-then-act) (capitolo 1)
 *
 * Una biglietteria ha 10 posti. Quattro casse vendono biglietti in parallelo:
 *     if (posti > 0) {   // controlla
 *         ...            // (stampa il biglietto: richiede tempo)
 *         posti--;       // agisci
 *     }
 * Tra il controllo e l'azione un'altra cassa può vendere lo stesso posto:
 * si vendono più biglietti dei posti disponibili (overbooking).
 * La sleep allarga di proposito la "finestra" pericolosa per rendere il
 * problema visibile a ogni esecuzione; nei programmi reali la finestra è
 * piccolissima e il bug compare raramente, ma compare.
 *
 * Esecuzione:  java 02-biglietteria.java
 */
class BiglietteriaSbagliata {

    static int posti = 10;
    static int venduti = 0;

    static void vendi(String cassa) {
        if (posti > 0) {                                    // 1) controlla
            try { Thread.sleep(10); } catch (InterruptedException e) { }  // stampa biglietto
            posti--;                                        // 2) agisci
            venduti++;
            System.out.println(cassa + " vende un biglietto, posti rimasti: " + posti);
        }
    }

    public static void main(String[] args) throws InterruptedException {
        Thread[] casse = new Thread[4];
        for (int i = 0; i < casse.length; i++) {
            final String nome = "Cassa" + (i + 1);
            casse[i] = new Thread(() -> {
                for (int k = 0; k < 5; k++) vendi(nome);
            });
            casse[i].start();
        }
        for (Thread c : casse) c.join();
        System.out.println("\nBiglietti venduti: " + venduti + " su 10 posti  → posti = " + posti);
        // Correzione: rendi vendi() "static synchronized" e riesegui (esercizio 03).
    }
}
