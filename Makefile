CC = gcc
CFLAGS = -O2 -Wall
LDLIBS = -lsctp

all: server client

server: src/server.c
	$(CC) $(CFLAGS) -o server src/server.c $(LDLIBS)

client: src/client.c
	$(CC) $(CFLAGS) -o client src/client.c $(LDLIBS)

clean:
	rm -f server client
