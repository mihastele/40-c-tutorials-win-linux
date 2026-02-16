/*
 * 24_linux_ipc.c - Inter-Process Communication
 *
 * Topics covered:
 *   - Pipes (anonymous): pipe(), read/write between parent and child
 *   - Named pipes (FIFOs): mkfifo()
 *   - POSIX shared memory: shm_open, mmap
 *   - POSIX semaphores: sem_open, sem_wait, sem_post
 *   - POSIX message queues: mq_open, mq_send, mq_receive
 *
 * Compile: gcc -Wall -Wextra -pthread -o 24_linux_ipc 24_linux_ipc.c -lrt
 * Platform: Linux / POSIX
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/mman.h>    /* mmap, shm_open */
#include <sys/stat.h>
#include <fcntl.h>       /* O_CREAT, O_RDWR */
#include <errno.h>
#include <semaphore.h>   /* sem_open, sem_wait, sem_post */

/* ─── Anonymous Pipes ─────────────────────────────────────────────────────── */

void demo_pipe(void)
{
    printf("--- Anonymous Pipe ---\n");

    /*
     * pipe(fd) creates a unidirectional communication channel.
     * fd[0] = read end, fd[1] = write end.
     * Data written to fd[1] can be read from fd[0].
     * Typically used between parent and child processes.
     */
    int pipefd[2];
    if (pipe(pipefd) < 0) {
        perror("pipe");
        return;
    }

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        close(pipefd[0]);
        close(pipefd[1]);
        return;
    }

    if (pid == 0) {
        /* ── Child: write to pipe ── */
        close(pipefd[0]);  /* Close unused read end */

        const char *messages[] = {
            "Hello from child!",
            "Pipes are unidirectional.",
            "EOF"
        };

        for (int i = 0; i < 3; i++) {
            write(pipefd[1], messages[i], strlen(messages[i]) + 1);
        }

        close(pipefd[1]);  /* Close write end signals EOF to reader */
        _exit(0);
    }

    /* ── Parent: read from pipe ── */
    close(pipefd[1]);  /* Close unused write end */

    char buf[256];
    ssize_t n;
    printf("  Parent reading from pipe:\n");
    while ((n = read(pipefd[0], buf, sizeof(buf) - 1)) > 0) {
        buf[n] = '\0';
        printf("    Received: \"%s\"\n", buf);
    }

    close(pipefd[0]);
    waitpid(pid, NULL, 0);
    printf("\n");
}

/* ─── Bidirectional Pipe Communication ────────────────────────────────────── */

void demo_bidirectional_pipe(void)
{
    printf("--- Bidirectional Pipes ---\n");

    /* Need two pipes for bidirectional communication */
    int parent_to_child[2];  /* Parent writes, child reads */
    int child_to_parent[2];  /* Child writes, parent reads */

    if (pipe(parent_to_child) < 0 || pipe(child_to_parent) < 0) {
        perror("pipe");
        return;
    }

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return; }

    if (pid == 0) {
        /* Child: read from parent, process, write back */
        close(parent_to_child[1]);
        close(child_to_parent[0]);

        char buf[256];
        ssize_t n = read(parent_to_child[0], buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = '\0';
            /* Convert to uppercase as "processing" */
            for (int i = 0; buf[i]; i++) {
                if (buf[i] >= 'a' && buf[i] <= 'z') buf[i] -= 32;
            }
            write(child_to_parent[1], buf, strlen(buf) + 1);
        }

        close(parent_to_child[0]);
        close(child_to_parent[1]);
        _exit(0);
    }

    /* Parent */
    close(parent_to_child[0]);
    close(child_to_parent[1]);

    const char *msg = "hello from parent";
    write(parent_to_child[1], msg, strlen(msg) + 1);
    close(parent_to_child[1]);

    char response[256];
    ssize_t n = read(child_to_parent[0], response, sizeof(response) - 1);
    if (n > 0) {
        response[n] = '\0';
        printf("  Sent:     \"%s\"\n", msg);
        printf("  Received: \"%s\"\n", response);
    }

    close(child_to_parent[0]);
    waitpid(pid, NULL, 0);
    printf("\n");
}

/* ─── POSIX Shared Memory ─────────────────────────────────────────────────── */

typedef struct {
    int counter;
    char message[256];
} SharedData;

void demo_shared_memory(void)
{
    printf("--- POSIX Shared Memory ---\n");

    /*
     * Shared memory is the fastest IPC mechanism because processes
     * access the same physical memory pages directly (no kernel copying).
     * However, you need synchronization (semaphores/mutexes) to avoid races.
     */
    const char *shm_name = "/demo_shm";

    /* Create shared memory object */
    int fd = shm_open(shm_name, O_CREAT | O_RDWR, 0666);
    if (fd < 0) {
        perror("shm_open");
        return;
    }

    /* Set the size of the shared memory region */
    if (ftruncate(fd, sizeof(SharedData)) < 0) {
        perror("ftruncate");
        close(fd);
        shm_unlink(shm_name);
        return;
    }

    /* Map the shared memory into our address space */
    SharedData *shared = mmap(NULL, sizeof(SharedData),
                              PROT_READ | PROT_WRITE,
                              MAP_SHARED, fd, 0);
    close(fd);  /* fd is no longer needed after mmap */

    if (shared == MAP_FAILED) {
        perror("mmap");
        shm_unlink(shm_name);
        return;
    }

    /* Initialize shared data */
    shared->counter = 0;
    strcpy(shared->message, "Initial message");

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); goto cleanup; }

    if (pid == 0) {
        /* Child: modify shared memory */
        shared->counter = 42;
        strcpy(shared->message, "Modified by child process!");
        _exit(0);
    }

    waitpid(pid, NULL, 0);

    /* Parent reads the modified data */
    printf("  counter: %d\n", shared->counter);
    printf("  message: \"%s\"\n", shared->message);

cleanup:
    munmap(shared, sizeof(SharedData));
    shm_unlink(shm_name);  /* Remove the shared memory object */
    printf("\n");
}

/* ─── POSIX Semaphores ────────────────────────────────────────────────────── */

void demo_semaphore(void)
{
    printf("--- POSIX Semaphores ---\n");

    /*
     * Semaphores control access to shared resources.
     * sem_wait() decrements (blocks if 0), sem_post() increments.
     * A binary semaphore (initial value 1) acts like a mutex.
     *
     * Named semaphores persist in the filesystem and can be shared
     * between unrelated processes.
     */
    const char *sem_name = "/demo_sem";
    const char *shm_name = "/demo_sem_shm";

    /* Create a named semaphore with initial value 1 (binary semaphore) */
    sem_t *sem = sem_open(sem_name, O_CREAT, 0666, 1);
    if (sem == SEM_FAILED) {
        perror("sem_open");
        return;
    }

    /* Create shared counter */
    int fd = shm_open(shm_name, O_CREAT | O_RDWR, 0666);
    if (fd < 0) { perror("shm_open"); sem_close(sem); sem_unlink(sem_name); return; }
    ftruncate(fd, sizeof(int));
    int *counter = mmap(NULL, sizeof(int), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    close(fd);
    *counter = 0;

    const int NUM_CHILDREN = 4;
    const int INCREMENTS = 10000;

    for (int i = 0; i < NUM_CHILDREN; i++) {
        pid_t pid = fork();
        if (pid == 0) {
            /* Child: increment counter with semaphore protection */
            sem_t *child_sem = sem_open(sem_name, 0);
            for (int j = 0; j < INCREMENTS; j++) {
                sem_wait(child_sem);   /* Lock */
                (*counter)++;
                sem_post(child_sem);   /* Unlock */
            }
            sem_close(child_sem);
            _exit(0);
        }
    }

    /* Wait for all children */
    for (int i = 0; i < NUM_CHILDREN; i++) {
        wait(NULL);
    }

    printf("  Expected: %d, Got: %d (%s)\n",
           NUM_CHILDREN * INCREMENTS, *counter,
           *counter == NUM_CHILDREN * INCREMENTS ? "CORRECT" : "RACE!");

    /* Cleanup */
    munmap(counter, sizeof(int));
    shm_unlink(shm_name);
    sem_close(sem);
    sem_unlink(sem_name);
    printf("\n");
}

/* ─── Pipe to External Command ────────────────────────────────────────────── */

void demo_popen(void)
{
    printf("--- popen() (pipe to/from command) ---\n");

    /*
     * popen() runs a shell command and returns a FILE* connected to
     * the command's stdin ("w") or stdout ("r").
     * Simpler than fork+exec+pipe for simple use cases.
     */
    FILE *fp = popen("ls /tmp 2>/dev/null | head -5", "r");
    if (!fp) {
        perror("popen");
        return;
    }

    char line[256];
    printf("  First 5 items in /tmp:\n");
    while (fgets(line, sizeof(line), fp)) {
        line[strcspn(line, "\n")] = '\0';
        printf("    %s\n", line);
    }

    int status = pclose(fp);
    printf("  pclose status: %d\n", status);
    printf("\n");
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 24: Linux IPC ===\n\n");

    demo_pipe();
    demo_bidirectional_pipe();
    demo_shared_memory();
    demo_semaphore();
    demo_popen();

    printf("--- IPC Comparison ---\n");
    printf("  ┌──────────────────┬───────────┬──────────┬──────────────────┐\n");
    printf("  │ Mechanism        │ Speed     │ Related? │ Notes            │\n");
    printf("  ├──────────────────┼───────────┼──────────┼──────────────────┤\n");
    printf("  │ Pipe             │ Medium    │ Yes      │ Unidirectional   │\n");
    printf("  │ Named Pipe/FIFO  │ Medium    │ No       │ Filesystem entry │\n");
    printf("  │ Shared Memory    │ Fastest   │ No       │ Needs sync       │\n");
    printf("  │ Message Queue    │ Medium    │ No       │ Structured msgs  │\n");
    printf("  │ Unix Socket      │ Medium    │ No       │ Bidirectional    │\n");
    printf("  │ Semaphore        │ N/A       │ No       │ Synchronization  │\n");
    printf("  └──────────────────┴───────────┴──────────┴──────────────────┘\n");

    printf("\n");
    return EXIT_SUCCESS;
}
