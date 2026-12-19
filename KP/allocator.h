#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>
#include <limits.h>

typedef struct Block {
    _Alignas(max_align_t) size_t size;
    struct Block *next;
} Block;

typedef struct {
    _Alignas(max_align_t) unsigned char *base;
    size_t size;
    Block *heads[sizeof(size_t) * CHAR_BIT];
} Allocator;

extern const char algorithm[];

Allocator *createMemoryAllocator(void *memory, size_t memory_size);
void *alloc(Allocator *allocator, size_t size);
void free_block(Allocator *allocator, void *ptr);

#endif
