CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic

.PHONY: all run test clean
all: first_fit buddy

first_fit: main.c first_fit.c allocator.h
	$(CC) $(CFLAGS) main.c first_fit.c -o first_fit

buddy: main.c buddy.c allocator.h
	$(CC) $(CFLAGS) main.c buddy.c -o buddy

run: all
	@echo "Algorithm   Request      Use (%)     Alloc ns      Free ns"
	@./first_fit
	@./buddy

test: test_first_fit test_buddy
	./test_first_fit
	./test_buddy

test_first_fit: test.c first_fit.c allocator.h
	$(CC) $(CFLAGS) test.c first_fit.c -o test_first_fit

test_buddy: test.c buddy.c allocator.h
	$(CC) $(CFLAGS) test.c buddy.c -o test_buddy

clean:
	rm -f first_fit buddy test_first_fit test_buddy
