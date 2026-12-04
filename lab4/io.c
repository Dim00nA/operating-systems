#include <string.h>
#include <unistd.h>
#include "io.h"

int read_line(char *line, size_t size) {
    size_t length = 0;
    char symbol;
    ssize_t count;

    while ((count = read(STDIN_FILENO, &symbol, 1)) > 0 && symbol != '\n') {
        if (length + 1 < size) {
            line[length++] = symbol;
        }
    }

    line[length] = '\0';
    return count > 0 || length > 0;
}

void print_text(const char *text) {
    write(STDOUT_FILENO, text, strlen(text));
}

void print_int(int number) {
    char buffer[16];
    int position = sizeof(buffer);

    do {
        buffer[--position] = '0' + number % 10;
        number /= 10;
    } while (number > 0);

    write(STDOUT_FILENO, buffer + position, sizeof(buffer) - position);
}

void print_float(float number) {
    if (number < 0) {
        print_text("-");
        number = -number;
    }

    unsigned long long scaled = (unsigned long long)((double)number * 1000000 + 0.5);
    char buffer[32];
    int position = sizeof(buffer);

    for (int i = 0; i < 6; ++i) {
        buffer[--position] = '0' + scaled % 10;
        scaled /= 10;
    }
    buffer[--position] = '.';

    do {
        buffer[--position] = '0' + scaled % 10;
        scaled /= 10;
    } while (scaled > 0);

    write(STDOUT_FILENO, buffer + position, sizeof(buffer) - position);
}
