#define _DEFAULT_SOURCE
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>

#include "allocator.h"

#define POOL_SIZE 65536
#define TOTAL_SIZE (POOL_SIZE + sizeof(Allocator))
#define COUNT 128

int main(void)
{
    void *memory = mmap(NULL, TOTAL_SIZE, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(memory != MAP_FAILED);
    Allocator *a = createMemoryAllocator(memory, TOTAL_SIZE);
    assert(a != NULL && a->size == POOL_SIZE);
    assert(alloc(a, 0) == NULL);
    assert(alloc(a, SIZE_MAX) == NULL);
    free_block(a, NULL);

    size_t half = POOL_SIZE / 2 - sizeof(Block);
    void *left = alloc(a, half);
    void *right = alloc(a, half);
    assert(left && right && left != right);
    assert(alloc(a, 1) == NULL);
    free_block(a, left);
    void *again = alloc(a, half);
    assert(again == left);
    free_block(a, right);
    free_block(a, again);

    unsigned char *p[COUNT];
    size_t sizes[COUNT];
    for (int i = 0; i < COUNT; ++i) {
        sizes[i] = 1 + i * 31 % 240;
        p[i] = alloc(a, sizes[i]);
        assert(p[i] != NULL);
        assert((uintptr_t)p[i] % _Alignof(max_align_t) == 0);
        memset(p[i], i, sizes[i]);
    }
    for (int i = 0; i < COUNT; i += 2) {
        free_block(a, p[i]);
    }
    for (int i = 0; i < COUNT; i += 2) {
        sizes[i] = 97;
        p[i] = alloc(a, sizes[i]);
        assert(p[i] != NULL);
        memset(p[i], i, sizes[i]);
    }
    for (int i = COUNT - 1; i >= 0; --i) {
        for (size_t j = 0; j < sizes[i]; ++j) {
            assert(p[i][j] == i);
        }
        free_block(a, p[i]);
    }

    void *whole = alloc(a, POOL_SIZE - sizeof(Block));
    assert(whole != NULL);
    assert(alloc(a, 1) == NULL);
    free_block(a, whole);
    munmap(memory, TOTAL_SIZE);

    size_t length = strlen(algorithm);
    if (write(STDOUT_FILENO, algorithm, length) != (ssize_t)length) {
        return 1;
    }
    if (write(STDOUT_FILENO, " OK\n", 4) != 4) {
        return 1;
    }
    return 0;
}
