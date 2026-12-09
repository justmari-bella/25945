CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LDFLAGS = -lsocket -lnsl

all: server30 client30

server30: server30.c
	gcc $(CFLAGS) -o server30 server30.c $(LDFLAGS)

client30: client30.c
	gcc $(CFLAGS) -o client30 client30.c $(LDFLAGS)

clean:
	rm -f server30 client30 socket

.PHONY: all clean
