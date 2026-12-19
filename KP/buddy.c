#include "allocator.h"

const char algorithm[] = "Buddy";

static int order(size_t size)
{
    int k = 0;
    while (size > 1) {
        size /= 2;
        ++k;
    }
    return k;
}

static void push(Allocator *a, Block *block, int k)
{
    block->next = a->heads[k];
    a->heads[k] = block;
}

Allocator *createMemoryAllocator(void *memory, size_t memory_size)
{
    if (memory_size < sizeof(Allocator) + 2 * sizeof(Block)) {
        return NULL;
    }

    Allocator *a = memory;
    *a = (Allocator){0};
    a->base = (unsigned char *)memory + sizeof(Allocator);
    int k = order(memory_size - sizeof(Allocator));
    a->size = (size_t)1 << k;

    Block *first = (Block *)a->base;
    first->size = a->size;
    push(a, first, k);
    return a;
}

void *alloc(Allocator *a, size_t size)
{
    if (size == 0 || size > a->size - sizeof(Block)) {
        return NULL;
    }

    size_t need = size + sizeof(Block);
    int k = order(need - 1) + 1;
    int max_order = order(a->size);
    while (k <= max_order && a->heads[k] == NULL) {
        ++k;
    }
    if (k > max_order) {
        return NULL;
    }

    Block *block = a->heads[k];
    a->heads[k] = block->next;

    while (block->size / 2 >= need) {
        block->size /= 2;
        Block *right = (Block *)((unsigned char *)block + block->size);
        right->size = block->size;
        push(a, right, --k);
    }
    return block + 1;
}

void free_block(Allocator *a, void *ptr)
{
    if (ptr == NULL) {
        return;
    }

    Block *block = (Block *)ptr - 1;
    int k = order(block->size);
    while (block->size < a->size) {
        
        size_t offset = (unsigned char *)block - a->base;
        size_t other = offset ^ block->size;
        Block *buddy = (Block *)(a->base + other);

        Block **link = &a->heads[k];
        while (*link != NULL && *link != buddy) {
            link = &(*link)->next;
        }
        if (*link == NULL) {
            break;
        }

        *link = buddy->next;
        if (other < offset) {
            block = buddy;
        }
        block->size *= 2;
        ++k;
    }
    push(a, block, k);
}
