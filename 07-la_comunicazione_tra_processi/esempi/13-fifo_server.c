/*
 * Esempio 13 – Un server con le FIFO (capitolo 3)
 *
 * Schema client-server:
 *   - il server crea una FIFO "pubblica", di nome noto: /tmp/tpsit_server;
 *   - ogni client crea una FIFO "privata" per le risposte, il cui nome
 *     contiene il suo PID: /tmp/tpsit_client_<PID>;
 *   - il client scrive nella FIFO pubblica una richiesta (struct) che
 *     contiene il proprio PID e il numero da analizzare;
 *   - il server apre la FIFO privata di quel client e scrive la risposta.
 *
 * Più client scrivono insieme nella stessa FIFO: le loro richieste non si
 * mescolano perché ogni write() di al massimo PIPE_BUF byte (4096 su Linux)
 * è ATOMICA.
 *
 * Il server apre la FIFO pubblica anche in scrittura (senza usarla): così
 * quando un client chiude non riceve EOF e continua ad aspettare gli altri.
 * Si ferma con Ctrl+C (o dopo N richieste, se N è passato come argomento).
 *
 * Compilazione:  gcc -Wall -Wextra -o 13-fifo_server 13-fifo_server.c
 * Esecuzione:    ./13-fifo_server         poi, in altri terminali:
 *                ./14-fifo_client 17 100 7919
 */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define FIFO_SERVER "/tmp/tpsit_server"

struct richiesta { pid_t pid; long numero; };
struct risposta  { long numero; int divisori; int primo; };

static volatile sig_atomic_t fermati = 0;
static void gestore(int sig) { (void) sig; fermati = 1; }

static void errore(const char *msg) { perror(msg); unlink(FIFO_SERVER); exit(EXIT_FAILURE); }

static struct risposta calcola(long n) {
    struct risposta r = {n, 0, 0};
    for (long d = 1; d * d <= n; d++)
        if (n % d == 0) r.divisori += (d * d == n) ? 1 : 2;
    r.primo = (r.divisori == 2);
    return r;
}

int main(int argc, char *argv[]) {
    long massimo = (argc > 1) ? atol(argv[1]) : -1;   /* -1 = senza limite */

    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = gestore;                          /* niente SA_RESTART: read() viene interrotta */
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    if (mkfifo(FIFO_SERVER, 0622) == -1 && errno != EEXIST) errore("mkfifo");
    printf("[server %d] in ascolto su %s (una richiesta = %zu byte, PIPE_BUF = %d)\n",
           getpid(), FIFO_SERVER, sizeof(struct richiesta), PIPE_BUF);
    fflush(stdout);

    int fd = open(FIFO_SERVER, O_RDONLY);             /* aspetta il primo client */
    if (fd == -1) { if (errno == EINTR) { unlink(FIFO_SERVER); return 0; } errore("open"); }
    int finto = open(FIFO_SERVER, O_WRONLY);          /* evita EOF quando i client chiudono */
    if (finto == -1) errore("open");

    long servite = 0;
    struct richiesta req;
    while (!fermati && (massimo < 0 || servite < massimo)) {
        ssize_t n = read(fd, &req, sizeof req);
        if (n == -1) { if (errno == EINTR) continue; errore("read"); }
        if (n != sizeof req) continue;                /* richiesta malformata */

        char nome[64];
        snprintf(nome, sizeof nome, "/tmp/tpsit_client_%d", (int) req.pid);
        int fc = open(nome, O_WRONLY);
        if (fc == -1) { perror(nome); continue; }     /* il client non c'è più */
        struct risposta ris = calcola(req.numero);
        if (write(fc, &ris, sizeof ris) == -1) perror("write");
        close(fc);
        servite++;
        printf("[server] client %d: %ld ha %d divisori%s\n",
               (int) req.pid, req.numero, ris.divisori, ris.primo ? " (primo)" : "");
        fflush(stdout);
    }

    printf("[server] chiudo dopo %ld richieste\n", servite);
    close(fd);
    close(finto);
    unlink(FIFO_SERVER);
    return 0;
}
