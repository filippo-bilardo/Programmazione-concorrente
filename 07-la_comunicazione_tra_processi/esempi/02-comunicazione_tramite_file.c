/*
 * Esempio 02 – Comunicare tramite un file, e i suoi limiti (capitolo 1)
 *
 * Il modo più semplice per passare un dato da un processo a un altro è un
 * file: il figlio calcola un risultato e lo scrive, il padre lo legge.
 * Funziona, ma:
 *   1) il padre deve sapere QUANDO il dato è pronto: se legge troppo presto
 *      trova il file vuoto (qui serve wait(), cioè aspettare la fine del figlio);
 *   2) i dati passano dal disco (lento) e restano lì se nessuno li cancella;
 *   3) non si può leggere "man mano" che il figlio produce i dati.
 * Le pipe (capitolo 2) risolvono tutti e tre i problemi.
 *
 * Compilazione:  gcc -Wall -Wextra -o 02-comunicazione_tramite_file 02-comunicazione_tramite_file.c
 * Esecuzione:    ./02-comunicazione_tramite_file
 */
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

static void leggi_risultato(const char *quando) {
    FILE *f = fopen("02-risultato.txt", "r");
    long valore;
    if (f != NULL && fscanf(f, "%ld", &valore) == 1)
        printf("Padre (%s): il risultato è %ld\n", quando, valore);
    else
        printf("Padre (%s): il file non c'è o è vuoto!\n", quando);
    if (f != NULL) fclose(f);
}

int main(void) {
    remove("02-risultato.txt");

    pid_t pid = fork();
    if (pid == -1) errore("fork");

    if (pid == 0) {                                   /* figlio: calcolo lento */
        long somma = 0;
        for (long i = 1; i <= 1000; i++) somma += i * i;
        sleep(1);                                     /* il calcolo richiede tempo */
        FILE *f = fopen("02-risultato.txt", "w");
        if (f == NULL) errore("fopen");
        fprintf(f, "%ld\n", somma);
        fclose(f);
        exit(EXIT_SUCCESS);
    }

    leggi_risultato("subito dopo fork");              /* troppo presto */
    if (waitpid(pid, NULL, 0) == -1) errore("waitpid");
    leggi_risultato("dopo waitpid");                  /* ora il dato è pronto */
    remove("02-risultato.txt");                       /* pulizia: altrimenti resta sul disco */
    return 0;
}
