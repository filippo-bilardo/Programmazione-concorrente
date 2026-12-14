/*
 * Esempio 18 – Race condition tra processi (capitolo 4)
 *
 * N processi figli incrementano 1.000.000 di volte lo stesso contatore in
 * memoria condivisa. Il risultato atteso è N × 1.000.000, ma "contatore++"
 * è lettura + somma + scrittura: se due processi leggono lo stesso valore,
 * un incremento va perso. È la stessa race condition dei thread (modulo 10),
 * ma tra processi.
 *
 * Il contatore è "volatile" solo per impedire al compilatore di tenerlo in
 * un registro e fare un'unica scrittura alla fine: non lo rende atomico.
 *
 * Compilazione:  gcc -Wall -Wextra -O2 -o 18-race_tra_processi 18-race_tra_processi.c
 * Esecuzione:    ./18-race_tra_processi [numero_processi]
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <unistd.h>

#define INCREMENTI 1000000L

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(int argc, char *argv[]) {
    int n = (argc > 1) ? atoi(argv[1]) : 4;

    volatile long *contatore = mmap(NULL, sizeof(long), PROT_READ | PROT_WRITE,
                                    MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (contatore == MAP_FAILED) errore("mmap");
    *contatore = 0;

    for (int i = 0; i < n; i++) {
        pid_t pid = fork();
        if (pid == -1) errore("fork");
        if (pid == 0) {
            for (long k = 0; k < INCREMENTI; k++) (*contatore)++;   /* sezione critica NON protetta */
            _exit(EXIT_SUCCESS);
        }
    }
    while (wait(NULL) > 0) ;                          /* attende tutti i figli */

    long atteso = n * INCREMENTI;
    printf("Processi: %d\nAtteso:   %ld\nOttenuto: %ld\nPersi:    %ld (%.1f%%)\n",
           n, atteso, *contatore, atteso - *contatore, 100.0 * (atteso - *contatore) / atteso);
    munmap((void *) contatore, sizeof(long));
    return 0;
}
