#include "allocator.h"

const char algorithm[] = "First Fit";

Allocator *createMemoryAllocator(void *memory, size_t memory_size)
{
    if (memory_size < sizeof(Allocator) + 2 * sizeof(Block)) {
        return NULL;
    }

    Allocator *a = memory;
    a->base = (unsigned char *)memory + sizeof(Allocator);
    a->size = memory_size - sizeof(Allocator);

    Block *first = (Block *)a->base;
    first->size = a->size;
    first->next = NULL;
    a->heads[0] = first;
    return a;
}

void *alloc(Allocator *a, size_t size)
{
    if (size == 0 || size > a->size - sizeof(Block)) {
        return NULL;
    }

    size_t align = _Alignof(max_align_t);
    size_t need = sizeof(Block) + (size + align - 1) / align * align;

    Block **link = &a->heads[0];
    while (*link != NULL && (*link)->size < need) {
        link = &(*link)->next;
    }
    Block *block = *link;
    if (block == NULL) {
        return NULL;
    }

    if (block->size - need >= sizeof(Block) + align) {
        Block *rest = (Block *)((unsigned char *)block + need);
        rest->size = block->size - need;
        rest->next = block->next;
        block->size = need;
        *link = rest;
    } else {
        *link = block->next;
    }
    return block + 1;
}

void free_block(Allocator *a, void *ptr)
{
    if (ptr == NULL) {
        return;
    }

    Block *block = (Block *)ptr - 1;
    Block *prev = NULL;
    Block *next = a->heads[0];
    while (next != NULL && (unsigned char *)next < (unsigned char *)block) {
        prev = next;
        next = next->next;
    }

    block->next = next;
    if (next != NULL && (unsigned char *)block + block->size == (unsigned char *)next) {
        block->size += next->size;
        block->next = next->next;
    }

    if (prev == NULL) {
        a->heads[0] = block;
    } else if ((unsigned char *)prev + prev->size == (unsigned char *)block) {
        prev->size += block->size;
        prev->next = block->next;
    } else {
        prev->next = block;
    }
}
