/*
 * Esempio 05 – Due thread che contano lentamente: l'output si alterna (capitolo 2)
 *
 * Lo stesso programma dell'esempio 04, ma dopo ogni stampa ciascun thread
 * esegue un ciclo vuoto di circa un miliardo di giri, che lo tiene occupato
 * per qualche decimo di secondo. Ora i due thread lavorano nello stesso
 * momento (su due core, o a turno su un core solo) e le righe di A e B si
 * alternano.
 *
 * Il ciclo vuoto serve solo a "perdere tempo" e consuma CPU (attesa attiva):
 * per fare una vera pausa si usa Thread.sleep(), che vedremo nel modulo 9.
 *
 * Esecuzione:  java 05-esempio_base_b.java   (impiega qualche secondo)
 */
class EsempioBaseB extends Thread {
    private String nome;
    private int max;

    public EsempioBaseB(String nome, int max) {
        this.nome = nome;
        this.max = max;
    }

    @Override
    public void run() {
        for (int i = 1; i <= max; i++) {
            System.out.println(nome + ": " + i);
            for (int j = 1; j <= 999888999; j++) {;}
        }
    }

    public static void main(String[] args) {
        EsempioBaseB a = new EsempioBaseB("A", 5);
        EsempioBaseB b = new EsempioBaseB("B", 5);

        a.start(); // avvia il thread A
        b.start(); // avvia il thread B
    }
}
