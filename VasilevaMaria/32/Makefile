CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -D_POSIX_C_SOURCE=200112L
LDFLAGS = -lsocket -lnsl -lrt

all: server32 client32

server32: server32.c
	gcc $(CFLAGS) -o server32 server32.c $(LDFLAGS)

client32: client32.c
	gcc $(CFLAGS) -o client32 client32.c $(LDFLAGS)

clean:
	rm -f server32 client32 socket

.PHONY: all clean
