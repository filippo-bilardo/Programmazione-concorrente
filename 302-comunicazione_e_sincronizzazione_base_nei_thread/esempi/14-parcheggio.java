import java.util.concurrent.ThreadLocalRandom;

/*
 * Esempio 14 – Un monitor completo: il parcheggio (capitolo 2)
 *
 * Un parcheggio ha 3 posti e 8 auto. Un'auto entra se c'è posto,
 * altrimenti aspetta davanti alla sbarra; quando un'auto esce libera un
 * posto e sveglia chi aspetta. Il Parcheggio è un MONITOR:
 *   - stato privato (posti liberi),
 *   - metodi synchronized,
 *   - wait() in un while sulla condizione "posto libero",
 *   - notifyAll() quando la condizione può essere cambiata.
 *
 * Esecuzione:  java 14-parcheggio.java
 */
class ParcheggioDemo {

    public static void main(String[] args) throws InterruptedException {
        Parcheggio p = new Parcheggio(3);
        Thread[] auto = new Thread[8];
        for (int i = 0; i < auto.length; i++) {
            String targa = "AUTO-" + (i + 1);
            auto[i] = new Thread(() -> {
                try {
                    p.entra(targa);
                    Thread.sleep(ThreadLocalRandom.current().nextInt(300, 1000));  // sosta
                    p.esci(targa);
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                }
            });
            auto[i].start();
        }
        for (Thread a : auto) a.join();
        System.out.println("Parcheggio vuoto, posti liberi: " + p.liberi());
    }
}

class Parcheggio {
    private int liberi;

    Parcheggio(int posti) { liberi = posti; }

    synchronized void entra(String targa) throws InterruptedException {
        while (liberi == 0) {
            System.out.println(targa + " attende davanti alla sbarra");
            wait();
        }
        liberi--;
        System.out.println(targa + " entra     (liberi: " + liberi + ")");
    }

    synchronized void esci(String targa) {
        liberi++;
        System.out.println(targa + " esce      (liberi: " + liberi + ")");
        notifyAll();
    }

    synchronized int liberi() { return liberi; }
}
