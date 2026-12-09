#include <stdio.h>

int main() {
    printf("I am about to crash!\n");
    int *p = NULL;
    *p = 42;
    return 0;
}
