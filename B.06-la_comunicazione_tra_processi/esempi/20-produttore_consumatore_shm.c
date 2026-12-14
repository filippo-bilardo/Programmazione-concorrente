/*
 * Esempio 20 – Produttore-consumatore tra processi (capitolo 4)
 *
 * Un processo produttore e due consumatori condividono un buffer circolare
 * di 5 posizioni in memoria condivisa. Come nel modulo 10, servono:
 *     vuoti   semaforo che conta le posizioni libere   (valore iniziale 5)
 *     pieni   semaforo che conta le posizioni occupate (valore iniziale 0)
 *     mutex   semaforo binario che protegge gli indici (valore iniziale 1)
 * Qui i semafori sono SENZA NOME: stanno dentro la memoria condivisa e si
 * inizializzano con sem_init(&s, 1, valore), dove 1 significa "condiviso tra
 * processi".
 *
 * Per terminare, il produttore inserisce un valore speciale (-1) per ogni
 * consumatore: chi lo riceve smette di consumare (la "pillola avvelenata").
 *
 * Compilazione:  gcc -Wall -Wextra -pthread -o 20-produttore_consumatore_shm 20-produttore_consumatore_shm.c -lrt
 * Esecuzione:    ./20-produttore_consumatore_shm
 */
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#define DIM          5
#define PRODOTTI     12
#define CONSUMATORI  2
#define FINE         (-1)

struct buffer {
    int   dati[DIM];
    int   in, out;                                    /* dove inserire, da dove prelevare */
    sem_t vuoti, pieni, mutex;
};

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

static void inserisci(struct buffer *b, int valore) {
    sem_wait(&b->vuoti);                              /* aspetta un posto libero */
    sem_wait(&b->mutex);
    b->dati[b->in] = valore;
    b->in = (b->in + 1) % DIM;
    sem_post(&b->mutex);
    sem_post(&b->pieni);                              /* un elemento in più */
}

static int preleva(struct buffer *b) {
    sem_wait(&b->pieni);                              /* aspetta un elemento */
    sem_wait(&b->mutex);
    int valore = b->dati[b->out];
    b->out = (b->out + 1) % DIM;
    sem_post(&b->mutex);
    sem_post(&b->vuoti);                              /* un posto libero in più */
    return valore;
}

int main(void) {
    struct buffer *b = mmap(NULL, sizeof *b, PROT_READ | PROT_WRITE,
                            MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (b == MAP_FAILED) errore("mmap");
    b->in = b->out = 0;
    if (sem_init(&b->vuoti, 1, DIM) == -1 || sem_init(&b->pieni, 1, 0) == -1 ||
        sem_init(&b->mutex, 1, 1) == -1) errore("sem_init");

    for (int c = 1; c <= CONSUMATORI; c++) {
        pid_t pid = fork();
        if (pid == -1) errore("fork");
        if (pid == 0) {                               /* consumatore */
            int consumati = 0, valore;
            while ((valore = preleva(b)) != FINE) {
                printf("    consumatore %d (pid %d) preleva %2d\n", c, getpid(), valore);
                fflush(stdout);
                consumati++;
                usleep(150000);                       /* consumare è lento */
            }
            printf("    consumatore %d: ricevuto FINE dopo %d elementi\n", c, consumati);
            fflush(stdout);                           /* _exit() non svuota il buffer di printf */
            _exit(EXIT_SUCCESS);
        }
    }

    for (int i = 1; i <= PRODOTTI; i++) {             /* il padre è il produttore */
        inserisci(b, i);
        int liberi;
        sem_getvalue(&b->vuoti, &liberi);
        printf("produttore inserisce %2d (posti liberi: %d)\n", i, liberi);
        fflush(stdout);
        usleep(30000);                                /* produrre è veloce: il buffer si riempie */
    }
    for (int c = 0; c < CONSUMATORI; c++) inserisci(b, FINE);

    while (wait(NULL) > 0) ;
    sem_destroy(&b->vuoti);
    sem_destroy(&b->pieni);
    sem_destroy(&b->mutex);
    munmap(b, sizeof *b);
    printf("Tutti i processi hanno terminato\n");
    return 0;
}
