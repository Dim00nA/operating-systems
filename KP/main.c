#define _DEFAULT_SOURCE
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include "allocator.h"

#define POOL_SIZE (1024 * 1024)
#define TOTAL_SIZE (POOL_SIZE + sizeof(Allocator))
#define COUNT 512
#define REPEATS 100

static int64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}

static double utilization(void *memory, const size_t sizes[])
{
    Allocator *a = createMemoryAllocator(memory, TOTAL_SIZE);
    size_t used = 0;
    int i = 0;
    while (alloc(a, sizes[i]) != NULL) {
        used += sizes[i];
        i = (i + 1) % COUNT;
    }
    return 100.0 * used / TOTAL_SIZE;
}

static int benchmark(void *memory, const char *name, const size_t sizes[])
{
    void *blocks[COUNT];
    int64_t alloc_time = 0;
    int64_t free_time = 0;
    double factor = utilization(memory, sizes);
    for (int run = 0; run <= REPEATS; ++run) {
        Allocator *a = createMemoryAllocator(memory, TOTAL_SIZE);
        for (int i = 0; i < COUNT; ++i) {
            blocks[i] = alloc(a, sizes[i]);
        }
        for (int i = 0; i < COUNT; i += 2) {
            free_block(a, blocks[i]);
        }
        int64_t start = now_ns();
        for (int i = 0; i < COUNT; i += 2) {
            blocks[i] = alloc(a, sizes[COUNT - 1 - i]);
        }
        int64_t middle = now_ns();
        for (int i = 0; i < COUNT; ++i) {

            free_block(a, blocks[(i * 73) % COUNT]);
        }
        int64_t end = now_ns();
        if (run > 0) {
            alloc_time += middle - start;
            free_time += end - middle;
        }
    }

    char msg[160];
    int length = snprintf(msg, sizeof(msg), "%-11s %-10s %8.2f %12.2f %12.2f\n",
                          algorithm, name, factor, alloc_time / (REPEATS * COUNT / 2.0),
                          free_time / (REPEATS * COUNT * 1.0));
    if (length < 0 || (size_t)length >= sizeof(msg)) {
        return 1;
    }
    return write(STDOUT_FILENO, msg, length) != length;
}

int main(void)
{
    void *memory = mmap(NULL, TOTAL_SIZE, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (memory == MAP_FAILED) {
        const char msg[] = "mmap failed\n";
        if (write(STDERR_FILENO, msg, sizeof(msg) - 1) != sizeof(msg) - 1) {
            return 2;
        }
        return 1;
    }

    memset(memory, 0, TOTAL_SIZE);
    size_t small[COUNT], medium[COUNT], mixed[COUNT];
    for (int i = 0; i < COUNT; ++i) {
        small[i] = 48;
        medium[i] = 64;
        mixed[i] = 16 + (i * 137) % 481;
    }
    int failed = benchmark(memory, "48 B", small) ||
                 benchmark(memory, "64 B", medium) ||
                 benchmark(memory, "16-496 B", mixed);
    munmap(memory, TOTAL_SIZE);
    return failed;
}
