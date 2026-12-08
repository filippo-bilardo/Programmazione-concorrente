/*
 * Esempio 27 – Segnalare un evento e imporre un ordine (capitolo 4)
 *
 * Un semaforo che parte da 0 permessi non protegge nulla: serve a
 * SEGNALARE. Chi fa acquire() aspetta finché un altro thread fa release().
 *
 * Parte 1 – "prima A, poi B": il thread B deve stampare dopo A, anche se
 *           parte per primo.
 * Parte 2 – turni: tre thread stampano "tic", "tac", "toc" sempre in
 *           quest'ordine. Ogni thread ha il suo semaforo: aspetta il
 *           proprio turno e poi passa il turno al successivo.
 *
 * Nota: release() può essere chiamato da un thread diverso da quello che
 * ha fatto acquire(). Con un lock non sarebbe possibile: il semaforo non
 * ha proprietario.
 *
 * Esecuzione:  java 27-semaforo_segnalazione.java
 */
import java.util.concurrent.Semaphore;

class SemaforoSegnalazione {

    public static void main(String[] args) throws InterruptedException {
        // ---------- Parte 1: prima A, poi B ----------
        Semaphore aFatto = new Semaphore(0);           // nessun permesso: B deve aspettare

        Thread b = new Thread(() -> {
            try {
                System.out.println("B: aspetto che A abbia finito...");
                aFatto.acquire();                       // si blocca finché A non segnala
                System.out.println("B: A ha finito, ora tocca a me");
            } catch (InterruptedException e) { }
        });
        Thread a = new Thread(() -> {
            try { Thread.sleep(500); } catch (InterruptedException e) { return; }
            System.out.println("A: lavoro finito, lo segnalo");
            aFatto.release();                           // segnale: ora B può proseguire
        });
        b.start();                                      // B parte per primo...
        a.start();
        a.join();
        b.join();

        // ---------- Parte 2: turni tic → tac → toc ----------
        System.out.println();
        String[] parole = {"tic", "tac", "toc"};
        Semaphore[] turno = {new Semaphore(1), new Semaphore(0), new Semaphore(0)};
        Thread[] t = new Thread[3];
        for (int i = 0; i < 3; i++) {
            final int io = i, prossimo = (i + 1) % 3;
            t[i] = new Thread(() -> {
                for (int giro = 1; giro <= 4; giro++) {
                    try {
                        turno[io].acquire();            // aspetta il proprio turno
                    } catch (InterruptedException e) { return; }
                    System.out.print(parole[io] + (io == 2 ? "\n" : " "));
                    turno[prossimo].release();          // passa il turno al successivo
                }
            });
        }
        for (int i = 2; i >= 0; i--) t[i].start();      // avviati in ordine inverso: non importa
        for (Thread x : t) x.join();
    }
}
