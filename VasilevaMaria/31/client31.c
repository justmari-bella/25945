#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "./socket"
#define BUF_SIZE 1024

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <client_name> [morse_file]\n", argv[0]);
        return 1;
    }
    const char *name = argv[1];
    int sock_fd;
    struct sockaddr_un addr;

    sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd == -1) { perror("socket"); exit(EXIT_FAILURE); }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(sock_fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("connect"); close(sock_fd); exit(EXIT_FAILURE);
    }

    printf("[%s] Подключен.\n", name);

    if (argc > 2) {
        FILE *f = fopen(argv[2], "r");
        if (!f) { perror("fopen"); close(sock_fd); return 1; }
        char morse[BUF_SIZE];
        size_t len = fread(morse, 1, sizeof(morse) - 1, f);
        morse[len] = '\0';
        fclose(f);

        char message[BUF_SIZE + 6];
        snprintf(message, sizeof(message), "MORSE:%s", morse);
        write(sock_fd, message, strlen(message));
        printf("[%s] Отправлен Морзе из %s\n", name, argv[2]);
    } else {
        const char *messages[] = {
            "[%s] Hello from client! Message #1\n",
            "[%s] Hello from client! Message #2\n",
            "[%s] Hello from client! Message #3\n"
        };
        for (int i = 0; i < 3; i++) {
            char msg[BUF_SIZE];
            snprintf(msg, sizeof(msg), messages[i], name);
            write(sock_fd, msg, strlen(msg));
            printf("[%s] Отправлено: %s", name, msg);
            usleep(500000);
        }
    }

    close(sock_fd);
    return 0;
}
