/*
 * Esempio 08 – False sharing (capitolo 1)
 *
 * Due thread incrementano ciascuno il PROPRIO contatore: nessun dato è
 * condiviso, quindi non serve sincronizzazione. Eppure, se i due contatori
 * sono vicini in memoria, il programma è molto più lento.
 *
 * Motivo: la cache scambia la memoria a blocchi di 64 byte (linee di cache).
 * Se i due contatori stanno nella stessa linea, ogni scrittura di un core
 * invalida la copia dell'altro core, e la linea "rimbalza" tra i due.
 * Distanziando i contatori di almeno 64 byte (8 long) il problema sparisce.
 *
 * Ogni incremento è scritto in memoria con setOpaque (altrimenti il JIT
 * terrebbe il valore in un registro e scriverebbe una volta sola alla fine).
 *
 * Esecuzione:  java 08-false_sharing.java
 */
import java.util.concurrent.atomic.AtomicLongArray;

class FalseSharing {

    static final long GIRI = 50_000_000L;

    public static void main(String[] args) throws InterruptedException {
        for (int prova = 1; prova <= 3; prova++) {
            System.out.printf("Prova %d:  vicini %5d ms   distanti %5d ms%n",
                    prova, misura(1), misura(16));
        }
        System.out.println("vicini   = celle 0 e 1   (stessa linea di cache)");
        System.out.println("distanti = celle 0 e 16  (128 byte di distanza)");
    }

    /** Due thread incrementano le celle 0 e "distanza" dello stesso array. */
    static long misura(int distanza) throws InterruptedException {
        AtomicLongArray celle = new AtomicLongArray(32);
        // setOpaque obbliga a scrivere davvero in memoria a ogni giro,
        // senza le barriere più costose di una scrittura volatile.
        Thread a = new Thread(() -> { for (long i = 0; i < GIRI; i++) celle.setOpaque(0, celle.getPlain(0) + 1); });
        Thread b = new Thread(() -> { for (long i = 0; i < GIRI; i++) celle.setOpaque(distanza, celle.getPlain(distanza) + 1); });
        long t0 = System.nanoTime();
        a.start(); b.start();
        a.join();  b.join();
        return (System.nanoTime() - t0) / 1_000_000;
    }
}
