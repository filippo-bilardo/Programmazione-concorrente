/*
 * Esempio 11 – I filosofi a cena (capitolo 2)
 *
 * Cinque filosofi siedono a un tavolo rotondo; tra due filosofi c'è una
 * forchetta (5 in tutto). Per mangiare un filosofo deve prendere ENTRAMBE
 * le forchette vicine: prima la sinistra, poi la destra.
 *
 * Parte 1 – Versione ingenua: tutti prendono prima la sinistra. Se tutti
 *           la prendono insieme, ognuno aspetta la destra, che è la sinistra
 *           del vicino: deadlock (attesa circolare). Una pausa tra le due
 *           forchette rende il deadlock quasi certo.
 * Parte 2 – Ordine delle risorse: ogni filosofo prende prima la forchetta
 *           con il numero MINORE. L'ultimo filosofo quindi prende prima la
 *           destra: il ciclo si rompe e tutti mangiano.
 *
 * Esecuzione:  java 11-filosofi_a_cena.java
 */
class FilosofiACena {

    static final int N = 5;

    public static void main(String[] args) throws InterruptedException {
        System.out.println("--- Parte 1: tutti prendono prima la sinistra");
        cena(false);
        System.out.println("\n--- Parte 2: prima la forchetta con il numero minore");
        cena(true);
    }

    static void cena(boolean ordinati) throws InterruptedException {
        Object[] forchetta = new Object[N];
        for (int i = 0; i < N; i++) forchetta[i] = new Object();
        int[] pasti = new int[N];
        Thread[] filosofo = new Thread[N];

        for (int i = 0; i < N; i++) {
            final int id = i;
            int sinistra = i, destra = (i + 1) % N;
            int prima = ordinati ? Math.min(sinistra, destra) : sinistra;
            int seconda = ordinati ? Math.max(sinistra, destra) : destra;
            filosofo[i] = new Thread(() -> {
                for (int k = 0; k < 3; k++) {
                    pausa(10);                                  // pensa
                    synchronized (forchetta[prima]) {
                        pausa(50);                              // allunga la mano verso l'altra forchetta
                        synchronized (forchetta[seconda]) {
                            pasti[id]++;                        // mangia
                            pausa(10);
                        }
                    }
                }
            }, "Filosofo-" + i);
            filosofo[i].setDaemon(true);
            filosofo[i].start();
        }
        for (Thread f : filosofo) f.join(3000);

        int bloccati = 0;
        StringBuilder s = new StringBuilder("Pasti:");
        for (int i = 0; i < N; i++) {
            s.append(' ').append(pasti[i]);
            if (filosofo[i].getState() == Thread.State.BLOCKED) bloccati++;
        }
        System.out.println(s);
        System.out.println(bloccati == 0
                ? "Tutti hanno mangiato 3 volte: nessun deadlock."
                : "DEADLOCK: " + bloccati + " filosofi BLOCKED per sempre, ognuno con una forchetta in mano.");
    }

    static void pausa(int ms) {
        try { Thread.sleep(ms); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
    }
}
