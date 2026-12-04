#ifndef COMMON_H
#define COMMON_H

#define _POSIX_C_SOURCE 200809L

#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <semaphore.h>
#include <errno.h>
#include <limits.h>
#include <string.h>
#include <time.h>

typedef struct {
    int symbol;
    int error;
} Shared;

static inline void print_error(const char *message)
{
    write(STDERR_FILENO, message, strlen(message));
    write(STDERR_FILENO, "\n", 1);
}

static inline int wait_sem(sem_t *sem)
{
    int result;

    do {
        result = sem_wait(sem);
    } while (result == -1 && errno == EINTR);

    return result;
}

static inline int number_to_string(long long number, char *text)
{
    char reversed[32];
    int count = 0;
    int length = 0;

    if (number < 0) {
        text[length++] = '-';
        number = -number;
    }

    do {
        reversed[count++] = '0' + number % 10;
        number /= 10;
    } while (number != 0);

    while (count > 0)
        text[length++] = reversed[--count];

    text[length] = '\0';
    return length;
}

#endif
