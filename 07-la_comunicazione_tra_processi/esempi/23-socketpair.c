/*
 * Esempio 23 – Un canale bidirezionale con socketpair() (capitolo 5)
 *
 * socketpair(AF_UNIX, SOCK_STREAM, 0, sv) crea due socket già collegati tra
 * loro. A differenza della pipe, ciascuna estremità si usa sia per scrivere
 * sia per leggere: basta UN canale per un dialogo (nell'esempio 06 servivano
 * due pipe). Il padre usa sv[0], il figlio sv[1].
 *
 * Il figlio fa da "servizio": riceve una parola e la rimanda al contrario.
 *
 * Compilazione:  gcc -Wall -Wextra -o 23-socketpair 23-socketpair.c
 * Esecuzione:    ./23-socketpair
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == -1) errore("socketpair");

    pid_t pid = fork();
    if (pid == -1) errore("fork");
    if (pid == 0) {                                   /* figlio: usa solo sv[1] */
        close(sv[0]);
        char parola[100];
        ssize_t n;
        while ((n = read(sv[1], parola, sizeof parola)) > 0) {
            for (ssize_t i = 0; i < n / 2; i++) {     /* rovescia la parola */
                char t = parola[i];
                parola[i] = parola[n - 1 - i];
                parola[n - 1 - i] = t;
            }
            if (write(sv[1], parola, n) == -1) errore("write");
        }
        close(sv[1]);
        _exit(EXIT_SUCCESS);
    }

    close(sv[1]);                                     /* padre: usa solo sv[0] */
    const char *parole[] = {"pipe", "semaforo", "socket", "ingegni"};
    for (int i = 0; i < 4; i++) {
        if (write(sv[0], parole[i], strlen(parole[i])) == -1) errore("write");
        char risposta[100];
        ssize_t n = read(sv[0], risposta, sizeof risposta - 1);
        if (n <= 0) errore("read");
        risposta[n] = '\0';
        printf("Padre: \"%s\" → il figlio risponde \"%s\"\n", parole[i], risposta);
    }
    close(sv[0]);                                     /* il figlio riceve EOF */
    waitpid(pid, NULL, 0);
    return 0;
}
