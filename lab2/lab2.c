#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>

typedef struct {
    int *array;
    int *temp;
    size_t left;
    size_t right;
} ThreadArgs;



static void merge(int *array, int *temp, size_t left, size_t middle, size_t right)
{
    size_t i = left, j = middle, k = left;

    while (i < middle && j < right) {
        if (array[i] <= array[j])
            temp[k++] = array[i++];
        else
            temp[k++] = array[j++];
    }
    while (i < middle) temp[k++] = array[i++];
    while (j < right) temp[k++] = array[j++];

    for (i = left; i < right; ++i)
        array[i] = temp[i];
}

static void merge_sort(int *array, int *temp, size_t left, size_t right)
{
    if (right - left < 2) return;

    size_t middle = left + (right - left) / 2;
    merge_sort(array, temp, left, middle);
    merge_sort(array, temp, middle, right);
    merge(array, temp, left, middle, right);
}

static void *work(void *_args)
{
    ThreadArgs *args = (ThreadArgs *)_args;
    merge_sort(args->array, args->temp, args->left, args->right);
    return NULL;
}

static void parallel_sort(int *array, int *temp, size_t n, size_t n_threads)
{
    if (n_threads == 1) {
        merge_sort(array, temp, 0, n);
        return;
    }

    pthread_t *threads = malloc((n_threads - 1) * sizeof(pthread_t));
    ThreadArgs *thread_args = malloc(n_threads * sizeof(ThreadArgs));
    if (threads == NULL || thread_args == NULL) {
        fprintf(stderr, "Not enough memory\n");
        exit(1);
    }

    for (size_t i = 0; i < n_threads; ++i) {
        thread_args[i] = (ThreadArgs){
            .array = array,
            .temp = temp,
            .left = n * i / n_threads,
            .right = n * (i + 1) / n_threads,
        };
    }



    for (size_t i = 0; i < n_threads - 1; ++i) {
        int error = pthread_create(&threads[i], NULL, work, &thread_args[i]);
        if (error != 0) {
            fprintf(stderr, "pthread_create failed: %d\n", error);
            exit(1);
        }
    }
    work(&thread_args[n_threads - 1]);

    for (size_t i = 0; i < n_threads - 1; ++i) {
        int error = pthread_join(threads[i], NULL);
        if (error != 0) {
            fprintf(stderr, "pthread_join failed: %d\n", error);
            exit(1);
        }
    }



    for (size_t step = 1; step < n_threads; step *= 2) {
        for (size_t i = 0; i + step < n_threads; i += 2 * step) {
            size_t end = i + 2 * step;
            if (end > n_threads) end = n_threads;
            merge(array, temp, n * i / n_threads,
                  n * (i + step) / n_threads, n * end / n_threads);
        }
    }

    free(thread_args);
    free(threads);
}

static double milliseconds(void)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
        perror("clock_gettime");
        exit(1);
    }
    return now.tv_sec * 1000.0 + now.tv_nsec / 1000000.0;
}

static size_t read_number(const char *text)
{
    char *end;
    long value = strtol(text, &end, 10);
    if (*end != '\0' || value < 1 || value > 1000000000L) {
        fprintf(stderr, "Expected an integer from 1 to 1000000000\n");
        exit(1);
    }
    return (size_t)value;
}

int main(int argc, char **argv)
{
    size_t n = 1000000, n_threads = 4;
    int option;
    while ((option = getopt(argc, argv, "n:t:")) != -1) {
        if (option == 'n') n = read_number(optarg);
        else if (option == 't') n_threads = read_number(optarg);
        else {
            fprintf(stderr, "Usage: %s -n size -t threads\n", argv[0]);
            return 1;
        }
    }
    if (optind != argc || n_threads > n) {
        fprintf(stderr, "Use -n size -t threads, with threads <= size\n");
        return 1;
    }

    int *serial = malloc(n * sizeof(int));
    int *parallel = malloc(n * sizeof(int));
    int *temp = malloc(n * sizeof(int));
    if (serial == NULL || parallel == NULL || temp == NULL) {
        fprintf(stderr, "Not enough memory\n");
        free(serial);
        free(parallel);
        free(temp);
        return 1;
    }



    srand(1);
    for (size_t i = 0; i < n; ++i)
        serial[i] = parallel[i] = rand() % 2000001 - 1000000;

    double start = milliseconds();
    merge_sort(serial, temp, 0, n);
    double serial_time = milliseconds() - start;

    start = milliseconds();
    parallel_sort(parallel, temp, n, n_threads);
    double parallel_time = milliseconds() - start;

    int correct = 1;
    for (size_t i = 0; i < n; ++i) {
        if (serial[i] != parallel[i] || (i > 0 && serial[i - 1] > serial[i])) {
            correct = 0;
            break;
        }
    }

    printf("N: %zu; logical CPUs: %ld; thread limit: %zu\n",
           n, sysconf(_SC_NPROCESSORS_ONLN), n_threads);
    printf("Check: %s\n", correct ? "OK" : "FAILED");
    if (correct && serial_time > 0 && parallel_time > 0) {
        double speedup = serial_time / parallel_time;
        printf("Sequential: %.3f ms\n", serial_time);
        printf("Threads | Time (ms) | Speedup | Efficiency\n");
        printf("%zu | %.3f | %.4f | %.4f\n",
               n_threads, parallel_time, speedup, speedup / n_threads);
    } else if (correct) {
        fprintf(stderr, "Input is too small for this timer; increase -n\n");
    }

    free(temp);
    free(parallel);
    free(serial);
    return correct ? 0 : 1;
}
