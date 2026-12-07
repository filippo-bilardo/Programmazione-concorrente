/*
 * Esempio 26 – Confronto delle prestazioni dei meccanismi IPC (capitolo 5)
 *
 * Il padre invia MB megabyte a un figlio con cinque meccanismi diversi e
 * misura il tempo dall'inizio dell'invio alla fine del figlio:
 *   pipe, FIFO, socketpair  → i dati vengono COPIATI due volte
 *                             (processo → kernel → processo);
 *   coda di messaggi        → come sopra, ma a blocchi di al massimo 8 KiB;
 *   memoria condivisa       → nessun passaggio dal kernel per i dati: solo i
 *                             semafori per sincronizzarsi (buffer circolare
 *                             di 4 blocchi da 64 KiB).
 * Il figlio conta i byte ricevuti per controllare che arrivino tutti.
 *
 * Compilazione:  gcc -Wall -Wextra -O2 -pthread -o 26-confronto_prestazioni 26-confronto_prestazioni.c -lrt
 * Esecuzione:    ./26-confronto_prestazioni [MB]          (predefinito 256)
 * I tempi dipendono molto dalla macchina: conta il confronto, non i numeri.
 */
#include <errno.h>
#include <fcntl.h>
#include <mqueue.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define BLOCCO   (64 * 1024)
#define BLOCCO_MQ 8192
#define SLOT     4
#define FIFO     "/tmp/tpsit_fifo_prestazioni"
#define CODA     "/tpsit_coda_prestazioni"

static long totale;                                   /* byte da trasferire */
static char dati[BLOCCO];

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

static double adesso(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec + t.tv_nsec / 1e9;
}

static void scrivi_tutto(int fd, const char *p, size_t n) {
    while (n > 0) {
        ssize_t w = write(fd, p, n);
        if (w == -1) errore("write");
        p += w;
        n -= w;
    }
}

/* Il figlio legge da fd fino a EOF; esce con 0 se ha ricevuto tutti i byte. */
static void figlio_lettore(int fd) {
    static char buffer[BLOCCO];
    long ricevuti = 0;
    ssize_t n;
    while ((n = read(fd, buffer, sizeof buffer)) > 0) ricevuti += n;
    _exit(ricevuti == totale ? 0 : 1);
}

static void stampa(const char *nome, double inizio, pid_t pid) {
    int stato;
    waitpid(pid, &stato, 0);
    double t = adesso() - inizio;
    printf("%-22s %8.3f s  %9.0f MB/s  %s\n", nome, t, totale / 1048576.0 / t,
           WIFEXITED(stato) && WEXITSTATUS(stato) == 0 ? "ok" : "DATI ERRATI");
}

static void prova_pipe(void) {
    int fd[2];
    if (pipe(fd) == -1) errore("pipe");
    double inizio = adesso();
    pid_t pid = fork();
    if (pid == 0) { close(fd[1]); figlio_lettore(fd[0]); }
    close(fd[0]);
    for (long i = 0; i < totale; i += BLOCCO) scrivi_tutto(fd[1], dati, BLOCCO);
    close(fd[1]);
    stampa("pipe", inizio, pid);
}

static void prova_fifo(void) {
    unlink(FIFO);
    if (mkfifo(FIFO, 0600) == -1) errore("mkfifo");
    double inizio = adesso();
    pid_t pid = fork();
    if (pid == 0) {
        int fd = open(FIFO, O_RDONLY);
        if (fd == -1) errore("open");
        figlio_lettore(fd);
    }
    int fd = open(FIFO, O_WRONLY);
    if (fd == -1) errore("open");
    for (long i = 0; i < totale; i += BLOCCO) scrivi_tutto(fd, dati, BLOCCO);
    close(fd);
    stampa("FIFO", inizio, pid);
    unlink(FIFO);
}

static void prova_socketpair(void) {
    int sv[2];
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, sv) == -1) errore("socketpair");
    double inizio = adesso();
    pid_t pid = fork();
    if (pid == 0) { close(sv[0]); figlio_lettore(sv[1]); }
    close(sv[1]);
    for (long i = 0; i < totale; i += BLOCCO) scrivi_tutto(sv[0], dati, BLOCCO);
    close(sv[0]);
    stampa("socket UNIX", inizio, pid);
}

static void prova_coda(void) {
    struct mq_attr attr = {0};
    attr.mq_maxmsg = 10;
    attr.mq_msgsize = BLOCCO_MQ;
    mq_unlink(CODA);
    mqd_t coda = mq_open(CODA, O_CREAT | O_RDWR, 0600, &attr);
    if (coda == (mqd_t) -1) errore("mq_open");
    double inizio = adesso();
    pid_t pid = fork();
    if (pid == 0) {
        static char buffer[BLOCCO_MQ];
        long ricevuti = 0;
        while (ricevuti < totale) {
            ssize_t n = mq_receive(coda, buffer, sizeof buffer, NULL);
            if (n == -1) errore("mq_receive");
            ricevuti += n;
        }
        _exit(ricevuti == totale && buffer[0] == 'x' ? 0 : 1);
    }
    for (long i = 0; i < totale; i += BLOCCO_MQ)
        if (mq_send(coda, dati, BLOCCO_MQ, 0) == -1) errore("mq_send");
    stampa("coda di messaggi", inizio, pid);
    mq_close(coda);
    mq_unlink(CODA);
}

struct anello {
    sem_t vuoti, pieni;
    char  blocchi[SLOT][BLOCCO];
};

static void prova_memoria_condivisa(void) {
    struct anello *a = mmap(NULL, sizeof *a, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    if (a == MAP_FAILED) errore("mmap");
    sem_init(&a->vuoti, 1, SLOT);
    sem_init(&a->pieni, 1, 0);
    double inizio = adesso();
    pid_t pid = fork();
    if (pid == 0) {                                   /* un solo consumatore: basta un indice locale */
        static char copia[BLOCCO];
        long ricevuti = 0;
        for (int k = 0; ricevuti < totale; k = (k + 1) % SLOT) {
            sem_wait(&a->pieni);
            memcpy(copia, a->blocchi[k], BLOCCO);     /* "leggere" i dati, come read() */
            sem_post(&a->vuoti);
            ricevuti += BLOCCO;
        }
        _exit(ricevuti == totale && copia[0] == 'x' ? 0 : 1);
    }
    int k = 0;
    for (long i = 0; i < totale; i += BLOCCO, k = (k + 1) % SLOT) {
        sem_wait(&a->vuoti);
        memcpy(a->blocchi[k], dati, BLOCCO);          /* "scrivere" i dati, come write() */
        sem_post(&a->pieni);
    }
    stampa("memoria condivisa", inizio, pid);
    sem_destroy(&a->vuoti);
    sem_destroy(&a->pieni);
    munmap(a, sizeof *a);
}

int main(int argc, char *argv[]) {
    long mb = (argc > 1) ? atol(argv[1]) : 256;
    totale = mb * 1024 * 1024;
    memset(dati, 'x', sizeof dati);

    printf("Trasferimento di %ld MB dal padre al figlio\n\n", mb);
    printf("%-22s %10s  %14s  %s\n", "Meccanismo", "Tempo", "Velocità", "Controllo");
    prova_pipe();
    prova_fifo();
    prova_socketpair();
    prova_coda();
    prova_memoria_condivisa();
    return 0;
}
