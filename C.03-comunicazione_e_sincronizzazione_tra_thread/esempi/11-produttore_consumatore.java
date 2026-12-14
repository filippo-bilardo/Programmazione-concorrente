import java.util.ArrayDeque;
import java.util.Queue;

/*
 * Esempio 11 – Produttore-consumatore con buffer limitato (capitolo 2)
 *
 * Due produttori creano ordini e due consumatori li evadono. Il buffer ha
 * capacità 5: i produttori si fermano quando è pieno, i consumatori quando
 * è vuoto. La classe BufferLimitato è un MONITOR: stato privato, metodi
 * synchronized, attese con wait() in un while e risvegli con notifyAll().
 * Terminazione: quando i produttori hanno finito, il main inserisce una
 * "pillola avvelenata" (poison pill) per ogni consumatore.
 *
 * Esecuzione:  java 11-produttore_consumatore.java
 */
class ProduttoreConsumatore {

    static final String FINE = "<FINE>";              // poison pill

    public static void main(String[] args) throws InterruptedException {
        BufferLimitato<String> buffer = new BufferLimitato<>(5);

        Thread[] produttori = new Thread[2];
        for (int p = 0; p < produttori.length; p++) {
            final int id = p + 1;
            produttori[p] = new Thread(() -> {
                try {
                    for (int i = 1; i <= 6; i++) {
                        String ordine = "ordine " + id + "." + i;
                        buffer.inserisci(ordine);
                        System.out.printf("P%d  inserisce %-12s buffer=%d%n", id, ordine, buffer.dimensione());
                        Thread.sleep(50);              // produrre è veloce
                    }
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                }
            });
        }

        Thread[] consumatori = new Thread[2];
        for (int c = 0; c < consumatori.length; c++) {
            final int id = c + 1;
            consumatori[c] = new Thread(() -> {
                try {
                    while (true) {
                        String ordine = buffer.preleva();
                        if (ordine.equals(FINE)) break;
                        System.out.printf("        C%d evade    %-12s buffer=%d%n", id, ordine, buffer.dimensione());
                        Thread.sleep(200);             // evadere è lento: il buffer si riempie
                    }
                    System.out.println("        C" + id + " termina");
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                }
            });
        }

        for (Thread t : produttori) t.start();
        for (Thread t : consumatori) t.start();
        for (Thread t : produttori) t.join();
        for (int i = 0; i < consumatori.length; i++) buffer.inserisci(FINE);   // una pillola per consumatore
        for (Thread t : consumatori) t.join();
        System.out.println("Tutti gli ordini evasi.");
    }
}

class BufferLimitato<T> {
    private final Queue<T> coda = new ArrayDeque<>();
    private final int capacita;

    BufferLimitato(int capacita) { this.capacita = capacita; }

    synchronized void inserisci(T elemento) throws InterruptedException {
        while (coda.size() == capacita) {      // pieno: il produttore aspetta
            wait();
        }
        coda.add(elemento);
        notifyAll();                           // qualcuno può prelevare
    }

    synchronized T preleva() throws InterruptedException {
        while (coda.isEmpty()) {               // vuoto: il consumatore aspetta
            wait();
        }
        T elemento = coda.remove();
        notifyAll();                           // si è liberato un posto
        return elemento;
    }

    synchronized int dimensione() { return coda.size(); }
}
