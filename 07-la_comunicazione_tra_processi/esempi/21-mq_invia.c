/*
 * Esempio 21 – Inviare messaggi su una coda di messaggi POSIX (capitolo 5)
 *
 * Una coda di messaggi conserva MESSAGGI interi (non un flusso di byte come la
 * pipe), ognuno con una PRIORITÀ: chi riceve ottiene sempre per primo il
 * messaggio più urgente, a parità di priorità il più vecchio.
 *   mq_open(nome, O_CREAT | O_WRONLY, permessi, &attributi)
 *   mq_send(coda, testo, lunghezza, priorità)   → blocca se la coda è piena
 * La coda esiste nel kernel anche quando nessun processo la tiene aperta:
 * i messaggi aspettano il destinatario (su Linux: ls -l /dev/mqueue).
 *
 * Compilazione:  gcc -Wall -Wextra -o 21-mq_invia 21-mq_invia.c -lrt
 * Esecuzione:    ./21-mq_invia                       (5 messaggi di prova)
 *                ./21-mq_invia 7 "testo" 2 "altro"   (coppie priorità testo)
 *                ./22-mq_ricevi
 */
#include <fcntl.h>
#include <mqueue.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define NOME_CODA  "/tpsit_coda"
#define MAX_MSG    10                                 /* messaggi al massimo nella coda */
#define DIM_MSG    256                                /* byte al massimo per messaggio */

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(int argc, char *argv[]) {
    struct mq_attr attr = {0};
    attr.mq_maxmsg = MAX_MSG;
    attr.mq_msgsize = DIM_MSG;
    mqd_t coda = mq_open(NOME_CODA, O_CREAT | O_WRONLY, 0644, &attr);
    if (coda == (mqd_t) -1) errore("mq_open");

    const char *prova[] = {"1", "lavare i piatti", "5", "studiare per la verifica",
                           "1", "riordinare la camera", "9", "IL GATTO HA FAME", "5", "fare gli esercizi"};
    char **coppie = (argc > 1) ? argv + 1 : (char **) prova;
    int n = (argc > 1) ? argc - 1 : 10;
    if (n % 2 != 0) { fprintf(stderr, "Uso: %s [priorità testo]...\n", argv[0]); return EXIT_FAILURE; }

    for (int i = 0; i < n; i += 2) {
        unsigned priorita = (unsigned) atoi(coppie[i]);
        const char *testo = coppie[i + 1];
        if (mq_send(coda, testo, strlen(testo) + 1, priorita) == -1) errore("mq_send");
        printf("Inviato con priorità %u: \"%s\"\n", priorita, testo);
    }
    struct mq_attr stato;
    mq_getattr(coda, &stato);
    printf("Messaggi in attesa nella coda %s: %ld su %ld\n", NOME_CODA, stato.mq_curmsgs, stato.mq_maxmsg);
    mq_close(coda);                                   /* la coda e i messaggi restano */
    return 0;
}
