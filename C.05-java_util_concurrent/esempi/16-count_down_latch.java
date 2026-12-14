/*
 * Esempio 16 – CountDownLatch: aspettare N eventi (capitolo 4)
 *
 * Un CountDownLatch è un contatore che si può solo DECREMENTARE:
 *   countDown()  decrementa (non blocca mai)
 *   await()      aspetta che il contatore arrivi a 0
 * Arrivato a 0 resta aperto per sempre: non si può riutilizzare.
 *
 * Scenario: una gara di corsa.
 *   - via = CountDownLatch(1): i corridori si mettono ai blocchi e aspettano
 *     lo sparo; lo starter fa countDown() una volta e partono TUTTI insieme.
 *   - arrivo = CountDownLatch(N): ogni corridore che arriva fa countDown();
 *     il giudice aspetta che siano arrivati tutti per pubblicare i tempi.
 *
 * Esecuzione:  java 16-count_down_latch.java
 */
import java.util.concurrent.*;

class CountDownLatchDemo {

    public static void main(String[] args) throws InterruptedException {
        String[] corridori = {"Ada", "Bea", "Carlo", "Dario", "Elia"};
        CountDownLatch via = new CountDownLatch(1);
        CountDownLatch arrivo = new CountDownLatch(corridori.length);
        ConcurrentSkipListMap<Long, String> tempi = new ConcurrentSkipListMap<>();
        long[] sparo = new long[1];

        for (String nome : corridori) {
            new Thread(() -> {
                try {
                    System.out.println(nome + " ai blocchi");
                    via.await();                          // tutti aspettano lo sparo
                    long ms = ThreadLocalRandom.current().nextInt(900, 1300);
                    Thread.sleep(ms);                     // corre
                    tempi.put(System.nanoTime() - sparo[0], nome);
                    System.out.println(nome + " taglia il traguardo");
                } catch (InterruptedException e) {
                    Thread.currentThread().interrupt();
                } finally {
                    arrivo.countDown();                   // nel finally: conta anche chi si ritira
                }
            }).start();
        }

        Thread.sleep(500);                                // i corridori si preparano
        System.out.println("Starter: pronti... VIA!");
        sparo[0] = System.nanoTime();
        via.countDown();                                  // 1 → 0: partono tutti

        arrivo.await();                                   // il giudice aspetta tutti
        System.out.println("Giudice: classifica finale");
        int pos = 1;
        for (var e : tempi.entrySet())
            System.out.printf("  %d. %-6s %.3f s%n", pos++, e.getValue(), e.getKey() / 1e9);
    }
}
