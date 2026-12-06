import java.util.Set;

/*
 * Esempio 02 – Anche un programma "senza thread" ha molti thread (capitolo 1)
 *
 * Il metodo main viene eseguito da un thread chiamato "main", ma la JVM
 * avvia anche altri thread di servizio (garbage collector, gestione dei
 * segnali, finalizzazione...). Il programma li elenca.
 *
 * Esecuzione:  java 02-thread_della_jvm.java
 */
class ThreadDellaJVM {
    public static void main(String[] args) {
        Thread io = Thread.currentThread();
        System.out.println("Sto eseguendo nel thread: " + io.getName() + " (id " + io.threadId() + ")");
        System.out.println("Processori disponibili: " + Runtime.getRuntime().availableProcessors());
        System.out.println("PID del processo JVM: " + ProcessHandle.current().pid());
        System.out.println();

        Set<Thread> tutti = Thread.getAllStackTraces().keySet();
        System.out.println("Thread attivi nella JVM: " + tutti.size());
        System.out.printf("%-28s %-15s %-8s %s%n", "NOME", "STATO", "DAEMON", "PRIORITÀ");
        for (Thread t : tutti) {
            System.out.printf("%-28s %-15s %-8s %d%n",
                    t.getName(), t.getState(), t.isDaemon(), t.getPriority());
        }
        // Prova: aggiungi qui un Thread.sleep(60000) e osserva il processo con
        //   jconsole   oppure   ps -T -p <PID>   (Linux: un thread JVM = un thread del SO)
    }
}
