/*
 * Esempio 04 – Compiti periodici: ScheduledExecutorService (capitolo 1)
 *
 *   schedule(compito, ritardo, unità)                    una volta, dopo un ritardo
 *   scheduleAtFixedRate(compito, iniziale, periodo, u)   a intervalli fissi (dall'inizio)
 *   scheduleWithFixedDelay(compito, iniziale, pausa, u)  con una pausa fissa tra la
 *                                                        fine di un'esecuzione e l'inizio
 *                                                        della successiva
 *
 * È il sostituto moderno di Timer e dei cicli con Thread.sleep(): ricorda il
 * millis() non bloccante del super-loop (modulo A.02) e i task periodici di
 * FreeRTOS (vTaskDelayUntil).
 *
 * Attenzione: se un compito periodico lancia un'eccezione, le esecuzioni
 * successive vengono annullate in silenzio. Per questo il compito "sensore"
 * cattura le proprie eccezioni.
 *
 * Esecuzione:  java 04-scheduled_executor.java
 */
import java.time.LocalTime;
import java.time.format.DateTimeFormatter;
import java.util.concurrent.*;

class ScheduledDemo {

    static final DateTimeFormatter F = DateTimeFormatter.ofPattern("HH:mm:ss.SSS");

    static void log(String s) { System.out.println(LocalTime.now().format(F) + "  " + s); }

    public static void main(String[] args) throws InterruptedException {
        ScheduledExecutorService sched = Executors.newScheduledThreadPool(2);

        ScheduledFuture<?> sensore = sched.scheduleAtFixedRate(() -> {
            try {
                double t = 20 + ThreadLocalRandom.current().nextDouble(-1, 1);
                log(String.format("sensore: %.1f °C", t));
            } catch (RuntimeException e) {
                log("sensore: errore " + e);             // non lasciare uscire l'eccezione
            }
        }, 0, 500, TimeUnit.MILLISECONDS);

        sched.scheduleWithFixedDelay(() -> log("backup: salvo i dati"),
                300, 1000, TimeUnit.MILLISECONDS);

        sched.schedule(() -> log("promemoria: sono passati 2 secondi"), 2, TimeUnit.SECONDS);

        Thread.sleep(3000);
        sensore.cancel(false);                           // ferma solo il sensore
        log("main: sensore fermato");
        Thread.sleep(1000);
        sched.shutdown();                                // ferma anche il backup
        log("main: fine");
    }
}
