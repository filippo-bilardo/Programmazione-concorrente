/*
 * Esempio 01 – La race condition (capitolo 1)
 *
 * Due thread incrementano 1.000.000 di volte ciascuno lo stesso contatore.
 * Il risultato atteso è 2.000.000, ma quasi sempre è MINORE e cambia a ogni
 * esecuzione: contatore++ NON è un'operazione unica, ma tre passi
 *   1) leggi il valore   2) somma 1   3) riscrivi il valore
 * e i passi dei due thread si mescolano, facendo perdere degli incrementi.
 *
 * Esecuzione:  java 01-race_condition.java
 */
class RaceCondition {

    // Dato condiviso, NON protetto.
    // "volatile" qui serve solo a impedire al compilatore JIT di trasformare il
    // ciclo in un'unica somma (contatore += GIRI), che nasconderebbe il problema.
    // volatile NON rende contatore++ atomico: lo vedremo nel modulo 10.
    static volatile int contatore = 0;

    public static void main(String[] args) throws InterruptedException {
        final int GIRI = 1_000_000;
        for (int prova = 1; prova <= 5; prova++) {
            contatore = 0;
            Runnable incrementa = () -> {
                for (int i = 0; i < GIRI; i++) {
                    contatore++;                   // lettura-modifica-scrittura: NON atomica
                }
            };
            Thread a = new Thread(incrementa);
            Thread b = new Thread(incrementa);
            a.start();
            b.start();
            a.join();
            b.join();
            int persi = 2 * GIRI - contatore;
            System.out.printf("Prova %d: contatore = %,d  (attesi %,d, persi %,d)%n",
                    prova, contatore, 2 * GIRI, persi);
        }
    }
}
