/*
 * Esempio 10 – wait() e notifyAll(): attendere senza sprecare CPU (capitolo 2)
 *
 * Una "casella postale" contiene al massimo un messaggio.
 * - ricevi(): se la casella è vuota il thread chiama wait(), rilascia il
 *   lock e si sospende (stato WAITING) senza consumare CPU.
 * - deposita(): mette il messaggio e chiama notifyAll() per svegliare chi
 *   aspetta.
 * Regole fondamentali:
 *   1) wait/notify si chiamano SOLO tenendo il lock dell'oggetto
 *      (dentro synchronized), altrimenti IllegalMonitorStateException;
 *   2) la condizione si ricontrolla SEMPRE in un while, mai in un if.
 *
 * Esecuzione:  java 10-wait_notify.java
 */
class WaitNotify {

    public static void main(String[] args) throws InterruptedException {
        CasellaPostale casella = new CasellaPostale();

        Thread lettore = new Thread(() -> {
            try {
                for (int i = 0; i < 3; i++) {
                    String m = casella.ricevi();
                    System.out.println("lettore: ho letto \"" + m + "\"");
                }
            } catch (InterruptedException e) {
                Thread.currentThread().interrupt();
            }
        }, "lettore");
        lettore.start();

        String[] posta = {"bolletta", "cartolina", "pacco"};
        for (String p : posta) {
            Thread.sleep(700);                         // il postino passa ogni tanto
            System.out.println("postino: deposito \"" + p + "\"");
            casella.deposita(p);
        }
        lettore.join();
    }
}

class CasellaPostale {
    private String messaggio = null;                   // null = casella vuota

    synchronized void deposita(String m) throws InterruptedException {
        while (messaggio != null) {                    // casella piena: aspetta che venga svuotata
            wait();
        }
        messaggio = m;
        notifyAll();                                   // sveglia chi aspetta un messaggio
    }

    synchronized String ricevi() throws InterruptedException {
        while (messaggio == null) {                    // casella vuota: aspetta
            System.out.println("  " + Thread.currentThread().getName() + ": casella vuota, attendo (wait)");
            wait();                                    // rilascia il lock e dorme
        }
        String m = messaggio;
        messaggio = null;
        notifyAll();                                   // sveglia un eventuale postino in attesa
        return m;
    }
}
