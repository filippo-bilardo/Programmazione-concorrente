/*
 * Esempio 03 – Che cosa condividono i thread? (capitolo 1)
 *
 * - Gli OGGETTI (nello heap) e i campi static sono CONDIVISI: tutti i thread
 *   del processo li vedono.
 * - Le VARIABILI LOCALI vivono nello STACK di ciascun thread: ogni thread
 *   ha la sua copia privata.
 *
 * Esecuzione:  java 03-memoria_condivisa.java
 */
class MemoriaCondivisa {

    static int[] lavagna = new int[3];            // oggetto nello heap: condiviso

    public static void main(String[] args) throws InterruptedException {
        Thread[] t = new Thread[3];
        for (int i = 0; i < 3; i++) {
            final int id = i;
            t[i] = new Thread(() -> {
                int locale = 0;                   // variabile locale: privata del thread
                for (int k = 0; k < 5; k++) {
                    locale += id + 1;
                }
                lavagna[id] = locale;             // scrive in una cella dell'array condiviso
                System.out.println("Thread " + id + ": la mia variabile locale vale " + locale);
            });
            t[i].start();
        }
        for (Thread x : t) x.join();

        // Il main legge ciò che gli altri thread hanno scritto nella memoria condivisa
        System.out.println("Il main legge la lavagna condivisa: "
                + lavagna[0] + ", " + lavagna[1] + ", " + lavagna[2]);
        // Ogni thread scrive in una cella DIVERSA: nessun conflitto.
        // Se scrivessero tutti nella STESSA cella servirebbe la sincronizzazione (modulo 10).
    }
}
