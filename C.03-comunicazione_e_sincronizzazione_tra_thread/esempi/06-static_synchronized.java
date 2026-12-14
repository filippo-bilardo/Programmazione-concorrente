/*
 * Esempio 06 – Quale lock sto usando? Metodi static synchronized (capitolo 1)
 *
 * Errore frequente: proteggere un campo STATIC con un metodo synchronized
 * di ISTANZA. Ogni oggetto ha il proprio lock, quindi thread che usano
 * oggetti diversi non si escludono affatto.
 * Un metodo "static synchronized" usa invece il lock della CLASSE
 * (Sportello.class), unico per tutti.
 *
 * Esecuzione:  java 06-static_synchronized.java
 */
class StaticSynchronized {

    public static void main(String[] args) throws InterruptedException {
        Thread[] t = new Thread[4];
        for (int i = 0; i < t.length; i++) {
            Sportello s = new Sportello();            // ogni thread ha il SUO sportello
            t[i] = new Thread(() -> {
                for (int k = 0; k < 500_000; k++) {
                    s.serviSbagliato();
                    Sportello.serviCorretto();
                }
            });
            t[i].start();
        }
        for (Thread x : t) x.join();
        System.out.printf("Lock di istanza:  %,d clienti (attesi %,d)%n", Sportello.clientiSbagliato, 2_000_000);
        System.out.printf("Lock della classe: %,d clienti (attesi %,d)%n", Sportello.clientiCorretto, 2_000_000);
    }
}

class Sportello {
    static int clientiSbagliato = 0;    // condivisi da TUTTI gli sportelli
    static int clientiCorretto = 0;

    synchronized void serviSbagliato() {          // lock = this (uno diverso per ogni sportello!)
        clientiSbagliato++;
    }

    static synchronized void serviCorretto() {    // lock = Sportello.class (uno solo)
        clientiCorretto++;
    }
}
