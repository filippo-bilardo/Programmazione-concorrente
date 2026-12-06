/*
 * Esempio 06 – Comunicazione nei due sensi con due pipe (capitolo 2)
 *
 * Una pipe va in UN solo senso. Per un dialogo servono due pipe:
 *     richieste:  padre → figlio
 *     risposte:   figlio → padre
 * Il figlio fa da "servizio di calcolo": riceve un numero e restituisce il
 * suo quadrato. I numeri viaggiano in binario (sizeof(long) byte ciascuno):
 * è possibile perché i due processi girano sulla stessa macchina.
 *
 * Attenzione all'ordine: se entrambi provassero a leggere prima di
 * scrivere, resterebbero bloccati per sempre (deadlock).
 *
 * Compilazione:  gcc -Wall -Wextra -o 06-pipe_bidirezionale 06-pipe_bidirezionale.c
 * Esecuzione:    ./06-pipe_bidirezionale
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    int richieste[2], risposte[2];
    if (pipe(richieste) == -1 || pipe(risposte) == -1) errore("pipe");

    pid_t pid = fork();
    if (pid == -1) errore("fork");

    if (pid == 0) {                                   /* figlio: servizio */
        close(richieste[1]);
        close(risposte[0]);
        long x;
        while (read(richieste[0], &x, sizeof x) == sizeof x) {
            long y = x * x;
            if (write(risposte[1], &y, sizeof y) == -1) errore("write");
        }
        close(richieste[0]);
        close(risposte[1]);
        exit(EXIT_SUCCESS);
    }

    close(richieste[0]);                              /* padre: cliente */
    close(risposte[1]);
    for (long x = 1; x <= 5; x++) {
        if (write(richieste[1], &x, sizeof x) == -1) errore("write");
        long y;
        if (read(risposte[0], &y, sizeof y) != sizeof y) errore("read");
        printf("Padre: ho chiesto il quadrato di %ld, il figlio risponde %ld\n", x, y);
    }
    close(richieste[1]);                              /* il figlio riceve EOF e termina */
    close(risposte[0]);
    waitpid(pid, NULL, 0);
    return 0;
}
