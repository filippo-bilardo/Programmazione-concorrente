/*
 * Esempio 07 – Il singleton thread-safe (capitolo 1)
 *
 * Un singleton è una classe di cui deve esistere UNA SOLA istanza, creata
 * la prima volta che serve (inizializzazione pigra). Otto thread chiedono
 * l'istanza nello stesso momento: quante istanze vengono create?
 *
 *   1. Pigro senza sincronizzazione  → controlla-poi-agisci: più istanze!
 *   2. Metodo synchronized           → corretto, ma ogni chiamata prende il lock
 *   3. Double-checked locking        → corretto SOLO con il campo volatile
 *   4. Classe "holder"               → corretto e senza lock: ci pensa la JVM
 *
 * Il costruttore dura 50 ms (per esempio legge un file di configurazione):
 * questo allarga la finestra della race condition.
 *
 * Esecuzione:  java 07-singleton.java
 */
import java.util.concurrent.atomic.AtomicInteger;
import java.util.function.Supplier;

class SingletonDemo {

    public static void main(String[] args) throws InterruptedException {
        prova("1. Pigro non sincronizzato", SingletonPigro::getIstanza, SingletonPigro.create);
        prova("2. Metodo synchronized    ", SingletonSync::getIstanza, SingletonSync.create);
        prova("3. Double-checked locking ", SingletonDCL::getIstanza, SingletonDCL.create);
        prova("4. Classe holder          ", SingletonHolder::getIstanza, SingletonHolder.create);
    }

    static void prova(String nome, Supplier<Object> get, AtomicInteger create) throws InterruptedException {
        Thread[] t = new Thread[8];
        for (int i = 0; i < t.length; i++) { t[i] = new Thread(get::get); t[i].start(); }
        for (Thread x : t) x.join();
        System.out.printf("%s: istanze create = %d%s%n", nome, create.get(),
                create.get() == 1 ? "" : "  ← ERRORE");
    }

    static void costruzioneLenta() {
        try { Thread.sleep(50); } catch (InterruptedException e) { Thread.currentThread().interrupt(); }
    }
}

class SingletonPigro {
    static final AtomicInteger create = new AtomicInteger();
    private static SingletonPigro istanza;

    private SingletonPigro() { create.incrementAndGet(); SingletonDemo.costruzioneLenta(); }

    static SingletonPigro getIstanza() {
        if (istanza == null) {               // controlla...
            istanza = new SingletonPigro();  // ...poi agisci: due thread possono arrivare qui
        }
        return istanza;
    }
}

class SingletonSync {
    static final AtomicInteger create = new AtomicInteger();
    private static SingletonSync istanza;

    private SingletonSync() { create.incrementAndGet(); SingletonDemo.costruzioneLenta(); }

    static synchronized SingletonSync getIstanza() {
        if (istanza == null) istanza = new SingletonSync();
        return istanza;
    }
}

class SingletonDCL {
    static final AtomicInteger create = new AtomicInteger();
    private static volatile SingletonDCL istanza;          // volatile è OBBLIGATORIO

    private SingletonDCL() { create.incrementAndGet(); SingletonDemo.costruzioneLenta(); }

    static SingletonDCL getIstanza() {
        SingletonDCL s = istanza;            // una sola lettura volatile nel caso comune
        if (s == null) {                     // 1° controllo, senza lock
            synchronized (SingletonDCL.class) {
                s = istanza;
                if (s == null) {             // 2° controllo, con il lock
                    s = new SingletonDCL();
                    istanza = s;             // pubblicazione volatile: oggetto completo
                }
            }
        }
        return s;
    }
}

class SingletonHolder {
    static final AtomicInteger create = new AtomicInteger();

    private SingletonHolder() { create.incrementAndGet(); SingletonDemo.costruzioneLenta(); }

    /** La JVM inizializza Holder una sola volta, al primo uso, in modo thread-safe. */
    private static class Holder {
        static final SingletonHolder ISTANZA = new SingletonHolder();
    }

    static SingletonHolder getIstanza() { return Holder.ISTANZA; }
}
