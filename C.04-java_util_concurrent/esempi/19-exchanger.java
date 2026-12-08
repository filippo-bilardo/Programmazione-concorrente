/*
 * Esempio 19 – Exchanger: due thread si scambiano i dati (capitolo 4)
 *
 * Un Exchanger<V> è un punto di incontro per DUE thread: ognuno chiama
 * exchange(x), aspetta l'altro, e riceve l'oggetto dell'altro.
 *
 * Scenario classico: il "doppio buffer". Un thread riempie un buffer di
 * misure mentre l'altro elabora il buffer precedente; quando il primo ha
 * riempito il suo e il secondo ha finito, se li scambiano. Nessuna copia,
 * nessuna coda: due buffer che passano di mano in mano.
 *
 * Esecuzione:  java 19-exchanger.java
 */
import java.util.ArrayList;
import java.util.List;
import java.util.concurrent.*;

class ExchangerDemo {

    public static void main(String[] args) throws InterruptedException {
        Exchanger<List<Integer>> scambio = new Exchanger<>();

        Thread acquisizione = new Thread(() -> {
            List<Integer> buffer = new ArrayList<>();
            try {
                for (int blocco = 1; blocco <= 4; blocco++) {
                    for (int i = 0; i < 5; i++) buffer.add(ThreadLocalRandom.current().nextInt(100));
                    System.out.println("acquisizione: buffer pieno " + buffer + ", lo scambio");
                    buffer = scambio.exchange(buffer);    // dà il pieno, riceve quello vuoto
                    buffer.clear();
                }
                scambio.exchange(List.of());              // lista vuota = fine
            } catch (InterruptedException e) { }
        });

        Thread elaborazione = new Thread(() -> {
            List<Integer> buffer = new ArrayList<>();
            try {
                while (true) {
                    buffer = scambio.exchange(buffer);    // dà il vuoto, riceve quello pieno
                    if (buffer.isEmpty()) break;
                    double media = buffer.stream().mapToInt(Integer::intValue).average().orElse(0);
                    System.out.printf("elaborazione: media del blocco %.1f%n", media);
                    Thread.sleep(100);
                }
                System.out.println("elaborazione: fine");
            } catch (InterruptedException e) { }
        });

        acquisizione.start();
        elaborazione.start();
        acquisizione.join();
        elaborazione.join();
    }
}
