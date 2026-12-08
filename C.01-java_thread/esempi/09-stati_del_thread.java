/*
 * Esempio 09 – Gli stati di un thread (capitolo 3)
 *
 * Il programma porta un thread in tutti gli stati di Thread.State e li
 * stampa con getState(): NEW, RUNNABLE, TIMED_WAITING, WAITING, BLOCKED,
 * TERMINATED. Le brevi sleep del main servono solo a dare il tempo al
 * thread osservato di raggiungere lo stato.
 *
 * Esecuzione:  java 09-stati_del_thread.java
 */
class StatiDelThread {

    static final Object lucchetto = new Object();

    public static void main(String[] args) throws InterruptedException {
        // NEW → RUNNABLE → TIMED_WAITING → TERMINATED
        Thread t = new Thread(() -> {
            long fine = System.currentTimeMillis() + 300;
            while (System.currentTimeMillis() < fine) { }          // lavora (RUNNABLE)
            try { Thread.sleep(500); } catch (InterruptedException e) { }  // TIMED_WAITING
        });
        System.out.println("Dopo new:            " + t.getState());
        t.start();
        Thread.sleep(100);
        System.out.println("Mentre calcola:      " + t.getState());
        Thread.sleep(400);
        System.out.println("Mentre dorme:        " + t.getState());
        t.join();
        System.out.println("Dopo la fine:        " + t.getState());

        // WAITING: attesa senza limite di tempo (qui join() su un altro thread)
        Thread lungo = new Thread(() -> { try { Thread.sleep(500); } catch (InterruptedException e) { } });
        Thread inAttesa = new Thread(() -> { try { lungo.join(); } catch (InterruptedException e) { } });
        lungo.start();
        inAttesa.start();
        Thread.sleep(100);
        System.out.println("Durante join():      " + inAttesa.getState());
        inAttesa.join();

        // BLOCKED: in attesa di entrare in un blocco synchronized occupato da un altro
        Thread bloccato = new Thread(() -> {
            synchronized (lucchetto) { /* entra solo quando il main esce */ }
        });
        synchronized (lucchetto) {                 // il main tiene il lucchetto
            bloccato.start();
            Thread.sleep(100);
            System.out.println("Davanti a synchronized: " + bloccato.getState());
        }
        bloccato.join();
    }
}
