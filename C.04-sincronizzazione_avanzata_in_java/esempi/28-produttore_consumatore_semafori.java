/*
 * Esempio 28 – Produttore-consumatore con tre semafori (capitolo 4)
 *
 * La soluzione classica di Dijkstra per il buffer limitato:
 *
 *     postiLiberi = Semaphore(N)   quanti posti vuoti ci sono    (aspettano i produttori)
 *     elementi    = Semaphore(0)   quanti elementi da consumare  (aspettano i consumatori)
 *     mutex       = Semaphore(1)   accesso esclusivo all'array
 *
 *   produttore:  postiLiberi.acquire(); mutex.acquire(); inserisci; mutex.release(); elementi.release();
 *   consumatore: elementi.acquire();    mutex.acquire(); estrai;     mutex.release(); postiLiberi.release();
 *
 * Non ci sono while né wait(): i contatori dei semafori SONO le condizioni.
 * L'ordine delle acquire conta: se il produttore prendesse prima il mutex
 * e poi aspettasse un posto libero, a buffer pieno bloccherebbe anche i
 * consumatori (deadlock). Prova a invertirle con INVERTI = true.
 *
 * Confronta con il buffer con wait()/notifyAll() del modulo 10 e con quello
 * con due Condition dell'esempio 20.
 *
 * Esecuzione:  java 28-produttore_consumatore_semafori.java
 */
import java.util.concurrent.Semaphore;

class ProduttoreConsumatoreSemafori {

    static final boolean INVERTI = false;               // true: ordine sbagliato → deadlock

    public static void main(String[] args) throws InterruptedException {
        BufferSemafori buffer = new BufferSemafori(5);
        final int PER_PRODUTTORE = 50_000;
        long[] somme = new long[2];

        Thread[] produttori = new Thread[2];
        for (int p = 0; p < 2; p++) {
            final int base = p * PER_PRODUTTORE;
            produttori[p] = new Thread(() -> {
                try {
                    for (int i = 1; i <= PER_PRODUTTORE; i++) buffer.inserisci(base + i);
                } catch (InterruptedException e) { }
            }, "produttore-" + p);
        }
        Thread[] consumatori = new Thread[2];
        for (int c = 0; c < 2; c++) {
            final int id = c;
            consumatori[c] = new Thread(() -> {
                try {
                    for (int i = 0; i < PER_PRODUTTORE; i++) somme[id] += buffer.estrai();
                } catch (InterruptedException e) { }
            }, "consumatore-" + c);
        }
        long inizio = System.currentTimeMillis();
        for (Thread t : produttori) t.start();
        for (Thread t : consumatori) t.start();
        for (Thread t : produttori) t.join(5000);
        for (Thread t : consumatori) t.join(5000);

        if (produttori[0].isAlive() || consumatori[0].isAlive()) {
            System.out.println("Dopo 5 s i thread sono ancora bloccati: DEADLOCK");
            System.exit(1);
        }
        long n = 2L * PER_PRODUTTORE;
        long attesa = n * (n + 1) / 2;
        System.out.printf("Elementi consumati: %d in %d ms%n", n, System.currentTimeMillis() - inizio);
        System.out.printf("Somma consumata: %d (attesa %d) %s%n",
                somme[0] + somme[1], attesa, somme[0] + somme[1] == attesa ? "✔" : "✘");
    }
}

class BufferSemafori {
    private final int[] dati;
    private int testa = 0, coda = 0;
    private final Semaphore postiLiberi;
    private final Semaphore elementi = new Semaphore(0);
    private final Semaphore mutex = new Semaphore(1);

    BufferSemafori(int capacita) {
        dati = new int[capacita];
        postiLiberi = new Semaphore(capacita);
    }

    void inserisci(int x) throws InterruptedException {
        if (ProduttoreConsumatoreSemafori.INVERTI) {
            mutex.acquire();                              // SBAGLIATO: prende il mutex...
            postiLiberi.acquire();                        // ...e poi aspetta tenendolo
        } else {
            postiLiberi.acquire();                        // 1) aspetta un posto libero
            mutex.acquire();                              // 2) poi entra nella sezione critica
        }
        dati[coda] = x;
        coda = (coda + 1) % dati.length;
        mutex.release();
        elementi.release();                               // 3) un elemento in più da consumare
    }

    int estrai() throws InterruptedException {
        elementi.acquire();                               // aspetta un elemento
        mutex.acquire();
        int x = dati[testa];
        testa = (testa + 1) % dati.length;
        mutex.release();
        postiLiberi.release();                            // un posto in più per i produttori
        return x;
    }
}
