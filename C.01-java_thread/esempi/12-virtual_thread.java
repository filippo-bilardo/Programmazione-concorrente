import java.util.ArrayList;
import java.util.List;

/*
 * Esempio 12 – Virtual thread (Java 21+) (capitolo 2)
 *
 * Un thread "classico" (platform thread) corrisponde a un thread del sistema
 * operativo: costa memoria (stack di circa 1 MB) e non se ne possono creare
 * centinaia di migliaia. Un VIRTUAL THREAD è gestito dalla JVM, che lo fa
 * girare su pochi thread del SO: quando dorme o attende I/O libera il thread
 * del SO per un altro. Sono ideali per tanti compiti che passano il tempo ad
 * aspettare (server, client di rete).
 *
 * Esecuzione:  java 12-virtual_thread.java      (richiede Java 21 o superiore)
 */
class VirtualThreadDemo {

    static long esegui(int quanti, boolean virtuali) throws InterruptedException {
        List<Thread> lista = new ArrayList<>();
        long t0 = System.currentTimeMillis();
        for (int i = 0; i < quanti; i++) {
            Runnable attesa = () -> {
                try { Thread.sleep(1000); } catch (InterruptedException e) { }
            };
            Thread t = virtuali ? Thread.ofVirtual().start(attesa)
                                : Thread.ofPlatform().start(attesa);
            lista.add(t);
        }
        for (Thread t : lista) t.join();
        return System.currentTimeMillis() - t0;
    }

    public static void main(String[] args) throws InterruptedException {
        System.out.println("2.000 platform thread che dormono 1 s: " + esegui(2_000, false) + " ms");
        System.out.println("100.000 virtual thread che dormono 1 s: " + esegui(100_000, true) + " ms");
        // Prova ad aumentare i platform thread a 100.000: probabilmente il
        // programma diventa molto lento o fallisce con OutOfMemoryError.

        Thread v = Thread.ofVirtual().name("virtuale-1").unstarted(() ->
                System.out.println("Sono " + Thread.currentThread().getName()
                        + ", virtuale? " + Thread.currentThread().isVirtual()));
        v.start();
        v.join();
    }
}
