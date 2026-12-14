/*
 * Esempio 08 – Oggetti immutabili: niente da sincronizzare (capitolo 1)
 *
 * Un oggetto il cui stato non cambia dopo la costruzione si può condividere
 * liberamente tra thread: nessuno può modificarlo, quindi nessuna race
 * condition. Per "cambiarlo" si crea un oggetto NUOVO (come fa String).
 * Regole: classe final, campi private final, nessun setter, copie difensive
 * di eventuali oggetti modificabili ricevuti o restituiti.
 * Java offre i "record", che sono immutabili in modo naturale.
 *
 * Esecuzione:  java 08-oggetto_immutabile.java
 */
class OggettoImmutabile {

    public static void main(String[] args) throws InterruptedException {
        Posizione partenza = new Posizione(0, 0);

        Runnable esploratore = () -> {
            Posizione p = partenza;                     // tutti leggono lo stesso oggetto condiviso
            for (int i = 0; i < 3; i++) {
                p = p.sposta(1, 2);                     // ottiene un oggetto NUOVO
            }
            System.out.println(Thread.currentThread().getName() + " arriva in " + p);
        };
        Thread a = new Thread(esploratore, "A");
        Thread b = new Thread(esploratore, "B");
        a.start(); b.start();
        a.join(); b.join();
        System.out.println("La partenza condivisa è rimasta " + partenza);

        Punto3D q = new Punto3D(1, 2, 3);               // record: immutabile per costruzione
        System.out.println("Record: " + q + ", spostato: " + q.conX(10));
    }
}

final class Posizione {                                   // final: nessuna sottoclasse modificabile
    private final int x;
    private final int y;

    Posizione(int x, int y) { this.x = x; this.y = y; }

    Posizione sposta(int dx, int dy) { return new Posizione(x + dx, y + dy); }

    @Override public String toString() { return "(" + x + ", " + y + ")"; }
}

record Punto3D(int x, int y, int z) {
    Punto3D conX(int nuovoX) { return new Punto3D(nuovoX, y, z); }
}
