/*
 * Esempio 09 – popen(): pipe e fork in una sola chiamata (capitolo 2)
 *
 * popen(comando, modo) crea una pipe, avvia il comando con la shell in un
 * processo figlio e restituisce un FILE* collegato:
 *   modo "r"  → si LEGGE l'output del comando
 *   modo "w"  → si SCRIVE nell'input del comando
 * pclose() chiude la pipe, attende il figlio e restituisce il suo stato.
 *
 * Comodo per usare comandi esistenti; ma passa dalla shell, quindi non va
 * MAI usato con testo fornito dall'utente (rischio di iniezione di comandi).
 *
 * Compilazione:  gcc -Wall -Wextra -o 09-popen 09-popen.c
 * Esecuzione:    ./09-popen
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    /* 1) leggere l'output di un comando */
    FILE *in = popen("uname -sr", "r");
    if (in == NULL) errore("popen");
    char riga[256];
    if (fgets(riga, sizeof riga, in) != NULL) {
        riga[strcspn(riga, "\n")] = '\0';
        printf("Il sistema è: %s\n", riga);
    }
    printf("uname terminato, pclose = %d\n\n", pclose(in));

    /* 2) scrivere nell'input di un comando */
    FILE *out = popen("sort", "w");
    if (out == NULL) errore("popen");
    const char *nomi[] = {"Zeno", "Anna", "Marco", "Bea", "Carlo"};
    printf("Mando cinque nomi a sort:\n");
    fflush(stdout);
    for (int i = 0; i < 5; i++) fprintf(out, "%s\n", nomi[i]);
    pclose(out);                                      /* sort riceve EOF, ordina e stampa */
    return 0;
}
