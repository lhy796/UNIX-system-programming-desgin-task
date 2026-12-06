CC = gcc
CFLAGS = -Wall -pthread -Wno-unused-variable

all: server.out client1.out client2.out clear.out

server.out: server.c
	$(CC) $(CFLAGS) -o server.out server.c

client1.out: client1.c
	$(CC) $(CFLAGS) -o client1.out client1.c

client2.out: client2.c
	$(CC) $(CFLAGS) -o client2.out client2.c

clear.out: clear.c
	$(CC) $(CFLAGS) -o clear.out clear.c

clean:
	rm -f server.out client1.out client2.out clear.out

