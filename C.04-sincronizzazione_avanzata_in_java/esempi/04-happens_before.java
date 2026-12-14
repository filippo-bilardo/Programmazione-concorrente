/*
 * Esempio 04 – Pubblicare dati con un flag volatile (capitolo 1)
 *
 * Il produttore prepara un messaggio in variabili NORMALI (non volatile)
 * e poi scrive il flag volatile "pronto". Il consumatore aspetta di leggere
 * pronto == true e poi legge il messaggio.
 *
 * È corretto grazie alla relazione happens-before:
 *   (1) scritture normali  →  (2) scrittura volatile di pronto
 *   (3) lettura volatile di pronto che vede true  →  (4) letture normali
 * Regola: tutto ciò che il produttore ha scritto PRIMA di (2) è visibile
 * al consumatore DOPO (3). Se pronto non fosse volatile, il consumatore
 * potrebbe vedere pronto == true ma testo == null o numero == 0.
 *
 * Esecuzione:  java 04-happens_before.java
 */
class HappensBefore {

    static String testo;                 // normale
    static int numero;                   // normale
    static volatile boolean pronto;      // la "bandierina" che pubblica i dati

    public static void main(String[] args) throws InterruptedException {
        int errori = 0;
        for (int prova = 0; prova < 10_000; prova++) {
            testo = null; numero = 0; pronto = false;
            final int atteso = prova;

            Thread produttore = new Thread(() -> {
                testo = "messaggio n. " + atteso;   // (1)
                numero = atteso;                    // (1)
                pronto = true;                      // (2) scrittura volatile: pubblica
            });
            final int[] visto = new int[1];
            final String[] testoVisto = new String[1];
            Thread consumatore = new Thread(() -> {
                while (!pronto) { Thread.onSpinWait(); }   // (3) lettura volatile
                visto[0] = numero;                          // (4) vede i valori di (1)
                testoVisto[0] = testo;
            });
            consumatore.start();
            produttore.start();
            produttore.join();
            consumatore.join();
            if (visto[0] != atteso || testoVisto[0] == null) errori++;
        }
        System.out.println("10.000 pubblicazioni, dati incoerenti visti: " + errori);
        System.out.println("(con il flag volatile devono essere sempre 0)");
    }
}
