/*
 * Esempio 11 – Nomi e priorità (capitolo 2)
 *
 * La priorità (da 1 a 10, default 5) è solo un SUGGERIMENTO allo scheduler
 * del sistema operativo: non garantisce un ordine di esecuzione e su molti
 * sistemi (Linux in particolare) ha effetto minimo o nullo.
 * Non scrivere MAI programmi la cui correttezza dipende dalle priorità.
 *
 * Esecuzione:  java 11-nomi_e_priorita.java
 */
class NomiEPriorita {

    public static void main(String[] args) throws InterruptedException {
        int nucleo = Runtime.getRuntime().availableProcessors();
        Thread[] t = new Thread[nucleo * 2];               // più thread che core: si contendono la CPU
        long[] giri = new long[t.length];

        for (int i = 0; i < t.length; i++) {
            final int id = i;
            t[i] = new Thread(() -> {
                long fine = System.currentTimeMillis() + 1000;
                long n = 0;
                while (System.currentTimeMillis() < fine) n++;
                giri[id] = n;
            }, "T" + i);
            t[i].setPriority(i % 2 == 0 ? Thread.MAX_PRIORITY : Thread.MIN_PRIORITY);
        }
        for (Thread x : t) x.start();
        for (Thread x : t) x.join();

        long alta = 0, bassa = 0;
        for (int i = 0; i < t.length; i++) {
            System.out.printf("%-4s priorità %2d  giri %,d%n", t[i].getName(), t[i].getPriority(), giri[i]);
            if (i % 2 == 0) alta += giri[i]; else bassa += giri[i];
        }
        System.out.printf("Totale priorità alta: %,d   bassa: %,d%n", alta, bassa);
        System.out.println("La differenza (se c'è) dipende dal sistema operativo: non contarci.");
    }
}
