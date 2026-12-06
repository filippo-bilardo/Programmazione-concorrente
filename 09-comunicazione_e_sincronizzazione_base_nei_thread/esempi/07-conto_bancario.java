/*
 * Esempio 07 – Un conto bancario thread-safe (capitolo 1)
 *
 * Più titolari usano lo stesso conto contemporaneamente. La classe Conto
 * protegge il proprio stato: il campo saldo è private e TUTTI i metodi che
 * lo leggono o lo modificano sono synchronized, compreso il controllo
 * "saldo sufficiente?" che deve stare nella STESSA sezione critica del
 * prelievo (check-then-act atomico).
 * Invariante verificato alla fine: saldo finale = iniziale + versato - prelevato
 * e il saldo non diventa mai negativo.
 *
 * Esecuzione:  java 07-conto_bancario.java
 */
import java.util.concurrent.ThreadLocalRandom;

class ContoBancario {

    public static void main(String[] args) throws InterruptedException {
        Conto conto = new Conto(1000);
        Titolare[] titolari = new Titolare[5];
        for (int i = 0; i < titolari.length; i++) {
            titolari[i] = new Titolare("Titolare" + (i + 1), conto);
            titolari[i].start();
        }
        long versato = 0, prelevato = 0, rifiutati = 0;
        for (Titolare t : titolari) {
            t.join();
            versato += t.versato;               // letti DOPO join(): nessun problema di visibilità
            prelevato += t.prelevato;
            rifiutati += t.rifiutati;
        }
        System.out.println("Versato:   " + versato);
        System.out.println("Prelevato: " + prelevato + " (prelievi rifiutati: " + rifiutati + ")");
        System.out.println("Saldo finale: " + conto.saldo() + "  atteso: " + (1000 + versato - prelevato));
        System.out.println("Saldo minimo raggiunto: " + conto.saldoMinimo() + " (non deve essere negativo)");
    }
}

class Conto {
    private long saldo;
    private long saldoMinimo;

    Conto(long iniziale) { saldo = iniziale; saldoMinimo = iniziale; }

    synchronized void versa(long importo) {
        saldo += importo;
    }

    /** Preleva solo se il saldo è sufficiente. Controllo e prelievo sono atomici. */
    synchronized boolean preleva(long importo) {
        if (saldo < importo) return false;
        saldo -= importo;
        if (saldo < saldoMinimo) saldoMinimo = saldo;
        return true;
    }

    synchronized long saldo() { return saldo; }
    synchronized long saldoMinimo() { return saldoMinimo; }
}

class Titolare extends Thread {
    private final Conto conto;
    long versato, prelevato, rifiutati;      // usati solo da questo thread fino a join()

    Titolare(String nome, Conto conto) { super(nome); this.conto = conto; }

    @Override
    public void run() {
        ThreadLocalRandom r = ThreadLocalRandom.current();
        for (int i = 0; i < 100_000; i++) {
            long importo = r.nextLong(1, 100);
            if (r.nextBoolean()) {
                conto.versa(importo);
                versato += importo;
            } else if (conto.preleva(importo)) {
                prelevato += importo;
            } else {
                rifiutati++;
            }
        }
    }
}
