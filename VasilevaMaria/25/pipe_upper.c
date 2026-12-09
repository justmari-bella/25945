#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>
#include <sys/wait.h>

#define BUF_SIZE 1024

int main() {
    int pipefd[2];
    pid_t pid;

    if (pipe(pipefd) == -1) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    pid = fork();
    if (pid == -1) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (pid == 0) {
        close(pipefd[1]);
        char buffer[BUF_SIZE];
        ssize_t n;
        printf("[CHILD] Запущен. Ожидаю данные от родителя...\n");
        fflush(stdout);

        while ((n = read(pipefd[0], buffer, sizeof(buffer) - 1)) > 0) {
            buffer[n] = '\0';
            for (ssize_t i = 0; i < n; i++) {
		unsigned char ch = (unsigned char)buffer[i];
                if (isprint(ch) || ch == '\n' || ch == '\t') {
        		buffer[i] = toupper(ch);
    		}
            }
            printf("[CHILD] Получено и преобразовано: %s", buffer);
            fflush(stdout);
        }

        close(pipefd[0]);
        exit(EXIT_SUCCESS);
    } else {
        close(pipefd[0]);
        printf("[PARENT] Связь через канал установлена!\n");
        printf("[PARENT] Введите текст (пустая строка или Ctrl+D — выход):\n");

        char input[BUF_SIZE];
        while (1) {
            printf("> ");
            fflush(stdout);

            if (fgets(input, sizeof(input), stdin) == NULL) {
                break;
            }

            if (input[0] == '\n' || input[0] == '\0') {
                printf("[PARENT] Пустая строка — завершаю ввод.\n");
                break;
            }

            write(pipefd[1], input, strlen(input));
        }

        close(pipefd[1]);
        wait(NULL);
        printf("[PARENT] Потомок завершился. Родитель тоже завершает работу.\n");
    }

    return 0;
}
