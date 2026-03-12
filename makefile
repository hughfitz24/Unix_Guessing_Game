CC = gcc
CFLAGS = -g -Wall
TARGETS = client server
SOURCES = client.c server.c inet_validate.c readwrite.c
HEADERS = inet_validate.h readwrite.h client.h server.h quizDB.h
EXTRA_FILES = Makefile

all: $(TARGETS) clean

client: client.o inet_validate.o readwrite.o
	$(CC) $(CFLAGS) -o client client.o inet_validate.o readwrite.o

client.o: client.c server.h inet_validate.h readwrite.h
	$(CC) $(CFLAGS) -c client.c

server: server.o inet_validate.o readwrite.o
	$(CC) $(CFLAGS) -o server server.o inet_validate.o readwrite.o

server.o: server.c server.h inet_validate.h readwrite.h
	$(CC) $(CFLAGS) -c server.c

clean:
	rm -rf *.o

tarfile:
	tar -czvf TCP_QUIZ.tar.gz $(SOURCES) $(HEADERS) $(EXTRA_FILES)

