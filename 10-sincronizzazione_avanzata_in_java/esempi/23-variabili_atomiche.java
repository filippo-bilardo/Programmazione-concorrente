/*
 * Esempio 23 – Le variabili atomiche (capitolo 3)
 *
 * Il package java.util.concurrent.atomic offre variabili su cui le
 * operazioni di lettura-modifica-scrittura sono ATOMICHE senza lock:
 * AtomicInteger, AtomicLong, AtomicBoolean, AtomicReference, LongAdder...
 * Sono anche volatile: ogni modifica è subito visibile agli altri thread.
 *
 * Il programma mostra i metodi principali:
 *   incrementAndGet / getAndIncrement / addAndGet
 *   compareAndSet(atteso, nuovo)        → il mattone di tutto (CAS)
 *   updateAndGet / accumulateAndGet     → aggiornamenti con una funzione
 *   AtomicBoolean per un'azione da eseguire una sola volta
 *   AtomicReference per sostituire un oggetto immutabile in modo atomico
 *
 * Esecuzione:  java 23-variabili_atomiche.java
 */
import java.util.concurrent.atomic.AtomicBoolean;
import java.util.concurrent.atomic.AtomicInteger;
import java.util.concurrent.atomic.AtomicReference;

class VariabiliAtomiche {

    record Stato(int livello, String descrizione) { }

    public static void main(String[] args) throws InterruptedException {
        AtomicInteger n = new AtomicInteger(10);
        System.out.println("incrementAndGet()     → " + n.incrementAndGet() + "   (prima incrementa, poi restituisce)");
        System.out.println("getAndIncrement()     → " + n.getAndIncrement() + "   (restituisce, poi incrementa; ora vale " + n.get() + ")");
        System.out.println("addAndGet(5)          → " + n.addAndGet(5));
        System.out.println("compareAndSet(17, 0)  → " + n.compareAndSet(17, 0) + " (valeva 17: ora vale " + n.get() + ")");
        System.out.println("compareAndSet(17, 99) → " + n.compareAndSet(17, 99) + " (non vale 17: resta " + n.get() + ")");
        System.out.println("updateAndGet(x*2+1)   → " + n.updateAndGet(x -> x * 2 + 1));
        System.out.println("accumulateAndGet(7,max) → " + n.accumulateAndGet(7, Math::max));

        // Massimo condiviso aggiornato da 4 thread senza lock
        AtomicInteger massimo = new AtomicInteger(Integer.MIN_VALUE);
        Thread[] t = new Thread[4];
        for (int i = 0; i < t.length; i++) {
            final int base = i * 1000;
            t[i] = new Thread(() -> { for (int k = 0; k < 1000; k++) massimo.accumulateAndGet(base + k, Math::max); });
            t[i].start();
        }
        for (Thread x : t) x.join();
        System.out.println("\nMassimo calcolato da 4 thread: " + massimo.get() + " (atteso 3999)");

        // Inizializzazione da eseguire una sola volta
        AtomicBoolean avviato = new AtomicBoolean(false);
        for (int i = 0; i < 4; i++) {
            t[i] = new Thread(() -> {
                if (avviato.compareAndSet(false, true)) {       // solo UN thread vince
                    System.out.println(Thread.currentThread().getName() + " esegue l'inizializzazione");
                }
            }, "T" + i);
            t[i].start();
        }
        for (Thread x : t) x.join();

        // Sostituzione atomica di un oggetto immutabile
        AtomicReference<Stato> stato = new AtomicReference<>(new Stato(0, "spento"));
        stato.updateAndGet(s -> new Stato(s.livello() + 1, "acceso"));
        System.out.println("Stato: " + stato.get());
    }
}
