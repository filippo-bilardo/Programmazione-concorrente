/*
 * Esempio 14 – Il client per il server dell'esempio 13 (capitolo 3)
 *
 *   1) crea la propria FIFO di risposta /tmp/tpsit_client_<PID>;
 *   2) per ogni numero passato sulla riga di comando scrive una richiesta
 *      nella FIFO pubblica del server, poi apre la propria FIFO e legge la
 *      risposta;
 *   3) alla fine cancella la propria FIFO.
 *
 * Compilazione:  gcc -Wall -Wextra -o 14-fifo_client 14-fifo_client.c
 * Esecuzione:    ./14-fifo_client 17 100 7919     (con il server già avviato)
 * Prova più client insieme:
 *     for i in 1 2 3; do ./14-fifo_client $((i*1000+7)) & done; wait
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#define FIFO_SERVER "/tmp/tpsit_server"

struct richiesta { pid_t pid; long numero; };
struct risposta  { long numero; int divisori; int primo; };

static char mia_fifo[64];

static void errore(const char *msg) { perror(msg); unlink(mia_fifo); exit(EXIT_FAILURE); }

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s numero [numero...]\n", argv[0]);
        return EXIT_FAILURE;
    }
    snprintf(mia_fifo, sizeof mia_fifo, "/tmp/tpsit_client_%d", (int) getpid());
    if (mkfifo(mia_fifo, 0600) == -1) { perror("mkfifo"); return EXIT_FAILURE; }

    int fs = open(FIFO_SERVER, O_WRONLY | O_NONBLOCK); /* non bloccare se il server non c'è */
    if (fs == -1) {
        if (errno == ENXIO || errno == ENOENT) fprintf(stderr, "Il server non è in esecuzione\n");
        else perror("open");
        unlink(mia_fifo);
        return EXIT_FAILURE;
    }

    for (int i = 1; i < argc; i++) {
        struct richiesta req = {getpid(), atol(argv[i])};
        if (write(fs, &req, sizeof req) != sizeof req) errore("write");

        int fr = open(mia_fifo, O_RDONLY);            /* il server la aprirà in scrittura */
        if (fr == -1) errore("open");
        struct risposta ris;
        if (read(fr, &ris, sizeof ris) != sizeof ris) errore("read");
        close(fr);
        printf("[client %d] %ld: %d divisori, %s\n", (int) getpid(), ris.numero,
               ris.divisori, ris.primo ? "PRIMO" : "non primo");
    }
    close(fs);
    unlink(mia_fifo);
    return 0;
}
