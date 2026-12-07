/*
 * Esempio 22 – Ricevere da una coda di messaggi POSIX (capitolo 5)
 *
 * Apre la coda "/tpsit_coda" (creandola se non esiste) e riceve i messaggi:
 * escono in ordine di PRIORITÀ, non di arrivo. mq_receive() blocca se la coda
 * è vuota; qui si usa mq_timedreceive() per smettere dopo 3 secondi senza
 * messaggi. Con l'opzione -r alla fine la coda viene rimossa (mq_unlink).
 *
 * Il buffer passato a mq_receive() deve essere grande almeno quanto
 * mq_msgsize, altrimenti la chiamata fallisce con EMSGSIZE.
 *
 * Compilazione:  gcc -Wall -Wextra -o 22-mq_ricevi 22-mq_ricevi.c -lrt
 * Esecuzione:    ./22-mq_ricevi [-r]
 * Prova anche ad avviare prima il ricevitore e poi, da un altro terminale,
 * ./21-mq_invia 3 "ciao": il messaggio arriva subito.
 */
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define NOME_CODA  "/tpsit_coda"
#define ATTESA_S   3

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(int argc, char *argv[]) {
    struct mq_attr attr = {0};
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = 256;
    mqd_t coda = mq_open(NOME_CODA, O_CREAT | O_RDONLY, 0644, &attr);
    if (coda == (mqd_t) -1) errore("mq_open");

    mq_getattr(coda, &attr);                          /* gli attributi veri della coda */
    printf("Coda %s: al massimo %ld messaggi da %ld byte, ora ne contiene %ld\n",
           NOME_CODA, attr.mq_maxmsg, attr.mq_msgsize, attr.mq_curmsgs);
    char *buffer = malloc(attr.mq_msgsize);
    if (buffer == NULL) errore("malloc");

    int ricevuti = 0;
    for (;;) {
        struct timespec scadenza;
        clock_gettime(CLOCK_REALTIME, &scadenza);     /* mq_timedreceive vuole un istante assoluto */
        scadenza.tv_sec += ATTESA_S;
        unsigned priorita;
        ssize_t n = mq_timedreceive(coda, buffer, attr.mq_msgsize, &priorita, &scadenza);
        if (n == -1) {
            if (errno == ETIMEDOUT) break;
            errore("mq_timedreceive");
        }
        printf("Ricevuto (priorità %u, %zd byte): \"%s\"\n", priorita, n, buffer);
        ricevuti++;
    }
    printf("Nessun messaggio da %d secondi: ricevuti %d messaggi\n", ATTESA_S, ricevuti);

    free(buffer);
    mq_close(coda);
    if (argc > 1 && strcmp(argv[1], "-r") == 0) {
        mq_unlink(NOME_CODA);
        printf("Coda %s rimossa\n", NOME_CODA);
    }
    return 0;
}
