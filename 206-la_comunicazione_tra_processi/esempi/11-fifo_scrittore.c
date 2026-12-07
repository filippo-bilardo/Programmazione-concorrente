/*
 * Esempio 11 – Lo scrittore di una FIFO (capitolo 3)
 *
 * Una FIFO (named pipe) è una pipe con un NOME nel file system: due processi
 * qualsiasi, anche lanciati da terminali diversi, la usano aprendola come un
 * file. Questo programma:
 *   1) crea la FIFO /tmp/tpsit_fifo con mkfifo() (se esiste già va bene);
 *   2) la apre in scrittura: open() BLOCCA finché un lettore non la apre;
 *   3) legge righe da tastiera e le scrive nella FIFO, fino a "fine" o Ctrl+D.
 *
 * Compilazione:  gcc -Wall -Wextra -o 11-fifo_scrittore 11-fifo_scrittore.c
 * Esecuzione (due terminali):
 *     terminale 1:  ./12-fifo_lettore
 *     terminale 2:  ./11-fifo_scrittore
 * Prova anche dal terminale:  echo ciao > /tmp/tpsit_fifo
 */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FIFO "/tmp/tpsit_fifo"

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    if (mkfifo(FIFO, 0666) == -1 && errno != EEXIST) errore("mkfifo");
    signal(SIGPIPE, SIG_IGN);                         /* se il lettore esce, write() darà EPIPE */

    printf("[scrittore %d] apro %s: aspetto un lettore...\n", getpid(), FIFO);
    int fd = open(FIFO, O_WRONLY);                    /* bloccante finché non c'è un lettore */
    if (fd == -1) errore("open");
    printf("[scrittore] lettore collegato. Scrivi delle righe (\"fine\" per uscire):\n");

    char riga[256];
    while (fgets(riga, sizeof riga, stdin) != NULL) {
        if (strcmp(riga, "fine\n") == 0) break;
        if (write(fd, riga, strlen(riga)) == -1) {
            if (errno == EPIPE) { printf("[scrittore] il lettore se n'è andato\n"); break; }
            errore("write");
        }
    }
    close(fd);                                        /* il lettore riceverà EOF */
    printf("[scrittore] fine\n");
    return 0;
}
