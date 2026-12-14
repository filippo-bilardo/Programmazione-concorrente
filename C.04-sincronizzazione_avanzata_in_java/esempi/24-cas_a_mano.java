/*
 * Esempio 24 – Compare-And-Swap: il ciclo di tentativi (capitolo 3)
 *
 * Le classi atomiche si basano su un'istruzione del processore,
 * Compare-And-Swap (CAS): "se la variabile vale ancora A, scrivi B,
 * altrimenti non fare nulla e dimmi che non ci sei riuscito".
 *
 * Con CAS si costruisce qualsiasi aggiornamento senza lock, ripetendo:
 *
 *     do {
 *         vecchio = valore.get();          // 1) leggi
 *         nuovo = f(vecchio);              // 2) calcola
 *     } while (!valore.compareAndSet(vecchio, nuovo));   // 3) prova a scrivere
 *
 * Se un altro thread ha cambiato il valore tra 1) e 3), il CAS fallisce
 * e si riprova con il valore aggiornato. Nessun thread si blocca mai:
 * al peggio qualcuno ripete il calcolo.
 *
 * Il programma realizza così un contatore "a passo variabile" e conta
 * quante volte il CAS è fallito per la contesa.
 *
 * Esecuzione:  java 24-cas_a_mano.java
 */
import java.util.concurrent.atomic.AtomicLong;

class CasAMano {

    static final AtomicLong valore = new AtomicLong();
    static final AtomicLong tentativiFalliti = new AtomicLong();

    /** Aggiunge il quadrato di k, con un ciclo CAS scritto a mano. */
    static void aggiungiQuadrato(long k) {
        long vecchio, nuovo;
        do {
            vecchio = valore.get();
            nuovo = vecchio + k * k;
            if (valore.compareAndSet(vecchio, nuovo)) return;
            tentativiFalliti.incrementAndGet();          // qualcuno ci ha preceduto: riprova
        } while (true);
    }

    public static void main(String[] args) throws InterruptedException {
        final int N = 4, GIRI = 500_000;
        Thread[] t = new Thread[N];
        for (int i = 0; i < N; i++) {
            t[i] = new Thread(() -> { for (int k = 1; k <= GIRI; k++) aggiungiQuadrato(k % 10); });
            t[i].start();
        }
        for (Thread x : t) x.join();

        long atteso = 0;
        for (int k = 1; k <= GIRI; k++) atteso += (long) (k % 10) * (k % 10);
        atteso *= N;
        System.out.printf("Valore: %,d (atteso %,d) → %s%n", valore.get(), atteso, valore.get() == atteso ? "OK" : "ERRORE");
        System.out.printf("CAS falliti e ripetuti: %,d su %,d aggiornamenti (%.1f%%)%n",
                tentativiFalliti.get(), (long) N * GIRI, 100.0 * tentativiFalliti.get() / ((long) N * GIRI));
    }
}
