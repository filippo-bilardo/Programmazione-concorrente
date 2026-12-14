/*
 * Esempio 15 – Il barbiere addormentato (capitolo 2)
 *
 * Un negozio ha un barbiere, una poltrona e una sala d'attesa con 3 sedie.
 *   - Se non ci sono clienti, il barbiere dorme (wait) sulla poltrona.
 *   - Un cliente che arriva sveglia il barbiere; se il barbiere è occupato
 *     si siede in sala d'attesa; se le sedie sono tutte occupate se ne va.
 *   - Finito un taglio, il barbiere chiama il prossimo cliente in attesa.
 *
 * Il problema mostra due attese che si incrociano (barbiere che aspetta
 * clienti, clienti che aspettano il barbiere) e una risorsa limitata.
 * Qui ogni cliente aspetta anche la FINE del proprio taglio.
 *
 * Esecuzione:  java 15-barbiere_addormentato.java
 */
import java.util.ArrayDeque;
import java.util.Queue;
import java.util.concurrent.ThreadLocalRandom;

class BarbiereAddormentato {

    public static void main(String[] args) throws InterruptedException {
        Negozio negozio = new Negozio(3);
        Thread barbiere = new Thread(negozio::lavora, "Barbiere");
        barbiere.setDaemon(true);                       // lavora finché il programma è vivo
        barbiere.start();

        Thread[] clienti = new Thread[12];
        for (int i = 0; i < clienti.length; i++) {
            final int n = i + 1;
            clienti[i] = new Thread(() -> negozio.entra(n), "Cliente-" + n);
            clienti[i].start();
            pausa(ThreadLocalRandom.current().nextInt(20, 120));   // arrivi casuali
        }
        for (Thread c : clienti) c.join();
        System.out.printf("Serviti: %d, andati via perché il negozio era pieno: %d%n",
                negozio.serviti(), negozio.persi());
    }

    static void pausa(int ms) {
        try { Thread.sleep(ms); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
    }
}

class Negozio {
    private final int sedie;
    private final Queue<Integer> sala = new ArrayDeque<>();   // clienti in attesa
    private int inServizio = 0;                                // cliente sulla poltrona (0 = nessuno)
    private int serviti = 0, persi = 0;

    Negozio(int sedie) { this.sedie = sedie; }

    /** Thread cliente. */
    void entra(int n) {
        synchronized (this) {
            if (sala.size() == sedie) {
                persi++;
                System.out.println("Cliente " + n + ": sala piena, me ne vado");
                return;
            }
            sala.add(n);
            System.out.println("Cliente " + n + ": mi siedo (in attesa: " + sala.size() + ")");
            notifyAll();                                       // sveglia il barbiere se dorme
            try {
                // aspetta di essere servito: prima il proprio turno, poi la fine del taglio
                while (sala.contains(n) || inServizio == n) wait();
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
        }
        System.out.println("Cliente " + n + ": capelli tagliati, arrivederci");
    }

    /** Thread barbiere. */
    void lavora() {
        try {
            while (true) {
                int cliente;
                synchronized (this) {
                    while (sala.isEmpty()) {
                        System.out.println("Barbiere: nessuno... dormo");
                        wait();
                    }
                    cliente = sala.remove();
                    inServizio = cliente;
                }
                System.out.println("Barbiere: taglio i capelli al cliente " + cliente);
                Thread.sleep(150);                              // il taglio, fuori dal lock
                synchronized (this) {
                    inServizio = 0;
                    serviti++;
                    notifyAll();                                // il cliente può andare
                }
            }
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
    }

    synchronized int serviti() { return serviti; }
    synchronized int persi() { return persi; }
}
