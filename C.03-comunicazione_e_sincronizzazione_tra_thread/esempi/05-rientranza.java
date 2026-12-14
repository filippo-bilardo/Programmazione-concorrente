/*
 * Esempio 05 – I lock intrinseci sono rientranti (capitolo 1)
 *
 * Un thread che possiede già il lock di un oggetto può rientrare in altri
 * metodi synchronized dello STESSO oggetto senza bloccarsi da solo.
 * Il lock tiene un contatore: viene rilasciato quando il thread esce
 * dall'ultimo blocco synchronized.
 *
 * Esecuzione:  java 05-rientranza.java
 */
class Rientranza {

    public static void main(String[] args) {
        Registro r = new Registro();
        r.aggiungiTutti("Anna", "Bruno", "Carla");
        System.out.println("Iscritti: " + r.quanti());
        System.out.println("Il main possiede il lock di r? " + Thread.holdsLock(r));
    }
}

class Registro {
    private final java.util.List<String> nomi = new java.util.ArrayList<>();

    synchronized void aggiungi(String nome) {
        System.out.println("  aggiungi(" + nome + "), possiedo il lock? " + Thread.holdsLock(this));
        nomi.add(nome);
    }

    synchronized void aggiungiTutti(String... elenco) {
        for (String n : elenco) {
            aggiungi(n);          // chiama un altro metodo synchronized: nessun blocco
        }
    }

    synchronized int quanti() {
        return nomi.size();
    }
}
