/*
 * Esempio 07 – Ridirigere lo standard output con dup2() (capitolo 2)
 *
 * dup2(vecchio, nuovo) fa sì che il file descriptor "nuovo" punti allo
 * stesso file di "vecchio" (chiudendo prima "nuovo" se era aperto).
 * Con dup2(fd_file, 1) tutto ciò che il programma scrive sullo standard
 * output (printf, puts, write(1, ...)) finisce nel file.
 * È ciò che fa la shell con  comando > file.
 *
 * Con dup() si salva una copia del vecchio stdout per ripristinarlo.
 *
 * Compilazione:  gcc -Wall -Wextra -o 07-dup2_ridirezione 07-dup2_ridirezione.c
 * Esecuzione:    ./07-dup2_ridirezione
 */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    printf("1) Questa riga va sul terminale\n");
    fflush(stdout);                                   /* svuota il buffer di stdio PRIMA di ridirigere */

    int fd = open("07-uscita.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) errore("open");
    int stdout_salvato = dup(STDOUT_FILENO);          /* copia del terminale */
    if (stdout_salvato == -1) errore("dup");

    if (dup2(fd, STDOUT_FILENO) == -1) errore("dup2"); /* ora 1 = 07-uscita.txt */
    close(fd);                                        /* basta il descriptor 1 */
    printf("2) Questa riga finisce nel file 07-uscita.txt\n");
    printf("3) Anche questa\n");
    fflush(stdout);

    dup2(stdout_salvato, STDOUT_FILENO);              /* ripristina il terminale */
    close(stdout_salvato);
    printf("4) Di nuovo sul terminale. Contenuto del file:\n");
    fflush(stdout);
    execlp("cat", "cat", "07-uscita.txt", (char *) NULL);
    errore("execlp");
}
