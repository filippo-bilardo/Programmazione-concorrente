/*
 * Esempio 25 – Il client per il server dell'esempio 24 (capitolo 5)
 *
 *   socket()   crea il socket
 *   connect()  si collega all'indirizzo del server (/tmp/tpsit_socket)
 *   write() / read()  dialogo nei due sensi sullo stesso socket
 *   close()    il server riceve EOF
 *
 * Compilazione:  gcc -Wall -Wextra -o 25-unix_socket_client 25-unix_socket_client.c
 * Esecuzione:    ./25-unix_socket_client ciao mondo     (con il server già avviato)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>

#define PERCORSO "/tmp/tpsit_socket"

static void errore(const char *msg) { perror(msg); exit(EXIT_FAILURE); }

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s messaggio [messaggio...]\n", argv[0]);
        return EXIT_FAILURE;
    }
    int s = socket(AF_UNIX, SOCK_STREAM, 0);
    if (s == -1) errore("socket");
    struct sockaddr_un indirizzo;
    memset(&indirizzo, 0, sizeof indirizzo);
    indirizzo.sun_family = AF_UNIX;
    strncpy(indirizzo.sun_path, PERCORSO, sizeof indirizzo.sun_path - 1);

    if (connect(s, (struct sockaddr *) &indirizzo, sizeof indirizzo) == -1) {
        perror("connect");
        fprintf(stderr, "Il server è in esecuzione?\n");
        return EXIT_FAILURE;
    }
    for (int i = 1; i < argc; i++) {
        if (write(s, argv[i], strlen(argv[i])) == -1) errore("write");
        char risposta[256];
        ssize_t n = read(s, risposta, sizeof risposta - 1);
        if (n <= 0) errore("read");
        risposta[n] = '\0';
        printf("[client %d] \"%s\" → \"%s\"\n", getpid(), argv[i], risposta);
        sleep(1);                                     /* per vedere più client contemporanei */
    }
    close(s);
    return 0;
}
