/*
 * Esempio 04 – Una pipe tra padre e figlio (capitolo 2)
 *
 * Schema classico:
 *   1) il padre crea la pipe PRIMA di fork(): così il figlio eredita
 *      entrambi i file descriptor;
 *   2) ognuno CHIUDE l'estremità che non usa:
 *        padre (scrittore)  chiude fd[0]
 *        figlio (lettore)   chiude fd[1]
 *   3) il padre scrive, il figlio legge finché read() restituisce 0,
 *      cioè fine dei dati (EOF): succede quando TUTTE le estremità di
 *      scrittura sono state chiuse.
 *
 * Compilazione:  gcc -Wall -Wextra -o 04-pipe_padre_figlio 04-pipe_padre_figlio.c
 * Esecuzione:    ./04-pipe_padre_figlio
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    int fd[2];
    if (pipe(fd) == -1) errore("pipe");

    pid_t pid = fork();
    if (pid == -1) errore("fork");

    if (pid == 0) {                                   /* figlio: lettore */
        close(fd[1]);                                 /* non scrive */
        char buffer[64];
        ssize_t n;
        long totale = 0;
        while ((n = read(fd[0], buffer, sizeof buffer)) > 0) {
            for (ssize_t i = 0; i < n; i++) buffer[i] = toupper((unsigned char) buffer[i]);
            if (write(STDOUT_FILENO, buffer, n) == -1) errore("write");
            totale += n;
        }
        if (n == -1) errore("read");
        printf("[figlio] EOF: ho ricevuto %ld byte, termino\n", totale);
        close(fd[0]);
        exit(EXIT_SUCCESS);
    }

    close(fd[0]);                                     /* padre: scrittore, non legge */
    const char *righe[] = {"ciao figlio,\n", "ti mando tre righe\n", "attraverso una pipe.\n"};
    for (int i = 0; i < 3; i++) {
        if (write(fd[1], righe[i], strlen(righe[i])) == -1) errore("write");
        sleep(1);                                     /* il figlio stampa man mano */
    }
    close(fd[1]);                                     /* fondamentale: il figlio riceverà EOF */
    waitpid(pid, NULL, 0);
    printf("[padre] il figlio ha finito\n");
    return 0;
}
