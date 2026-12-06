/*
 * Esempio 03 – La pipe più semplice (capitolo 2)
 *
 * pipe(fd) chiede al kernel di creare un canale a senso unico e
 * restituisce due file descriptor:
 *     fd[0]  estremità di LETTURA
 *     fd[1]  estremità di SCRITTURA
 * Ciò che si scrive in fd[1] si legge da fd[0], nello stesso ordine
 * (FIFO, first in first out). I dati stanno in un buffer del kernel,
 * non su disco.
 *
 * Qui un solo processo scrive e poi legge: serve solo a vedere come
 * funziona. Nell'esempio 04 la pipe collega due processi.
 *
 * Compilazione:  gcc -Wall -Wextra -o 03-pipe_base 03-pipe_base.c
 * Esecuzione:    ./03-pipe_base
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    int fd[2];
    if (pipe(fd) == -1) errore("pipe");
    printf("Pipe creata: fd[0] = %d (lettura), fd[1] = %d (scrittura)\n", fd[0], fd[1]);

    const char *messaggi[] = {"primo ", "secondo ", "terzo"};
    for (int i = 0; i < 3; i++) {
        ssize_t n = write(fd[1], messaggi[i], strlen(messaggi[i]));
        if (n == -1) errore("write");
        printf("Scritti %zd byte: \"%s\"\n", n, messaggi[i]);
    }

    char buffer[100];
    ssize_t letti = read(fd[0], buffer, sizeof buffer - 1);   /* legge tutto ciò che c'è */
    if (letti == -1) errore("read");
    buffer[letti] = '\0';
    printf("Letti %zd byte in una sola read(): \"%s\"\n", letti, buffer);
    printf("Nota: la pipe trasporta BYTE, non messaggi: i confini tra le write() si perdono.\n");

    close(fd[0]);
    close(fd[1]);
    return 0;
}
