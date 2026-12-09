#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>

#define SOCKET_PATH "./socket"
#define BUF_SIZE 2048

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <client_name> [morse_file]\n", argv[0]);
        return 1;
    }
    const char *name = argv[1];
    int sock_fd;
    struct sockaddr_un addr;

    signal(SIGPIPE, SIG_IGN);

    sock_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock_fd == -1) { perror("socket"); exit(EXIT_FAILURE); }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (connect(sock_fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("connect"); close(sock_fd); exit(EXIT_FAILURE);
    }

    printf("[%s] Connected.\n", name);

    if (argc > 2) {
        FILE *f = fopen(argv[2], "r");
        if (!f) { perror("fopen"); close(sock_fd); return 1; }
        char morse[BUF_SIZE];
        size_t len = fread(morse, 1, sizeof(morse) - 1, f);
        morse[len] = '\0';
        fclose(f);

        char message[BUF_SIZE + 7];
        snprintf(message, sizeof(message), "MORSE:%s\n", morse);
        write(sock_fd, message, strlen(message));
        printf("[%s] Sent Morse from %s\n", name, argv[2]);
    } else {
        const char *messages[] = {
            "hello from client\n",
            "this is a test message\n"
        };
        for (int i = 0; i < 2; i++) {
            char buf[256];
            snprintf(buf, sizeof(buf), "[%s] %s", name, messages[i]);
            write(sock_fd, buf, strlen(buf));
            printf("[%s] Sent: %s", name, buf);
            usleep(500000);
        }
    }

    close(sock_fd);
    return 0;
}
