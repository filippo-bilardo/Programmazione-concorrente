/*
 * Esempio 05 – Perché bisogna chiudere le estremità inutilizzate (capitolo 2)
 *
 * read() su una pipe vuota restituisce 0 (EOF) solo quando NESSUN processo
 * tiene aperta un'estremità di scrittura. Se il figlio lettore dimentica di
 * chiudere la PROPRIA copia di fd[1], c'è sempre uno scrittore aperto
 * (lui stesso!) e read() resta bloccata per sempre, anche dopo che il padre
 * ha finito e chiuso tutto.
 *
 * Prova 1: il figlio NON chiude fd[1]  → resta bloccato; dopo 2 secondi un
 *          allarme (SIGALRM) lo sblocca per far terminare l'esempio.
 * Prova 2: il figlio chiude fd[1]      → riceve EOF e termina subito.
 *
 * Compilazione:  gcc -Wall -Wextra -o 05-pipe_eof_e_chiusura 05-pipe_eof_e_chiusura.c
 * Esecuzione:    ./05-pipe_eof_e_chiusura
 */
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

static void allarme(int sig) {
    (void) sig;
    const char msg[] = "  [figlio] 2 secondi senza EOF: sono bloccato in read()! Esco.\n";
    ssize_t r = write(STDOUT_FILENO, msg, sizeof msg - 1); /* in un handler si usa write, non printf */
    (void) r;
    _exit(EXIT_FAILURE);
}

static void prova(int chiudi_scrittura) {
    int fd[2];
    if (pipe(fd) == -1) errore("pipe");
    pid_t pid = fork();
    if (pid == -1) errore("fork");

    if (pid == 0) {
        signal(SIGALRM, allarme);
        alarm(2);
        if (chiudi_scrittura) close(fd[1]);           /* la riga che fa la differenza */
        char c;
        int letti = 0;
        while (read(fd[0], &c, 1) > 0) letti++;
        printf("  [figlio] EOF ricevuto dopo %d byte\n", letti);
        fflush(stdout);                               /* _exit() non svuota il buffer di printf */
        _exit(EXIT_SUCCESS);
    }

    close(fd[0]);
    if (write(fd[1], "dati", 4) == -1) errore("write");
    close(fd[1]);                                     /* il padre chiude correttamente */
    int stato;
    waitpid(pid, &stato, 0);
    printf("  [padre] il figlio è terminato con codice %d\n", WEXITSTATUS(stato));
}

int main(void) {
    printf("Prova 1: il figlio dimentica close(fd[1])\n");
    fflush(stdout);
    prova(0);
    printf("Prova 2: il figlio chiude fd[1]\n");
    fflush(stdout);
    prova(1);
    return 0;
}
