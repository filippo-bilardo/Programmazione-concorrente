/*
 * Esempio 04 – Primo modo: estendere la classe Thread (capitolo 2)
 *
 * Si ridefinisce run() con il codice da eseguire e si chiama start()
 * per avviare un NUOVO flusso di esecuzione.
 *
 * Esecuzione:  java 04-estendere_thread.java   (eseguilo più volte: l'ordine cambia)
 */
class EstendereThread {

    public static void main(String[] args) throws InterruptedException {
        ContaFinoA a = new ContaFinoA("A", 5);
        ContaFinoA b = new ContaFinoA("B", 5);
        a.start();
        b.start();
        System.out.println("main: ho avviato A e B e continuo per conto mio");
        a.join();
        b.join();
        System.out.println("main: A e B hanno finito");
    }
}

class ContaFinoA extends Thread {
    private final int fino;

    ContaFinoA(String nome, int fino) {
        super(nome);                     // nome del thread, utile nei log
        this.fino = fino;
    }

    @Override
    public void run() {                  // il "corpo" del thread
        for (int i = 1; i <= fino; i++) {
            System.out.println(getName() + " conta " + i);
            try {
                Thread.sleep(100);
            } catch (InterruptedException e) {
                return;                  // interrotto: termina
            }
        }
    }
}
