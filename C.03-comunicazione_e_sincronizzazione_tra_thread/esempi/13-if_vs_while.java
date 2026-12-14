import java.util.ArrayDeque;
import java.util.Queue;

/*
 * Esempio 13 – Perché wait() va in un while e non in un if (capitolo 2)
 *
 * Un buffer SBAGLIATO controlla la condizione con if. Tre consumatori
 * aspettano; il produttore inserisce UN elemento e chiama notifyAll():
 * si svegliano tutti, ma solo il primo trova l'elemento. Gli altri,
 * avendo usato if, NON ricontrollano e prelevano da una coda vuota.
 * Inoltre un thread può risvegliarsi anche senza notify (spurious wakeup).
 * Con while ogni thread risvegliato ricontrolla la condizione.
 *
 * Esecuzione:  java 13-if_vs_while.java
 */
class IfVsWhile {

    public static void main(String[] args) throws InterruptedException {
        System.out.println("Buffer con IF:    " + prova(true));
        System.out.println("Buffer con WHILE: " + prova(false));
    }

    static String prova(boolean conIf) throws InterruptedException {
        BufferIfOWhile b = new BufferIfOWhile(conIf);
        final int ELEMENTI = 30_000;
        int[] errori = {0};
        Thread[] consumatori = new Thread[3];
        for (int i = 0; i < consumatori.length; i++) {
            consumatori[i] = new Thread(() -> {
                try {
                    while (true) {
                        Integer x = b.preleva();
                        if (x == null) { synchronized (errori) { errori[0]++; } continue; }
                        if (x < 0) break;                       // pillola avvelenata
                    }
                } catch (InterruptedException e) { }
            });
            consumatori[i].start();
        }
        for (int i = 0; i < ELEMENTI; i++) b.inserisci(i);
        for (int i = 0; i < consumatori.length; i++) b.inserisci(-1);
        for (Thread c : consumatori) c.join();
        return errori[0] == 0 ? "nessun errore"
                              : errori[0] + " prelievi da una coda VUOTA";
    }
}

class BufferIfOWhile {
    private final Queue<Integer> coda = new ArrayDeque<>();
    private final boolean conIf;

    BufferIfOWhile(boolean conIf) { this.conIf = conIf; }

    synchronized void inserisci(int x) {
        coda.add(x);
        notifyAll();
    }

    synchronized Integer preleva() throws InterruptedException {
        if (conIf) {
            if (coda.isEmpty()) wait();          // SBAGLIATO
        } else {
            while (coda.isEmpty()) wait();       // CORRETTO
        }
        return coda.poll();                      // poll() restituisce null se la coda è vuota
    }
}
