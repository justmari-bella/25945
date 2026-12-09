#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <poll.h>
#include <time.h>

#define SOCKET_PATH "./socket"
#define BUF_SIZE 1024
#define MAX_CLIENTS 10

volatile sig_atomic_t stop = 0;

void handle_sigint(int sig) { (void)sig; stop = 1; }

void play_morse(const char *pattern) {
    char bell = '\a';
    struct timespec ts_beep = {0, 200000 * 1000};
    struct timespec ts_pause = {1, 0};

    for (size_t i = 0; pattern[i] != '\0'; i++) {
        if (pattern[i] == '-') {
            write(STDOUT_FILENO, &bell, 1);
            fflush(stdout);
            nanosleep(&ts_beep, NULL);
        } else if (pattern[i] == '.') {
            nanosleep(&ts_pause, NULL);
        }
    }
}

int main() {
    int server_fd;
    struct sockaddr_un addr;
    struct pollfd fds[MAX_CLIENTS + 1];
    int nfds = 1;
    int client_count = 0;

    signal(SIGINT, handle_sigint);
    signal(SIGPIPE, SIG_IGN);

    unlink(SOCKET_PATH);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd == -1) { perror("socket"); exit(EXIT_FAILURE); }

    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, SOCKET_PATH, sizeof(addr.sun_path) - 1);

    if (bind(server_fd, (struct sockaddr*)&addr, sizeof(addr)) == -1) {
        perror("bind"); close(server_fd); exit(EXIT_FAILURE);
    }

    if (listen(server_fd, 5) == -1) {
        perror("listen"); close(server_fd); exit(EXIT_FAILURE);
    }

    printf("[СЕРВЕР] Запущен. Ожидание подключений на %s...\n", SOCKET_PATH);
    printf("[СЕРВЕР] Нажмите Ctrl+C для остановки.\n");

    fds[0].fd = server_fd;
    fds[0].events = POLLIN;
    for (int i = 1; i <= MAX_CLIENTS; i++) fds[i].fd = -1;

    while (!stop) {
        int ret = poll(fds, nfds, 1000);
        if (ret == -1) {
            if (errno == EINTR) continue;
            perror("poll"); break;
        }
        if (ret == 0) continue;

        for (int i = 0; i < nfds; i++) {
            if (fds[i].fd == -1) continue;
            if (fds[i].revents & POLLIN) {
                if (fds[i].fd == server_fd) {
                    int client_fd = accept(server_fd, NULL, NULL);
                    if (client_fd == -1) { perror("accept"); continue; }
                    int slot = -1;
                    for (int j = 1; j <= MAX_CLIENTS; j++)
                        if (fds[j].fd == -1) { slot = j; break; }
                    if (slot == -1) {
                        printf("[СЕРВЕР] Слишком много клиентов. Отклоняем.\n");
                        close(client_fd);
                    } else {
                        fds[slot].fd = client_fd;
                        fds[slot].events = POLLIN;
                        if (slot >= nfds) nfds = slot + 1;
                        client_count++;
                        printf("[СЕРВЕР] Новый клиент подключен (fd=%d). Всего: %d\n", client_fd, client_count);
                    }
                } else {
                    char buffer[BUF_SIZE];
                    ssize_t bytes_read = read(fds[i].fd, buffer, sizeof(buffer) - 1);
                    if (bytes_read > 0) {
                        buffer[bytes_read] = '\0';

                        if (strncmp(buffer, "MORSE:", 6) == 0) {
                            printf("[СЕРВЕР] Получен Морзе от клиента %d\n", fds[i].fd);
                            play_morse(buffer + 6);
                        } else {
                            for (ssize_t j = 0; j < bytes_read; j++)
                                buffer[j] = toupper((unsigned char)buffer[j]);
                            printf("[Клиент %d]: %s", fds[i].fd, buffer);
                        }
                        fflush(stdout);
                    } else if (bytes_read == 0) {
                        printf("[СЕРВЕР] Клиент %d отключился.\n", fds[i].fd);
                        close(fds[i].fd);
                        fds[i].fd = -1;
                        client_count--;
                        printf("[СЕРВЕР] Осталось клиентов: %d\n", client_count);
                        while (nfds > 1 && fds[nfds - 1].fd == -1) nfds--;
                    } else {
                        if (errno != EINTR) {
                            perror("read");
                            close(fds[i].fd);
                            fds[i].fd = -1;
                            client_count--;
                        }
                    }
                }
            }
        }
    }

    for (int i = 1; i < nfds; i++)
        if (fds[i].fd != -1) close(fds[i].fd);
    close(server_fd);
    unlink(SOCKET_PATH);
    printf("\n[СЕРВЕР] Завершение работы.\n");
    return 0;
}
