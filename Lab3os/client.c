#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <semaphore.h>
#include <signal.h>

#define SHM_SIZE 4096

int main(int argc, char *argv[]) {
    if (argc != 4) {
        const char msg[] = "error: client expects 3 arguments\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    const char *shm_name = argv[1];
    const char *sem_empty_name = argv[2];
    const char *sem_full_name = argv[3];

    int shm = shm_open(shm_name, O_RDWR, 0);
    if (shm == -1) {
        const char msg[] = "error: failed to open SHM\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    char *shm_buf = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm, 0);
    if (shm_buf == MAP_FAILED) {
        const char msg[] = "error: failed to map SHM\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    sem_t *sem_empty = sem_open(sem_empty_name, 0);
    sem_t *sem_full = sem_open(sem_full_name, 0);
    
    if (sem_empty == SEM_FAILED || sem_full == SEM_FAILED) {
        const char msg[] = "error: failed to open semaphores\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    bool running = true;
    while (running) {
        sem_wait(sem_full);

        uint32_t *length = (uint32_t *)shm_buf;
        char *text = shm_buf + sizeof(uint32_t);

        if (*length == UINT32_MAX) {
            running = false;
        } else if (*length > 0) {
            char local_buf[SHM_SIZE];
            strncpy(local_buf, text, SHM_SIZE - 1);
            local_buf[SHM_SIZE - 1] = '\0';
            *length = 0;

            sem_post(sem_empty);

            char *saveptr;
            char *token = strtok_r(local_buf, " \t\n\r", &saveptr);
            
            if (token != NULL) {
                int num = atoi(token);
                bool div_zero = false;

                while ((token = strtok_r(NULL, " \t\n\r", &saveptr)) != NULL) {
                    int denom = atoi(token);
                    
                    if (denom == 0) {
                        const char err_msg[] = "ОШИБКА: Деление на 0!\n";
                        write(STDOUT_FILENO, err_msg, sizeof(err_msg) - 1);
                        div_zero = true;
                        break;
                    }
                    
                    printf("%d / %d = %d\n", num, denom, num / denom);
                }

                if (div_zero) {
                    kill(getppid(), SIGUSR1);
                    running = false;
                }
            }
            continue;
        }
        
        sem_post(sem_empty);
    }

    sem_close(sem_full);
    sem_close(sem_empty);
    munmap(shm_buf, SHM_SIZE);
    close(shm);

    return EXIT_SUCCESS;
}