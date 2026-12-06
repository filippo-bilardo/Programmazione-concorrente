/*
 * Esempio 17 – Leggere una memoria condivisa POSIX (capitolo 4)
 *
 * Apre in sola lettura la memoria "/tpsit_bacheca" creata dall'esempio 16,
 * la mappa con PROT_READ, stampa il contenuto e, se si passa l'opzione -r,
 * la rimuove con shm_unlink().
 *
 * Compilazione:  gcc -Wall -Wextra -o 17-shm_lettore 17-shm_lettore.c -lrt
 * Esecuzione:    ./17-shm_lettore        (legge)
 *                ./17-shm_lettore -r     (legge e rimuove)
 */
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define NOME_SHM "/tpsit_bacheca"

struct bacheca {                                      /* deve coincidere con l'esempio 16 */
    int    avvisi;
    pid_t  autore;
    time_t quando;
    char   testo[200];
};

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(int argc, char *argv[]) {
    int fd = shm_open(NOME_SHM, O_RDONLY, 0);
    if (fd == -1) {
        perror("shm_open");
        fprintf(stderr, "Esegui prima ./16-shm_scrittore\n");
        return EXIT_FAILURE;
    }
    struct stat st;
    if (fstat(fd, &st) == -1) errore("fstat");
    if ((size_t) st.st_size < sizeof(struct bacheca)) {
        fprintf(stderr, "Dimensione inattesa: %ld byte\n", (long) st.st_size);
        return EXIT_FAILURE;
    }
    const struct bacheca *b = mmap(NULL, sizeof *b, PROT_READ, MAP_SHARED, fd, 0);
    if (b == MAP_FAILED) errore("mmap");
    close(fd);

    char data[64];
    strftime(data, sizeof data, "%d/%m/%Y %H:%M:%S", localtime(&b->quando));
    printf("Bacheca (%ld byte): avviso n. %d del processo %d, %s\n  \"%s\"\n",
           (long) st.st_size, b->avvisi, (int) b->autore, data, b->testo);
    munmap((void *) b, sizeof *b);

    if (argc > 1 && strcmp(argv[1], "-r") == 0) {
        if (shm_unlink(NOME_SHM) == -1) errore("shm_unlink");
        printf("Memoria condivisa %s rimossa\n", NOME_SHM);
    }
    return 0;
}
