/*
 * Esempio 12 – Alternanza stretta: ping, pong, ping, pong... (capitolo 2)
 *
 * Due thread devono stampare a turno. Una variabile condivisa "turno"
 * dice chi deve giocare; ciascun thread aspetta (wait) finché non è il suo
 * turno, gioca, passa il turno all'altro e lo sveglia (notifyAll).
 * Senza coordinamento l'ordine delle stampe sarebbe casuale.
 *
 * Esecuzione:  java 12-ping_pong.java
 */
class PingPong {

    public static void main(String[] args) throws InterruptedException {
        Tavolo tavolo = new Tavolo();
        Thread ping = new Thread(() -> tavolo.gioca("ping", 0, 5));
        Thread pong = new Thread(() -> tavolo.gioca("pong", 1, 5));
        pong.start();                 // anche se pong parte per primo, inizia ping
        ping.start();
        ping.join();
        pong.join();
    }
}

class Tavolo {
    private int turno = 0;            // 0 = tocca a ping, 1 = tocca a pong

    synchronized void gioca(String colpo, int mioTurno, int volte) {
        try {
            for (int i = 0; i < volte; i++) {
                while (turno != mioTurno) {
                    wait();
                }
                System.out.println(colpo);
                turno = 1 - mioTurno;     // passa il turno
                notifyAll();
            }
        } catch (InterruptedException e) {
            Thread.currentThread().interrupt();
        }
    }
}
