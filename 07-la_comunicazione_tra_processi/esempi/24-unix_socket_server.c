/*
 * Esempio 24 – Un server con i socket di dominio UNIX (capitolo 5)
 *
 * I socket AF_UNIX usano le stesse funzioni dei socket di rete (TCP/IP), ma
 * l'indirizzo è un percorso nel file system (/tmp/tpsit_socket) e i dati non
 * escono dalla macchina. Passi del server:
 *   socket()  crea il socket
 *   bind()    gli assegna l'indirizzo (crea il file /tmp/tpsit_socket)
 *   listen()  lo mette in ascolto
 *   accept()  aspetta un client e restituisce un NUOVO socket per parlare con lui
 * Per servire più client insieme, per ogni connessione il server crea un
 * figlio con fork(). Il servizio: rimanda ogni messaggio in maiuscolo.
 *
 * Compilazione:  gcc -Wall -Wextra -o 24-unix_socket_server 24-unix_socket_server.c
 * Esecuzione:    ./24-unix_socket_server [numero_massimo_di_client]
 *                poi, in altri terminali:  ./25-unix_socket_client ciao mondo
 * Si ferma con Ctrl+C.
 */
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

#define PERCORSO "/tmp/tpsit_socket"

static volatile sig_atomic_t fermati = 0;
static void gestore(int sig) { (void) sig; fermati = 1; }

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

static void servi(int client, int numero) {
    char buffer[256];
    ssize_t n;
    printf("  [figlio %d] servo il client n. %d\n", getpid(), numero);
    fflush(stdout);
    while ((n = read(client, buffer, sizeof buffer)) > 0) {
        for (ssize_t i = 0; i < n; i++) buffer[i] = toupper((unsigned char) buffer[i]);
        if (write(client, buffer, n) == -1) break;
    }
    printf("  [figlio %d] il client n. %d si è disconnesso\n", getpid(), numero);
    fflush(stdout);
    close(client);
}

int main(int argc, char *argv[]) {
    int massimo = (argc > 1) ? atoi(argv[1]) : -1;

    struct sigaction sa;
    memset(&sa, 0, sizeof sa);
    sa.sa_handler = gestore;                          /* senza SA_RESTART: accept() viene interrotta */
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    signal(SIGCHLD, SIG_IGN);                         /* i figli terminati non diventano zombie */
    signal(SIGPIPE, SIG_IGN);

    int server = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server == -1) errore("socket");
    struct sockaddr_un indirizzo;
    memset(&indirizzo, 0, sizeof indirizzo);
    indirizzo.sun_family = AF_UNIX;
    strncpy(indirizzo.sun_path, PERCORSO, sizeof indirizzo.sun_path - 1);

    unlink(PERCORSO);                                 /* bind fallisce se il file esiste già */
    if (bind(server, (struct sockaddr *) &indirizzo, sizeof indirizzo) == -1) errore("bind");
    if (listen(server, 5) == -1) errore("listen");
    printf("[server %d] in ascolto su %s\n", getpid(), PERCORSO);
    fflush(stdout);

    int serviti = 0;
    while (!fermati && (massimo < 0 || serviti < massimo)) {
        int client = accept(server, NULL, NULL);
        if (client == -1) {
            if (errno == EINTR) continue;
            errore("accept");
        }
        serviti++;
        pid_t pid = fork();
        if (pid == -1) errore("fork");
        if (pid == 0) {
            close(server);                            /* il figlio non accetta altri client */
            servi(client, serviti);
            _exit(EXIT_SUCCESS);
        }
        close(client);                                /* il padre non parla con il client */
    }

    printf("[server] chiudo dopo %d client\n", serviti);
    close(server);
    unlink(PERCORSO);
    return 0;
}
