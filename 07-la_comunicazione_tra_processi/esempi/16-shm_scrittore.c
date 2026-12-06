/*
 * Esempio 16 – Scrivere in una memoria condivisa POSIX (capitolo 4)
 *
 * La memoria condivisa POSIX ha un NOME (es. "/tpsit_bacheca"), quindi la
 * possono usare anche processi non parenti. I passi:
 *   1) shm_open(nome, O_CREAT | O_RDWR, permessi)  → un file descriptor;
 *   2) ftruncate(fd, dimensione)                    → stabilisce la dimensione;
 *   3) mmap(..., MAP_SHARED, fd, 0)                 → la "attacca" al processo;
 *   4) si legge e si scrive come una normale struct;
 *   5) munmap() e close() alla fine.
 * L'oggetto resta in /dev/shm finché qualcuno non chiama shm_unlink()
 * (qui lo fa il lettore, esempio 17).
 *
 * Compilazione:  gcc -Wall -Wextra -o 16-shm_scrittore 16-shm_scrittore.c -lrt
 * Esecuzione:    ./16-shm_scrittore "Verifica di TPSIT martedì"
 *                ls -l /dev/shm      ← compare tpsit_bacheca
 *                ./17-shm_lettore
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

struct bacheca {
    int    avvisi;                                    /* quante volte è stata scritta */
    pid_t  autore;
    time_t quando;
    char   testo[200];
};

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(int argc, char *argv[]) {
    const char *testo = (argc > 1) ? argv[1] : "Avviso di prova";

    int fd = shm_open(NOME_SHM, O_CREAT | O_RDWR, 0644);
    if (fd == -1) errore("shm_open");
    if (ftruncate(fd, sizeof(struct bacheca)) == -1) errore("ftruncate");

    struct bacheca *b = mmap(NULL, sizeof *b, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (b == MAP_FAILED) errore("mmap");
    close(fd);                                        /* la mappatura resta valida */

    b->avvisi++;                                      /* una nuova shm parte da zero */
    b->autore = getpid();
    b->quando = time(NULL);
    snprintf(b->testo, sizeof b->testo, "%s", testo);

    printf("Scritto l'avviso n. %d in %s (%zu byte): \"%s\"\n",
           b->avvisi, NOME_SHM, sizeof *b, b->testo);
    munmap(b, sizeof *b);
    return 0;
}
