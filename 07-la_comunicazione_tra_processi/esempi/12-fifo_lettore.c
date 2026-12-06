/*
 * Esempio 12 – Il lettore di una FIFO (capitolo 3)
 *
 * Apre /tmp/tpsit_fifo in lettura (open() BLOCCA finché non arriva uno
 * scrittore), stampa le righe ricevute numerandole e termina quando legge
 * EOF, cioè quando l'ultimo scrittore ha chiuso la FIFO. Alla fine cancella
 * la FIFO con unlink(): come un file, altrimenti resterebbe nel file system.
 *
 * Compilazione:  gcc -Wall -Wextra -o 12-fifo_lettore 12-fifo_lettore.c
 * Esecuzione:    ./12-fifo_lettore      (poi lo scrittore in un altro terminale)
 * Osserva la FIFO: ls -l /tmp/tpsit_fifo   → la prima lettera è "p" (pipe)
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#define FIFO "/tmp/tpsit_fifo"

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    if (mkfifo(FIFO, 0666) == -1 && errno != EEXIST) errore("mkfifo");

    printf("[lettore %d] apro %s: aspetto uno scrittore...\n", getpid(), FIFO);
    fflush(stdout);
    FILE *f = fopen(FIFO, "r");                       /* fopen usa open(): anche lei blocca */
    if (f == NULL) errore("fopen");
    printf("[lettore] scrittore collegato\n");

    char riga[256];
    int n = 0;
    while (fgets(riga, sizeof riga, f) != NULL)
        printf("[lettore] riga %d: %s", ++n, riga);

    printf("[lettore] EOF: tutti gli scrittori hanno chiuso. Righe ricevute: %d\n", n);
    fclose(f);
    unlink(FIFO);                                     /* rimuove il nome dal file system */
    return 0;
}
