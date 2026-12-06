/*
 * Esempio 15 – Memoria condivisa tra padre e figlio con mmap() (capitolo 4)
 *
 * Dopo fork() il figlio ha una COPIA della memoria del padre: le modifiche
 * fatte da uno non si vedono nell'altro. Con mmap(MAP_SHARED | MAP_ANONYMOUS)
 * il padre crea, PRIMA di fork(), una zona di memoria che resta davvero
 * condivisa: padre e figlio vedono le stesse celle.
 *
 * Il programma confronta una variabile normale e una variabile in memoria
 * condivisa, entrambe modificate dal figlio.
 *
 * Compilazione:  gcc -Wall -Wextra -o 15-mmap_anonima 15-mmap_anonima.c
 * Esecuzione:    ./15-mmap_anonima
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(void) {
    int normale = 10;                                 /* copiata da fork() */

    int *condivisa = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE,
                          MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (condivisa == MAP_FAILED) errore("mmap");
    *condivisa = 10;

    pid_t pid = fork();
    if (pid == -1) errore("fork");
    if (pid == 0) {
        normale = 99;
        *condivisa = 99;
        printf("Figlio: normale = %d, condivisa = %d (indirizzi %p e %p)\n",
               normale, *condivisa, (void *) &normale, (void *) condivisa);
        exit(EXIT_SUCCESS);
    }

    waitpid(pid, NULL, 0);
    printf("Padre:  normale = %d, condivisa = %d (indirizzi %p e %p)\n",
           normale, *condivisa, (void *) &normale, (void *) condivisa);
    printf("Gli indirizzi sono uguali, ma solo la memoria condivisa è la STESSA memoria fisica.\n");

    munmap(condivisa, sizeof(int));
    return 0;
}
