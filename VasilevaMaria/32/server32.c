#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <fcntl.h>
#include <aio.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <time.h>

#define SOCKET_PATH "./socket"
#define MAX_CLIENTS 100
#define BUF_SIZE 2048

volatile sig_atomic_t keep_running = 1;

struct client {
    int fd;
    int id;
    struct aiocb cb;
    char byte;
    char line[BUF_SIZE];
    size_t line_len;
    int active;
};

struct client clients[MAX_CLIENTS];
int client_count = 0;
int next_id = 1;

void handle_sigint(int sig) { (void)sig; keep_running = 0; }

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

void arm_read(int slot) {
    struct client *c = &clients[slot];
    memset(&c->cb, 0, sizeof(struct aiocb));
    c->cb.aio_fildes = c->fd;
    c->cb.aio_buf = &c->byte;
    c->cb.aio_nbytes = 1;
    c->cb.aio_offset = 0;
    c->cb.aio_sigevent.sigev_notify = SIGEV_NONE;

    if (aio_read(&c->cb) == -1) {
        if (errno != EAGAIN && errno != EINPROGRESS) {
            perror("aio_read");
            close(c->fd);
            c->fd = -1;
            c->active = 0;
            client_count--;
        }
    }
}

void process_line(int slot) {
    struct client *c = &clients[slot];
    if (c->line_len == 0) return;

    c->line[c->line_len] = '\0';

    if (strncmp(c->line, "MORSE:", 6) == 0) {
        printf("[СЕРВЕР] Получен Морзе от клиента %d\n", c->id);
        play_morse(c->line + 6);
    } else {
        for (size_t i = 0; i < c->line_len; i++)
            c->line[i] = toupper((unsigned char)c->line[i]);
        printf("[Клиент %d]: %s", c->id, c->line);
        fflush(stdout);
    }

    c->line_len = 0;
}

int main() {
    int server_fd;
    struct sockaddr_un addr;

    signal(SIGINT, handle_sigint);
    signal(SIGTERM, handle_sigint);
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

    int flags = fcntl(server_fd, F_GETFL, 0);
    fcntl(server_fd, F_SETFL, flags | O_NONBLOCK);

    for (int i = 0; i < MAX_CLIENTS; i++) { 
        clients[i].fd = -1; 
        clients[i].active = 0; 
        clients[i].line_len = 0;
    }

    printf("[СЕРВЕР] AIO-сервер запущен на %s\n", SOCKET_PATH);
    printf("[СЕРВЕР] Ctrl+C для остановки.\n");

    while (keep_running) {
        int new_fd = accept(server_fd, NULL, NULL);
        if (new_fd >= 0) {
            int slot = -1;
            for (int i = 0; i < MAX_CLIENTS; i++)
                if (clients[i].fd == -1) { slot = i; break; }
            if (slot == -1) {
                printf("[СЕРВЕР] Нет свободных слотов. Отклоняем.\n");
                close(new_fd);
            } else {
                int cflags = fcntl(new_fd, F_GETFL, 0);
                fcntl(new_fd, F_SETFL, cflags & ~O_NONBLOCK);
                clients[slot].fd = new_fd;
                clients[slot].id = next_id++;
                clients[slot].active = 1;
                clients[slot].line_len = 0;
                client_count++;
                printf("[СЕРВЕР] Клиент %d подключён (slot=%d fd=%d). Всего: %d\n",
                       clients[slot].id, slot, new_fd, client_count);
                arm_read(slot);
            }
        } else if (errno != EAGAIN && errno != EWOULDBLOCK) {
            perror("accept");
        }

        for (int i = 0; i < MAX_CLIENTS; i++) {
            if (!clients[i].active) continue;
            int err = aio_error(&clients[i].cb);
            if (err == EINPROGRESS || err == EAGAIN) continue;
            if (err != 0 && err != ECANCELED) {
                printf("[СЕРВЕР] Клиент %d ошибка: %s\n", clients[i].id, strerror(err));
                close(clients[i].fd); clients[i].fd = -1; clients[i].active = 0; client_count--;
                continue;
            }
            if (err == 0) {
                ssize_t ret = aio_return(&clients[i].cb);
                if (ret > 0) {
                    char ch = clients[i].byte;
                    if (ch == '\n' || ch == '\r') {
                        process_line(i);
                    } else if (clients[i].line_len < BUF_SIZE - 1) {
                        clients[i].line[clients[i].line_len++] = ch;
                    } else {
                        clients[i].line_len = 0;
                    }
                    arm_read(i);
                } else if (ret == 0) {
                    printf("\n[СЕРВЕР] Клиент %d отключился (EOF). Осталось: %d\n",
                           clients[i].id, client_count - 1);
                    close(clients[i].fd); clients[i].fd = -1; clients[i].active = 0; client_count--;
                } else {
                    perror("aio_return");
                    close(clients[i].fd); clients[i].fd = -1; clients[i].active = 0; client_count--;
                }
            }
        }
        usleep(10000);
    }

    for (int i = 0; i < MAX_CLIENTS; i++)
        if (clients[i].active) { aio_cancel(clients[i].fd, &clients[i].cb); close(clients[i].fd); }
    close(server_fd);
    unlink(SOCKET_PATH);
    printf("\n[СЕРВЕР] Завершение работы.\n");
    return 0;
}
