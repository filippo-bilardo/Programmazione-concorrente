/*
 * Esempio 05 – Secondo modo: implementare Runnable (capitolo 2)
 *
 * Il COMPITO (Runnable) è separato dal THREAD che lo esegue. È il modo
 * consigliato: la classe resta libera di estendere un'altra classe e lo
 * stesso compito si può passare a un thread o a un pool (modulo 11).
 * Tre varianti: classe che implementa Runnable, lambda, method reference.
 *
 * Esecuzione:  java 05-implementare_runnable.java
 */
class ImplementareRunnable {

    static void saluta() {
        System.out.println("Ciao dal metodo saluta() [" + Thread.currentThread().getName() + "]");
    }

    public static void main(String[] args) throws InterruptedException {
        // 1) Classe che implementa Runnable
        Thread t1 = new Thread(new Stampatore("Pippo", 3), "t1");

        // 2) Lambda: Runnable ha un solo metodo astratto, quindi è un'interfaccia funzionale
        Thread t2 = new Thread(() -> {
            for (int i = 0; i < 3; i++) {
                System.out.println("Lambda, giro " + i + " [" + Thread.currentThread().getName() + "]");
            }
        }, "t2");

        // 3) Method reference a un metodo esistente
        Thread t3 = new Thread(ImplementareRunnable::saluta, "t3");

        // 4) Lo stesso Runnable può essere eseguito da più thread
        Runnable compito = new Stampatore("condiviso", 2);
        Thread t4 = new Thread(compito, "t4");
        Thread t5 = new Thread(compito, "t5");

        for (Thread t : new Thread[]{t1, t2, t3, t4, t5}) t.start();
        for (Thread t : new Thread[]{t1, t2, t3, t4, t5}) t.join();
    }
}

class Stampatore implements Runnable {
    private final String messaggio;
    private final int volte;

    Stampatore(String messaggio, int volte) {
        this.messaggio = messaggio;
        this.volte = volte;
    }

    @Override
    public void run() {
        for (int i = 0; i < volte; i++) {
            System.out.println(messaggio + " #" + i + " [" + Thread.currentThread().getName() + "]");
        }
    }
}
