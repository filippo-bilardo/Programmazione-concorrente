/*
 * Esempio 10 – Capacità della pipe e SIGPIPE (capitolo 2)
 *
 * Parte 1 – Una pipe ha un buffer limitato (su Linux di solito 64 KiB).
 *           Quando è pieno, write() BLOCCA lo scrittore finché il lettore
 *           non legge. Per misurarlo senza bloccarsi si rende la scrittura
 *           non bloccante (O_NONBLOCK): write() restituisce -1 con EAGAIN.
 *
 * Parte 2 – Se si scrive in una pipe che nessuno può più leggere (tutte le
 *           estremità di lettura chiuse), il kernel manda il segnale SIGPIPE,
 *           che per default TERMINA il processo. Se SIGPIPE è ignorato,
 *           write() restituisce -1 con errno = EPIPE.
 *
 * Compilazione:  gcc -Wall -Wextra -o 10-capacita_pipe 10-capacita_pipe.c
 * Esecuzione:    ./10-capacita_pipe
 */
#define _GNU_SOURCE                                   /* per F_GETPIPE_SZ */
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    /* --- Parte 1 */
    int fd[2];
    if (pipe(fd) == -1) errore("pipe");
    printf("Capacità dichiarata dal kernel: %d byte\n", fcntl(fd[1], F_GETPIPE_SZ));
    fcntl(fd[1], F_SETFL, O_NONBLOCK);
    char blocco[1024];
    memset(blocco, 'x', sizeof blocco);
    long scritti = 0;
    ssize_t n;
    while ((n = write(fd[1], blocco, sizeof blocco)) > 0) scritti += n;
    printf("Scritti %ld byte prima che la pipe fosse piena (%s)\n", scritti, strerror(errno));
    close(fd[0]);
    close(fd[1]);

    /* --- Parte 2a: SIGPIPE con l'azione predefinita */
    if (pipe(fd) == -1) errore("pipe");
    pid_t pid = fork();
    if (pid == -1) errore("fork");
    if (pid == 0) {
        close(fd[0]);                                 /* nessuno potrà leggere */
        ssize_t r = write(fd[1], "x", 1);             /* → SIGPIPE: il processo muore qui */
        (void) r;
        printf("questa riga non viene mai stampata\n");
        _exit(EXIT_SUCCESS);
    }
    close(fd[0]);
    close(fd[1]);
    int stato;
    waitpid(pid, &stato, 0);
    if (WIFSIGNALED(stato))
        printf("Il figlio è stato ucciso dal segnale %d (%s)\n", WTERMSIG(stato), strsignal(WTERMSIG(stato)));

    /* --- Parte 2b: SIGPIPE ignorato → errore EPIPE */
    signal(SIGPIPE, SIG_IGN);
    if (pipe(fd) == -1) errore("pipe");
    close(fd[0]);
    if (write(fd[1], "x", 1) == -1)
        printf("Con SIGPIPE ignorato, write() fallisce: %s\n", strerror(errno));
    close(fd[1]);
    return 0;
}
