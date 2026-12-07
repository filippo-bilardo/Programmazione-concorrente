/*
 * Esempio 08 – Come la shell esegue  ls -1 /usr/bin | wc -l  (capitolo 2)
 *
 *   1) il padre crea la pipe;
 *   2) primo figlio:  dup2(fd[1], 1)  → il suo stdout va nella pipe,
 *                     poi exec di "ls -1 /usr/bin";
 *   3) secondo figlio: dup2(fd[0], 0) → il suo stdin viene dalla pipe,
 *                     poi exec di "wc -l";
 *   4) il padre chiude ENTRAMBE le estremità (altrimenti wc non riceverebbe
 *      mai EOF) e attende i due figli.
 * ls e wc non sanno nulla della pipe: leggono e scrivono su 0 e 1 come sempre.
 *
 * Compilazione:  gcc -Wall -Wextra -o 08-ls_wc 08-ls_wc.c
 * Esecuzione:    ./08-ls_wc
 * Confronta con: ls -1 /usr/bin | wc -l
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    int fd[2];
    if (pipe(fd) == -1) errore("pipe");

    pid_t ls = fork();
    if (ls == -1) errore("fork");
    if (ls == 0) {
        dup2(fd[1], STDOUT_FILENO);                   /* stdout → pipe */
        close(fd[0]);
        close(fd[1]);                                 /* dopo dup2 non servono più */
        execlp("ls", "ls", "-1", "/usr/bin", (char *) NULL);
        errore("exec ls");
    }

    pid_t wc = fork();
    if (wc == -1) errore("fork");
    if (wc == 0) {
        dup2(fd[0], STDIN_FILENO);                    /* pipe → stdin */
        close(fd[0]);
        close(fd[1]);
        execlp("wc", "wc", "-l", (char *) NULL);
        errore("exec wc");
    }

    close(fd[0]);                                     /* il padre non usa la pipe */
    close(fd[1]);
    int stato;
    waitpid(ls, &stato, 0);
    printf("ls terminato con codice %d\n", WEXITSTATUS(stato));
    waitpid(wc, &stato, 0);
    printf("wc terminato con codice %d\n", WEXITSTATUS(stato));
    return 0;
}
