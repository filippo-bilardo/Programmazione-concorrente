/*
 * Esempio 19 – Mutua esclusione con un semaforo POSIX con nome (capitolo 4)
 *
 * È l'esempio 18 corretto. Un semaforo è un contatore del kernel con due
 * operazioni atomiche:
 *     sem_wait(s)   se il valore è > 0 lo decrementa, altrimenti ASPETTA;
 *     sem_post(s)   incrementa il valore (e sveglia chi aspetta).
 * Con valore iniziale 1 si ottiene un "mutex": un solo processo alla volta
 * supera sem_wait() ed entra nella sezione critica.
 *
 * Il semaforo ha un NOME ("/tpsit_mutex"): lo possono aprire anche processi
 * non parenti; su Linux compare come /dev/shm/sem.tpsit_mutex.
 *
 * Per brevità ogni figlio protegge blocchi di 1000 incrementi: entrare e
 * uscire dalla sezione critica a ogni incremento sarebbe corretto ma lento
 * (prova a mettere BLOCCO a 1 e confronta i tempi).
 *
 * Compilazione:  gcc -Wall -Wextra -O2 -pthread -o 19-semaforo_con_nome 19-semaforo_con_nome.c -lrt
 * Esecuzione:    ./19-semaforo_con_nome [numero_processi]
 */
#include <fcntl.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define INCREMENTI 1000000L
#define BLOCCO     1000L                              /* incrementi per ogni ingresso */
#define NOME_SEM   "/tpsit_mutex"

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

static double secondi(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

int main(int argc, char *argv[]) {
    int n = (argc > 1) ? atoi(argv[1]) : 4;

    volatile long *contatore = mmap(NULL, sizeof(long), PROT_READ | PROT_WRITE,
                                    MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (contatore == MAP_FAILED) errore("mmap");
    *contatore = 0;

    sem_unlink(NOME_SEM);                             /* elimina eventuali avanzi di esecuzioni precedenti */
    sem_t *mutex = sem_open(NOME_SEM, O_CREAT | O_EXCL, 0600, 1);   /* valore iniziale 1 */
    if (mutex == SEM_FAILED) errore("sem_open");

    double inizio = secondi();
    for (int i = 0; i < n; i++) {
        pid_t pid = fork();
        if (pid == -1) errore("fork");
        if (pid == 0) {                               /* il figlio eredita il semaforo aperto */
            for (long k = 0; k < INCREMENTI; k += BLOCCO) {
                sem_wait(mutex);                      /* ---- inizio sezione critica */
                for (long j = 0; j < BLOCCO; j++) (*contatore)++;
                sem_post(mutex);                      /* ---- fine sezione critica */
            }
            sem_close(mutex);
            _exit(EXIT_SUCCESS);
        }
    }
    while (wait(NULL) > 0) ;

    printf("Processi: %d\nAtteso:   %ld\nOttenuto: %ld  (%s)\nTempo:    %.3f s\n",
           n, n * INCREMENTI, *contatore,
           *contatore == n * INCREMENTI ? "corretto" : "ERRORE", secondi() - inizio);

    sem_close(mutex);
    sem_unlink(NOME_SEM);                             /* altrimenti resta in /dev/shm */
    munmap((void *) contatore, sizeof(long));
    return 0;
}
