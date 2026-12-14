/*
 * Esempio 09 – Un deadlock e come diagnosticarlo (capitolo 2)
 *
 * Il thread "Anna" prende il lock della STAMPANTE e poi vuole lo SCANNER;
 * il thread "Bruno" prende lo SCANNER e poi vuole la STAMPANTE.
 * Ognuno tiene la risorsa che l'altro aspetta: nessuno può proseguire.
 *
 * Dopo un secondo il main usa ThreadMXBean (lo stesso meccanismo di
 * jstack e jconsole) per trovare i thread in deadlock e stampare chi
 * possiede quale lock. I due thread sono daemon, quindi il programma
 * termina comunque.
 *
 * Prova anche, mentre il programma è bloccato, da un altro terminale:
 *     jps            (trova il PID)
 *     jstack <PID>   (cerca "Found one Java-level deadlock")
 *
 * Esecuzione:  java 09-deadlock.java
 */
import java.lang.management.ManagementFactory;
import java.lang.management.ThreadInfo;
import java.lang.management.ThreadMXBean;

class Deadlock {

    static final Object stampante = new Object() { public String toString() { return "stampante"; } };
    static final Object scanner   = new Object() { public String toString() { return "scanner"; } };

    public static void main(String[] args) throws InterruptedException {
        Thread anna  = new Thread(() -> usa(stampante, scanner), "Anna");
        Thread bruno = new Thread(() -> usa(scanner, stampante), "Bruno");
        anna.setDaemon(true);
        bruno.setDaemon(true);
        anna.start();
        bruno.start();

        Thread.sleep(1000);
        ThreadMXBean mx = ManagementFactory.getThreadMXBean();
        long[] id = mx.findDeadlockedThreads();
        if (id == null) {
            System.out.println("Nessun deadlock (questa volta): riprova.");
            return;
        }
        System.out.println("\n*** DEADLOCK tra " + id.length + " thread ***");
        for (ThreadInfo info : mx.getThreadInfo(id, true, true)) {
            System.out.printf("%-6s stato=%s, aspetta %s posseduto da %s%n",
                    info.getThreadName(), info.getThreadState(),
                    info.getLockName(), info.getLockOwnerName());
        }
        System.out.println("Stati: Anna=" + anna.getState() + ", Bruno=" + bruno.getState());
    }

    static void usa(Object prima, Object seconda) {
        String chi = Thread.currentThread().getName();
        synchronized (prima) {
            System.out.println(chi + ": ho preso " + prima + ", ora voglio " + seconda);
            pausa(100);                      // il tempo perché l'altro prenda la sua prima risorsa
            synchronized (seconda) {
                System.out.println(chi + ": ho entrambe le risorse");   // non viene mai stampato
            }
        }
    }

    static void pausa(int ms) {
        try { Thread.sleep(ms); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
    }
}
