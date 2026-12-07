/*
 * Esempio 12 – Livelock: due persone in un corridoio (capitolo 2)
 *
 * Anna e Bruno camminano in un corridoio stretto, uno verso l'altro, sulla
 * stessa corsia. Entrambi sono gentili: se vedono l'altro sulla propria
 * corsia, si spostano sull'altra. Ma guardano e si spostano INSIEME, e si
 * ritrovano di nuovo uno di fronte all'altro... all'infinito.
 *
 * A differenza del deadlock i thread NON sono bloccati: lavorano, cambiano
 * stato, ma non fanno progressi. È un livelock.
 *
 * Parte 1 – Reazione sempre uguale: la situazione resta simmetrica e non
 *           passano mai (ci fermiamo dopo 10 tentativi).
 * Parte 2 – Reazione CASUALE (ognuno si sposta con probabilità 1/2): presto
 *           uno si sposta e l'altro no, e passano. È la stessa idea del
 *           "backoff casuale" usato nelle reti (Ethernet, Wi-Fi).
 *
 * Una CyclicBarrier (modulo 11) fa sì che i due guardino e si muovano
 * esattamente insieme, rendendo il livelock riproducibile.
 *
 * Esecuzione:  java 12-livelock.java
 */
import java.util.concurrent.BrokenBarrierException;
import java.util.concurrent.CyclicBarrier;
import java.util.concurrent.ThreadLocalRandom;

class Livelock {

    public static void main(String[] args) throws InterruptedException {
        System.out.println("--- Parte 1: reazione sempre uguale");
        corridoio(false);
        System.out.println("\n--- Parte 2: reazione casuale");
        corridoio(true);
    }

    static void corridoio(boolean casuale) throws InterruptedException {
        CyclicBarrier insieme = new CyclicBarrier(2);
        Persona anna = new Persona("Anna"), bruno = new Persona("Bruno");
        Thread a = new Thread(() -> anna.cammina(bruno, casuale, insieme));
        Thread b = new Thread(() -> bruno.cammina(anna, casuale, insieme));
        a.start(); b.start();
        a.join();  b.join();
        System.out.println(anna.passato && bruno.passato
                ? "Sono passati entrambi."
                : "Dopo 10 tentativi sono ancora uno di fronte all'altro: livelock.");
    }
}

class Persona {
    final String nome;
    volatile int corsia = 0;            // tutti e due partono dalla corsia 0
    volatile boolean passato = false;

    Persona(String nome) { this.nome = nome; }

    void cammina(Persona altro, boolean casuale, CyclicBarrier insieme) {
        try {
            for (int tentativo = 1; tentativo <= 10; tentativo++) {
                insieme.await();                                    // guardano insieme
                boolean libero = altro.corsia != corsia;
                insieme.await();                                    // decidono insieme
                if (libero) {
                    passato = true;
                    System.out.println(nome + " passa (tentativo " + tentativo + ")");
                    return;
                }
                if (!casuale || ThreadLocalRandom.current().nextBoolean()) {
                    corsia = 1 - corsia;                            // gentilezza: mi sposto
                    System.out.println(nome + " si sposta sulla corsia " + corsia);
                } else {
                    System.out.println(nome + " resta sulla corsia " + corsia);
                }
                Thread.sleep(50);
            }
        } catch (InterruptedException | BrokenBarrierException e) {
            Thread.currentThread().interrupt();
        }
    }
}
