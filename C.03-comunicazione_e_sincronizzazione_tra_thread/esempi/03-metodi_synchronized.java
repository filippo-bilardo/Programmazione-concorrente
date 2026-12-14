/*
 * Esempio 03 – Metodi synchronized (capitolo 1)
 *
 * Ogni oggetto Java ha un LOCK INTRINSECO (monitor). Un metodo synchronized
 * acquisisce il lock dell'oggetto (this) all'ingresso e lo rilascia
 * all'uscita: due thread non possono eseguire contemporaneamente metodi
 * synchronized sullo STESSO oggetto. L'incremento diventa una sezione critica.
 *
 * Esecuzione:  java 03-metodi_synchronized.java
 */
class MetodiSynchronized {

    public static void main(String[] args) throws InterruptedException {
        ContatoreSicuro c = new ContatoreSicuro();
        Thread[] t = new Thread[4];
        for (int i = 0; i < t.length; i++) {
            t[i] = new Thread(() -> {
                for (int k = 0; k < 1_000_000; k++) c.incrementa();
            });
            t[i].start();
        }
        for (Thread x : t) x.join();
        System.out.printf("Valore finale: %,d (atteso %,d)%n", c.valore(), 4_000_000);
    }
}

class ContatoreSicuro {
    private int valore = 0;                  // private: si modifica SOLO dai metodi protetti

    public synchronized void incrementa() {  // un thread alla volta
        valore++;
    }

    public synchronized int valore() {       // anche la lettura va sincronizzata (vedi paragrafo 1.5)
        return valore;
    }
}
