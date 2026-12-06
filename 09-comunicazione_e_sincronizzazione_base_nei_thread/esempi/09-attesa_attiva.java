/*
 * Esempio 09 – Attesa attiva (busy waiting): da evitare (capitolo 2)
 *
 * Il consumatore aspetta che il produttore prepari un dato controllando
 * continuamente un flag. Funziona, ma consuma un core al 100% senza fare
 * nulla di utile (come un cuoco che fissa la pentola).
 * Nota: il flag è volatile, altrimenti il consumatore potrebbe NON vedere mai
 * la modifica (problema di visibilità, approfondito nel modulo 10).
 * Confronta con l'esempio 10, che usa wait()/notify().
 *
 * Esecuzione:  java 09-attesa_attiva.java
 */
class AttesaAttiva {

    static volatile boolean pronto = false;
    static volatile String dato;

    public static void main(String[] args) throws InterruptedException {
        Thread consumatore = new Thread(() -> {
            long controlli = 0;
            while (!pronto) {               // gira a vuoto finché il flag è false
                controlli++;
            }
            System.out.printf("consumatore: ricevuto \"%s\" dopo %,d controlli inutili%n", dato, controlli);
        });
        consumatore.start();

        Thread.sleep(1000);                 // il produttore impiega 1 secondo
        dato = "risultato del calcolo";
        pronto = true;
        consumatore.join();
    }
}
