CC = gcc
CFLAGS = -O3 -march=native -fopenmp -Wall -Wextra

all: tc

tc: src/tc.c
	$(CC) $(CFLAGS) -o tc src/tc.c

clean:
	rm -f tc