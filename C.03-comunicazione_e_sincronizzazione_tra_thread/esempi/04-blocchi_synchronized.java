/*
 * Esempio 04 – Blocchi synchronized e lock privati (capitolo 1)
 *
 * Un blocco synchronized(oggetto) { ... } protegge solo le istruzioni
 * necessarie e permette di scegliere QUALE lock usare.
 * Qui un oggetto ha due contatori INDIPENDENTI (visite e download):
 * con un lock per ciascuno, i thread che aggiornano contatori diversi non
 * si ostacolano. Usare oggetti lock privati evita anche che codice esterno
 * possa prendere il nostro lock per errore.
 *
 * Esecuzione:  java 04-blocchi_synchronized.java
 */
class BlocchiSynchronized {

    public static void main(String[] args) throws InterruptedException {
        Statistiche s = new Statistiche();
        Thread visitatori = new Thread(() -> { for (int i = 0; i < 2_000_000; i++) s.nuovaVisita(); });
        Thread scaricatori = new Thread(() -> { for (int i = 0; i < 2_000_000; i++) s.nuovoDownload("file.zip"); });
        long t0 = System.nanoTime();
        visitatori.start();
        scaricatori.start();
        visitatori.join();
        scaricatori.join();
        System.out.printf("visite=%,d download=%,d ultimo=%s in %.1f ms%n",
                s.visite(), s.download(), s.ultimoFile(), (System.nanoTime() - t0) / 1e6);
    }
}

class Statistiche {
    private final Object lockVisite = new Object();     // lock dedicati e privati
    private final Object lockDownload = new Object();
    private long visite = 0;
    private long download = 0;
    private String ultimoFile = "-";

    void nuovaVisita() {
        // ...qui potrebbe esserci codice che non tocca dati condivisi (fuori dal lock)
        synchronized (lockVisite) {
            visite++;
        }
    }

    void nuovoDownload(String file) {
        synchronized (lockDownload) {                   // download e ultimoFile cambiano INSIEME:
            download++;                                 // stesso lock per entrambi
            ultimoFile = file;
        }
    }

    long visite()      { synchronized (lockVisite)   { return visite; } }
    long download()    { synchronized (lockDownload) { return download; } }
    String ultimoFile(){ synchronized (lockDownload) { return ultimoFile; } }
}
