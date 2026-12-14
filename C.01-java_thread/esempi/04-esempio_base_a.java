/*
 * Esempio 04 – Due thread che contano: l'output esce a blocchi (capitolo 2)
 *
 * Due thread, A e B, contano da 1 a 5. Il lavoro di ciascuno (5 stampe)
 * dura pochi microsecondi, meno del tempo che serve per avviare l'altro
 * thread: spesso un thread ha già finito quando l'altro comincia, e le
 * righe escono raggruppate per thread. Confronta con l'esempio 05.
 *
 * Esecuzione:  java 04-esempio_base_a.java   (eseguilo più volte: l'ordine cambia)
 */
class EsempioBaseA extends Thread {
    private String nome;
    private int max;

    public EsempioBaseA(String nome, int max) {
        this.nome = nome;
        this.max = max;
    }

    @Override
    public void run() {
        for (int i = 1; i <= max; i++) {
            System.out.println(nome + ": " + i);
        }
    }

    public static void main(String[] args) {
        EsempioBaseA a = new EsempioBaseA("A", 5);
        EsempioBaseA b = new EsempioBaseA("B", 5);

        a.start(); // avvia il thread A
        b.start(); // avvia il thread B
    }
}
