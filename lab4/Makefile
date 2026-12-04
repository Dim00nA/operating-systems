CC = gcc
CFLAGS = -std=c11 -Wall -Wextra

all: lib1.so lib2.so program1 program2

lib1.so: lib1.c library.h
	$(CC) $(CFLAGS) -fPIC -shared lib1.c -o lib1.so -lm

lib2.so: lib2.c library.h
	$(CC) $(CFLAGS) -fPIC -shared lib2.c -o lib2.so -lm

program1: program1.c io.c io.h library.h lib1.so
	$(CC) $(CFLAGS) program1.c io.c -o program1 -L. -l1 -Wl,-rpath,'$$ORIGIN'

program2: program2.c io.c io.h library.h
	$(CC) $(CFLAGS) program2.c io.c -o program2 -ldl

clean:
	rm -f program1 program2 lib1.so lib2.so

.PHONY: all clean
