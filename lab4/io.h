#ifndef IO_H
#define IO_H

#include <stddef.h>

int read_line(char *line, size_t size);
void print_text(const char *text);
void print_int(int number);
void print_float(float number);

#endif
