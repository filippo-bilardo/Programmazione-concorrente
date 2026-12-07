/*
 * Esempio 06 – Pubblicazione sicura e fuga di "this" (capitolo 1)
 *
 * "Pubblicare" un oggetto significa renderlo raggiungibile da altri thread.
 * Se un altro thread può vederlo PRIMA che il costruttore abbia finito, può
 * leggere campi non ancora inizializzati (null, 0), anche se sono final.
 *
 * Parte 1 – SBAGLIATO: il costruttore avvia un thread che usa "this"
 *           prima di aver assegnato i campi ("this" fugge dal costruttore).
 * Parte 2 – GIUSTO: prima si costruisce l'oggetto, poi lo si pubblica
 *           (metodo factory che avvia il thread a costruzione finita).
 * Parte 3 – Un oggetto immutabile con campi final, pubblicato tramite un
 *           campo volatile: chi lo vede, lo vede completo.
 *
 * Esecuzione:  java 06-pubblicazione_sicura.java
 */
class PubblicazioneSicura {

    public static void main(String[] args) throws InterruptedException {
        System.out.println("--- Parte 1: this fugge dal costruttore");
        new SensoreSbagliato("termometro-cucina", 21);
        Thread.sleep(300);

        System.out.println("--- Parte 2: costruisci, poi pubblica");
        SensoreCorretto.crea("termometro-sala", 19);
        Thread.sleep(300);

        System.out.println("--- Parte 3: oggetto immutabile pubblicato con volatile");
        Thread lettore = new Thread(() -> {
            Configurazione c;
            while ((c = Configurazione.attuale) == null) Thread.onSpinWait();
            System.out.println("Il lettore vede: " + c);        // sempre completa
        });
        lettore.start();
        Thread.sleep(100);
        Configurazione.attuale = new Configurazione("server.example", 8080);
        lettore.join();
    }
}

class SensoreSbagliato {
    private final String nome;
    private final int soglia;

    SensoreSbagliato(String nome, int soglia) {
        // SBAGLIATO: il thread può usare this prima che i campi siano assegnati.
        // (javac vieta di leggere i campi final nella lambda, ma non può
        // impedirlo attraverso un metodo: final NON protegge dalla fuga di this.)
        new Thread(() -> System.out.println(descrivi())).start();
        pausa(100);                  // allarga la finestra per rendere visibile l'errore
        this.nome = nome;
        this.soglia = soglia;
    }

    String descrivi() { return "Il thread vede nome = " + nome + ", soglia = " + soglia; }

    static void pausa(int ms) {
        try { Thread.sleep(ms); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
    }
}

class SensoreCorretto {
    private final String nome;
    private final int soglia;

    private SensoreCorretto(String nome, int soglia) {   // costruttore privato: niente thread qui
        this.nome = nome;
        this.soglia = soglia;
    }

    /** Factory: l'oggetto è completo quando il thread lo riceve. */
    static SensoreCorretto crea(String nome, int soglia) {
        SensoreCorretto s = new SensoreCorretto(nome, soglia);
        new Thread(() -> System.out.println("Il thread vede nome = " + s.nome
                + ", soglia = " + s.soglia)).start();   // start() è un punto happens-before
        return s;
    }
}

/** Immutabile: campi final, nessun setter, nessuna fuga di this. */
final class Configurazione {
    static volatile Configurazione attuale;    // riferimento pubblicato in modo sicuro

    private final String host;
    private final int porta;

    Configurazione(String host, int porta) { this.host = host; this.porta = porta; }

    @Override public String toString() { return host + ":" + porta; }
}
