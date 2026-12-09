#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <string.h>
#include <time.h>

#define MAX_MORSE 1024

static volatile sig_atomic_t int_count = 0;
static volatile sig_atomic_t quit_requested = 0;

static char morse_pattern[MAX_MORSE];
static size_t morse_len = 0;

static void on_sigint(int sig) {
    (void)sig;
    char bell = '\a';
    if (int_count < 2147483647) int_count++;

    struct timespec ts_beep = {1, 0};
    struct timespec ts_pause = {1, 0};

    for (size_t i = 0; i < morse_len; i++) {
        if (morse_pattern[i] == '-') {
            write(STDOUT_FILENO, &bell, 1);
            nanosleep(&ts_beep, NULL);
        } else if (morse_pattern[i] == '.') {
            nanosleep(&ts_pause, NULL);
        }
    }
}

static void on_sigquit(int sig) {
    (void)sig;
    quit_requested = 1;
}

static int load_morse(const char *path) {
    FILE *f = fopen(path, "r");
    if (!f) return -1;
    morse_len = fread(morse_pattern, 1, MAX_MORSE - 1, f);
    morse_pattern[morse_len] = '\0';
    fclose(f);
    return 0;
}

int main(int argc, char *argv[]) {
    struct sigaction sa_int, sa_quit;

    if (argc > 1) {
        if (load_morse(argv[1]) == -1) {
            perror("load_morse");
            return EXIT_FAILURE;
        }
        printf("[DEBUG] Загружено %zu символов из %s\n", morse_len, argv[1]);
    } else {
        strcpy(morse_pattern, "-.-");
        morse_len = 3;
        printf("[DEBUG] Файл не указан, использую стандартный '-.-'\n");
    }

    sa_int.sa_handler = on_sigint;
    sigemptyset(&sa_int.sa_mask);
    sa_int.sa_flags = 0;

    sa_quit.sa_handler = on_sigquit;
    sigemptyset(&sa_quit.sa_mask);
    sa_quit.sa_flags = 0;

    if (sigaction(SIGINT, &sa_int, NULL) == -1 ||
        sigaction(SIGQUIT, &sa_quit, NULL) == -1) {
        perror("sigaction");
        return EXIT_FAILURE;
    }

    printf("Press Ctrl+C to play Morse; Ctrl+\\ to exit.\n");
    fflush(stdout);

    while (!quit_requested) pause();

    printf("\nSIGINT received %d time(s). Exiting.\n", (int)int_count);
    return EXIT_SUCCESS;
}
