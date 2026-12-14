/*
 * Esempio 17 – CyclicBarrier: ritrovarsi a ogni passo (capitolo 4)
 *
 * Una CyclicBarrier(N, azione) è un punto di ritrovo per N thread:
 *   await()  aspetta che tutti gli N thread siano arrivati alla barriera;
 *            quando arriva l'ultimo, viene eseguita l'AZIONE e tutti ripartono.
 * È "ciclica": dopo l'apertura si può riusare per il passo successivo.
 *
 * Scenario: una simulazione a passi. Una lastra di metallo è divisa in 4
 * strisce, una per thread. A ogni passo ogni thread calcola la nuova
 * temperatura della sua striscia; nessuno può iniziare il passo successivo
 * finché TUTTI non hanno finito quello corrente (i bordi dipendono dai
 * vicini). L'azione della barriera stampa lo stato e scambia i buffer.
 *
 * Esecuzione:  java 17-cyclic_barrier.java
 */
import java.util.Arrays;
import java.util.concurrent.*;

class CyclicBarrierDemo {

    static final int CELLE = 16, THREAD = 4, PASSI = 6;
    static double[] attuale = new double[CELLE], prossimo = new double[CELLE];
    static int passo = 0;

    public static void main(String[] args) throws InterruptedException {
        attuale[0] = 100;                                 // estremo sinistro caldo, il resto a 0
        stampa();
        CyclicBarrier barriera = new CyclicBarrier(THREAD, () -> {
            // eseguita dall'ultimo thread arrivato, con tutti gli altri fermi
            double[] t = attuale; attuale = prossimo; prossimo = t;
            passo++;
            stampa();
        });

        Thread[] lavoratori = new Thread[THREAD];
        int fetta = CELLE / THREAD;
        for (int k = 0; k < THREAD; k++) {
            final int da = k * fetta, a = da + fetta;
            lavoratori[k] = new Thread(() -> {
                try {
                    for (int p = 0; p < PASSI; p++) {
                        for (int i = da; i < a; i++) {
                            if (i == 0) { prossimo[i] = 100; continue; }        // sorgente di calore
                            double dx = i + 1 < CELLE ? attuale[i + 1] : attuale[i];
                            prossimo[i] = (attuale[i - 1] + attuale[i] + dx) / 3;
                        }
                        barriera.await();                 // aspetta gli altri, poi passo successivo
                    }
                } catch (InterruptedException | BrokenBarrierException e) {
                    Thread.currentThread().interrupt();
                }
            });
            lavoratori[k].start();
        }
        for (Thread t : lavoratori) t.join();
    }

    static void stampa() {
        StringBuilder sb = new StringBuilder(String.format("passo %d: ", passo));
        for (double v : attuale) sb.append(String.format("%3.0f ", v));
        System.out.println(sb);
    }
}
