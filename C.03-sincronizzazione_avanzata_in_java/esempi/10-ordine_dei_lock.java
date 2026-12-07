/*
 * Esempio 10 – Evitare il deadlock con un ordine fisso dei lock (capitolo 2)
 *
 * Una banca con un lock PER CONTO (più parallelismo di un lock unico):
 * un trasferimento deve prendere i lock di DUE conti. Se un thread prende
 * A poi B e un altro B poi A, prima o poi c'è un deadlock (attesa circolare).
 *
 * Soluzione: tutti i thread prendono i lock nello STESSO ordine, per
 * esempio dal conto con il numero più piccolo. Così un ciclo di attese
 * non può formarsi.
 *
 * Quattro cassieri fanno 200.000 trasferimenti casuali ciascuno; il totale
 * deve restare invariato e il programma deve terminare.
 *
 * Esecuzione:  java 10-ordine_dei_lock.java
 */
import java.util.concurrent.ThreadLocalRandom;

class OrdineDeiLock {

    public static void main(String[] args) throws InterruptedException {
        Conto[] conti = new Conto[5];
        for (int i = 0; i < conti.length; i++) conti[i] = new Conto(i, 1000);

        Thread[] cassieri = new Thread[4];
        long t0 = System.nanoTime();
        for (int c = 0; c < cassieri.length; c++) {
            cassieri[c] = new Thread(() -> {
                ThreadLocalRandom r = ThreadLocalRandom.current();
                for (int k = 0; k < 200_000; k++) {
                    int da = r.nextInt(conti.length), a = r.nextInt(conti.length);
                    if (da != a) Conto.trasferisci(conti[da], conti[a], r.nextInt(1, 50));
                }
            });
            cassieri[c].start();
        }
        for (Thread t : cassieri) t.join();

        long totale = 0;
        for (Conto c : conti) totale += c.saldo();
        System.out.printf("Totale finale: %d (atteso 5000) in %d ms, nessun deadlock%n",
                totale, (System.nanoTime() - t0) / 1_000_000);
    }
}

class Conto {
    private final int numero;
    private long saldo;

    Conto(int numero, long saldo) { this.numero = numero; this.saldo = saldo; }

    synchronized long saldo() { return saldo; }

    static boolean trasferisci(Conto da, Conto a, long importo) {
        // Ordine globale: prima il lock del conto con numero minore.
        Conto primo   = da.numero < a.numero ? da : a;
        Conto secondo = da.numero < a.numero ? a : da;
        synchronized (primo) {
            synchronized (secondo) {
                if (da.saldo < importo) return false;
                da.saldo -= importo;
                a.saldo += importo;
                return true;
            }
        }
    }
}
