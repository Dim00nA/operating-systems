#include "common.h"
#include <signal.h>

static int wait_answer(sem_t *answer, pid_t *pid)
{
    while (1) {
        struct timespec time;
        if (clock_gettime(CLOCK_REALTIME, &time) == -1)
            return -1;
        time.tv_sec++;

        if (sem_timedwait(answer, &time) == 0)
            return 0;

        if (errno == EINTR)
            continue;

        if (errno != ETIMEDOUT)
            return -1;

        pid_t ended = waitpid(*pid, NULL, WNOHANG);
        if (ended > 0 || (ended == -1 && errno == ECHILD)) {
            *pid = -1;
            return -1;
        }
        if (ended == -1 && errno != EINTR)
            return -1;
    }
}

int main(void)
{
    char filename[4096];
    char pid_text[32];
    char memory_name[64] = "/lab3_memory_";
    char request_name[64] = "/lab3_request_";
    char answer_name[64] = "/lab3_answer_";
    char symbol;
    int length = 0;
    int result = 1;
    int fd = -1;
    pid_t pid = -1;

    Shared *shared = MAP_FAILED;
    sem_t *request = SEM_FAILED;
    sem_t *answer = SEM_FAILED;

    write(STDOUT_FILENO, "Output file: ", 13);

    ssize_t count;
    while ((count = read(STDIN_FILENO, &symbol, 1)) == 1) {
        if (symbol == '\n')
            break;

        if (length == (int)sizeof(filename) - 1) {
            print_error("File name is too long");
            return 1;
        }

        filename[length++] = symbol;
    }

    if (count == -1 || length == 0)
        return 1;

    filename[length] = '\0';

    number_to_string(getpid(), pid_text);
    strcat(memory_name, pid_text);
    strcat(request_name, pid_text);
    strcat(answer_name, pid_text);

    fd = shm_open(memory_name, O_CREAT | O_EXCL | O_RDWR, 0600);
    if (fd == -1)
        goto cleanup;

    if (ftruncate(fd, sizeof(Shared)) == -1)
        goto cleanup;

    shared = mmap(NULL, sizeof(Shared), PROT_READ | PROT_WRITE,
                  MAP_SHARED, fd, 0);

    if (shared == MAP_FAILED)
        goto cleanup;

    shared->error = 0;

    request = sem_open(request_name, O_CREAT | O_EXCL, 0600, 0);
    answer = sem_open(answer_name, O_CREAT | O_EXCL, 0600, 0);

    if (request == SEM_FAILED || answer == SEM_FAILED)
        goto cleanup;

    pid = fork();

    if (pid == -1)
        goto cleanup;

    if (pid == 0) {
        execl("./child", "./child", filename, memory_name,
              request_name, answer_name, (char *)NULL);

        print_error("Cannot start child");
        _exit(1);
    }

    if (wait_answer(answer, &pid) == -1 || shared->error)
        goto cleanup;

    while (1) {
        count = read(STDIN_FILENO, &symbol, 1);

        if (count == -1 && errno == EINTR)
            continue;

        shared->symbol = count == 1 ? (unsigned char)symbol : -1;

        if (sem_post(request) == -1)
            break;

        if (wait_answer(answer, &pid) == -1)
            break;

        if (shared->error) {
            if (shared->error == 1)
                print_error("Division by zero");
            break;
        }

        if (count <= 0) {
            result = count == 0 ? 0 : 1;
            break;
        }
    }

cleanup:
    if (pid > 0) {
        if (result != 0)
            kill(pid, SIGTERM);

        while (waitpid(pid, NULL, 0) == -1 && errno == EINTR) {}
    }

    if (request != SEM_FAILED) {
        sem_close(request);
        sem_unlink(request_name);
    }

    if (answer != SEM_FAILED) {
        sem_close(answer);
        sem_unlink(answer_name);
    }

    if (shared != MAP_FAILED)
        munmap(shared, sizeof(Shared));

    if (fd != -1) {
        close(fd);
        shm_unlink(memory_name);
    }

    if (result != 0)
        print_error("Program stopped with an error");

    return result;
}
