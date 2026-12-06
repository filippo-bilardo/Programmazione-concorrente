/*
 * Esempio 05 – Il riordino delle istruzioni (capitolo 1)
 *
 * Due thread eseguono "contemporaneamente":
 *     Thread 1:  x = 1;  r1 = y;
 *     Thread 2:  y = 1;  r2 = x;
 * Ragionando in modo sequenziale, almeno una delle due scritture avviene
 * prima di entrambe le letture, quindi r1 == 0 && r2 == 0 sembra IMPOSSIBILE.
 * Invece succede: il processore (e il compilatore) possono anticipare la
 * lettura rispetto alla scrittura precedente, perché riguardano variabili
 * diverse. Sui processori x86 è la "store buffer": la scrittura resta per
 * un attimo nel buffer del core e l'altro core non la vede ancora.
 *
 * Con x e y volatile il risultato (0, 0) diventa davvero impossibile.
 *
 * Il riordino è raro e dipende dal processore: con variabili normali può
 * comparire poche volte su centinaia di migliaia (o nessuna, in qualche
 * esecuzione). Riprova più volte.
 *
 * Esecuzione:  java 05-riordino.java
 */
import java.util.concurrent.CyclicBarrier;

class Riordino {

    static int x, y, r1, r2;                       // normali: riordino possibile
    static volatile int vx, vy, vr1, vr2;          // volatile: niente riordino

    public static void main(String[] args) throws Exception {
        final int PROVE = 200_000;
        System.out.println("Variabili normali:  (0,0) osservato " + prova(false, PROVE) + " volte su " + PROVE);
        System.out.println("Variabili volatile: (0,0) osservato " + prova(true, PROVE) + " volte su " + PROVE);
    }

    static int prova(boolean conVolatile, int prove) throws Exception {
        // Le barriere (modulo 11) sincronizzano main e thread a ogni prova:
        // "via" fa partire i due thread insieme DOPO che il main ha azzerato
        // le variabili, "fine" segnala al main che la prova è finita.
        CyclicBarrier via = new CyclicBarrier(3);
        CyclicBarrier fine = new CyclicBarrier(3);
        final int[] zeroZero = {0};

        Thread t1 = new Thread(() -> {
            try {
                for (int i = 0; i < prove; i++) {
                    via.await();
                    if (conVolatile) { vx = 1; vr1 = vy; } else { x = 1; r1 = y; }
                    fine.await();
                }
            } catch (Exception e) { }
        });
        Thread t2 = new Thread(() -> {
            try {
                for (int i = 0; i < prove; i++) {
                    via.await();
                    if (conVolatile) { vy = 1; vr2 = vx; } else { y = 1; r2 = x; }
                    fine.await();
                }
            } catch (Exception e) { }
        });
        t1.start(); t2.start();
        for (int i = 0; i < prove; i++) {
            x = y = r1 = r2 = 0;                           // azzera prima della prova
            vx = vy = vr1 = vr2 = 0;
            via.await();                                   // via!
            fine.await();                                  // attende la fine della prova
            if (conVolatile ? (vr1 == 0 && vr2 == 0) : (r1 == 0 && r2 == 0)) zeroZero[0]++;
        }
        t1.join(); t2.join();
        return zeroZero[0];
    }
}
