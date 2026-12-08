/*
 * Esempio 13 – CopyOnWriteArrayList: tante letture, poche modifiche (capitolo 3)
 *
 * Scenario: un sensore avvisa una lista di "ascoltatori" a ogni misura.
 * Mentre un thread scorre la lista per avvisarli, un altro thread
 * aggiunge un nuovo ascoltatore.
 *
 *  - ArrayList: l'iterazione si accorge della modifica e lancia
 *    ConcurrentModificationException ("fail-fast").
 *  - CopyOnWriteArrayList: ogni modifica crea una COPIA dell'array interno.
 *    Chi sta iterando continua a leggere la vecchia copia ("snapshot"),
 *    senza lock e senza eccezioni. Le modifiche costano care: va bene
 *    quando si legge molto e si modifica di rado.
 *
 * Esecuzione:  java 13-copy_on_write.java
 */
import java.util.*;
import java.util.concurrent.CopyOnWriteArrayList;

class CopyOnWriteDemo {

    static void prova(String nome, List<String> ascoltatori) throws InterruptedException {
        for (int i = 0; i < 5; i++) ascoltatori.add("display-" + i);

        Thread iscrizioni = new Thread(() -> {
            for (int i = 0; i < 50; i++) {
                ascoltatori.add("nuovo-" + i);
                try { Thread.sleep(1); } catch (InterruptedException e) { return; }
            }
        });
        iscrizioni.start();
        int avvisi = 0;
        try {
            for (int misura = 0; misura < 50; misura++) {
                for (String a : ascoltatori) {            // si avvisano tutti gli ascoltatori
                    avvisi++;
                    Thread.sleep(0, 200_000);
                }
            }
            System.out.printf("%-22s nessun errore, %d avvisi, %d ascoltatori alla fine%n",
                    nome + ":", avvisi, ascoltatori.size());
        } catch (ConcurrentModificationException e) {
            System.out.printf("%-22s ConcurrentModificationException dopo %d avvisi%n", nome + ":", avvisi);
        }
        iscrizioni.join();
    }

    public static void main(String[] args) throws InterruptedException {
        prova("ArrayList", new ArrayList<>());
        prova("CopyOnWriteArrayList", new CopyOnWriteArrayList<>());
    }
}
