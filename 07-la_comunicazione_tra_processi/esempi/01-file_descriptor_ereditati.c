/*
 * Esempio 01 – I file descriptor dopo fork() (capitolo 1)
 *
 * Un file descriptor è un piccolo intero che identifica un file aperto
 * (0 = stdin, 1 = stdout, 2 = stderr, poi 3, 4, ...). Dopo fork() il figlio
 * riceve una COPIA della tabella dei file descriptor del padre: i numeri
 * puntano agli STESSI file aperti, con la stessa posizione di lettura e
 * scrittura (offset).
 *
 * Il programma apre un file, poi padre e figlio vi scrivono a turno: le
 * righe non si sovrascrivono, perché condividono l'offset. Infine il
 * figlio elenca i propri file descriptor leggendo /proc/self/fd.
 *
 * Compilazione:  gcc -Wall -Wextra -o 01-file_descriptor_ereditati 01-file_descriptor_ereditati.c
 * Esecuzione:    ./01-file_descriptor_ereditati
 */
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

static void scrivi(int fd, const char *testo) {
    if (write(fd, testo, strlen(testo)) == -1) errore("write");
}

int main(void) {
    int fd = open("01-diario.txt", O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd == -1) errore("open");
    printf("Il padre ha aperto il file con il descriptor %d\n", fd);

    pid_t pid = fork();
    if (pid == -1) errore("fork");

    if (pid == 0) {                                   /* figlio */
        for (int i = 1; i <= 3; i++) {
            scrivi(fd, "figlio: riga\n");
            usleep(100000);
        }
        printf("\nFile descriptor aperti dal figlio (/proc/self/fd):\n");
        DIR *d = opendir("/proc/self/fd");
        if (d == NULL) errore("opendir");
        struct dirent *e;
        while ((e = readdir(d)) != NULL) {
            if (e->d_name[0] == '.') continue;
            char percorso[300], destinazione[256];
            snprintf(percorso, sizeof percorso, "/proc/self/fd/%s", e->d_name);
            ssize_t n = readlink(percorso, destinazione, sizeof destinazione - 1);
            if (n == -1) continue;
            destinazione[n] = '\0';
            printf("  %s -> %s\n", e->d_name, destinazione);
        }
        closedir(d);
        close(fd);
        exit(EXIT_SUCCESS);
    }

    for (int i = 1; i <= 3; i++) {                    /* padre */
        usleep(50000);
        scrivi(fd, "padre:  riga\n");
        usleep(50000);
    }
    close(fd);
    wait(NULL);

    printf("\nContenuto di 01-diario.txt (nessuna riga sovrascritta: l'offset è condiviso):\n");
    fflush(stdout);
    execlp("cat", "cat", "01-diario.txt", (char *) NULL);
    errore("execlp");
}
