CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2 -D_POSIX_C_SOURCE=200112L
LDFLAGS = -lsocket -lnsl

all: server31 client31

server31: server31.c
	gcc $(CFLAGS) -o server31 server31.c $(LDFLAGS)

client31: client31.c
	gcc $(CFLAGS) -o client31 client31.c $(LDFLAGS)

clean:
	rm -f server31 client31 socket

.PHONY: all clean
