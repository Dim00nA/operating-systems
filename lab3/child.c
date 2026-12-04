#include "common.h"

int main(int argc, char *argv[])
{
    if (argc != 5)
        return 1;

    sem_t *request = sem_open(argv[3], 0);
    sem_t *answer = sem_open(argv[4], 0);
    Shared *shared = MAP_FAILED;

    int memory = -1;
    int file = -1;
    int exit_code = 1;

    if (request == SEM_FAILED || answer == SEM_FAILED)
        goto cleanup;

    memory = shm_open(argv[2], O_RDWR, 0);
    if (memory == -1)
        goto cleanup;

    shared = mmap(NULL, sizeof(Shared), PROT_READ | PROT_WRITE,
                  MAP_SHARED, memory, 0);

    if (shared == MAP_FAILED)
        goto cleanup;

    file = open(argv[1], O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (file == -1)
        shared->error = 2;

    if (sem_post(answer) == -1 || shared->error)
        goto cleanup;

    long long number = 0;
    int sign = 1;
    int digits = 0;
    int has_sign = 0;
    int first = 1;
    int result = 0;

    while (1) {
        if (wait_sem(request) == -1)
            break;

        int symbol = shared->symbol;

        if (symbol >= '0' && symbol <= '9') {
            number = number * 10 + symbol - '0';
            digits = 1;

            if (number > (long long)INT_MAX + 1)
                shared->error = 2;
        } else if ((symbol == '-' || symbol == '+') &&
                   !digits && !has_sign) {
            sign = symbol == '-' ? -1 : 1;
            has_sign = 1;
        } else {
            if (symbol != ' ' && symbol != '\t' &&
                symbol != '\r' && symbol != '\n' && symbol != -1)
                shared->error = 2;

            if (has_sign && !digits)
                shared->error = 2;

            if (digits && !shared->error) {
                long long value = number * sign;

                if (value < INT_MIN || value > INT_MAX) {
                    shared->error = 2;
                } else if (first) {
                    result = (int)value;
                    first = 0;
                } else if (value == 0) {
                    shared->error = 1;
                } else if (result == INT_MIN && value == -1) {
                    shared->error = 2;
                } else {
                    result /= (int)value;
                }
            }

            number = 0;
            sign = 1;
            digits = 0;
            has_sign = 0;

            if ((symbol == '\n' || symbol == -1) &&
                !first && !shared->error) {
                char text[32];
                int length = number_to_string(result, text);
                text[length++] = '\n';

                if (write(file, text, length) != length)
                    shared->error = 2;

                first = 1;
            }
        }

        if (sem_post(answer) == -1)
            break;

        if (shared->error || symbol == -1) {
            exit_code = shared->error ? 1 : 0;
            break;
        }
    }

cleanup:
    if (file != -1)
        close(file);

    if (shared != MAP_FAILED)
        munmap(shared, sizeof(Shared));

    if (memory != -1)
        close(memory);

    if (request != SEM_FAILED)
        sem_close(request);

    if (answer != SEM_FAILED)
        sem_close(answer);

    return exit_code;
}
