#define _POSIX_C_SOURCE 200809L
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <semaphore.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>

#define SHM_SIZE 4096

volatile sig_atomic_t stop_requested = 0;

void handle_sigusr1(int sig) {
    (void)sig;
    stop_requested = 1;
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        const char msg[] = "error: usage: ./server <input_file>\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    char shm_name[64];
    char sem_empty_name[64];
    char sem_full_name[64];
    
    snprintf(shm_name, sizeof(shm_name), "/shm_lab8_%d", getpid());
    snprintf(sem_empty_name, sizeof(sem_empty_name), "/sem_empty_lab8_%d", getpid());
    snprintf(sem_full_name, sizeof(sem_full_name), "/sem_full_lab8_%d", getpid());

    struct sigaction sa;
    sa.sa_handler = handle_sigusr1;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; 
    sigaction(SIGUSR1, &sa, NULL);

    int shm = shm_open(shm_name, O_CREAT | O_RDWR, 0600);
    if (shm == -1) {
        const char msg[] = "error: failed to create SHM\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    if (ftruncate(shm, SHM_SIZE) == -1) {
        const char msg[] = "error: failed to resize SHM\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    char *shm_buf = mmap(NULL, SHM_SIZE, PROT_READ | PROT_WRITE, MAP_SHARED, shm, 0);
    if (shm_buf == MAP_FAILED) {
        const char msg[] = "error: failed to map SHM\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    sem_t *sem_empty = sem_open(sem_empty_name, O_CREAT | O_RDWR, 0600, 1);
    sem_t *sem_full = sem_open(sem_full_name, O_CREAT | O_RDWR, 0600, 0);
    
    if (sem_empty == SEM_FAILED || sem_full == SEM_FAILED) {
        const char msg[] = "error: failed to create semaphores\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    pid_t client = fork();
    if (client == 0) {
        char *args[] = {"./client", shm_name, sem_empty_name, sem_full_name, NULL};
        execv("./client", args);
        
        const char msg[] = "error: failed to exec client\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    } else if (client == -1) {
        const char msg[] = "error: failed to fork\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        _exit(EXIT_FAILURE);
    }

    FILE *fp = fopen(argv[1], "r");
    if (!fp) {
        const char msg[] = "error: failed to open input file\n";
        write(STDERR_FILENO, msg, sizeof(msg) - 1);
        stop_requested = 1;
    }

    if (fp && !stop_requested) {
        char line[SHM_SIZE - sizeof(uint32_t)];
        bool running = true;
        
        while (running && fgets(line, sizeof(line), fp)) {
            if (sem_wait(sem_empty) == -1 && errno == EINTR) {
                break;
            }
            
            if (stop_requested) break;

            uint32_t *length = (uint32_t *)shm_buf;
            char *text = shm_buf + sizeof(uint32_t);

            *length = strlen(line) + 1;
            strcpy(text, line);

            sem_post(sem_full);
        }

        if (!stop_requested) {
            sem_wait(sem_empty);
            uint32_t *length = (uint32_t *)shm_buf;
            *length = UINT32_MAX;
            sem_post(sem_full);
        }
        fclose(fp);
    }

    waitpid(client, NULL, 0);

    sem_unlink(sem_full_name);
    sem_unlink(sem_empty_name);
    shm_unlink(shm_name);
    
    sem_close(sem_full);
    sem_close(sem_empty);
    munmap(shm_buf, SHM_SIZE);
    close(shm);

    return EXIT_SUCCESS;
}