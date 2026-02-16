/*
 * 21_linux_processes.c - Linux Process Management
 *
 * Topics covered:
 *   - fork(): creating child processes
 *   - exec() family: replacing process image
 *   - wait() / waitpid(): reaping child processes
 *   - Process IDs (getpid, getppid)
 *   - Zombie and orphan processes
 *   - exit() vs _exit()
 *   - Environment variables
 *
 * Compile: gcc -Wall -Wextra -o 21_linux_processes 21_linux_processes.c
 * Platform: Linux / POSIX
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>      /* fork, exec, getpid, getppid, _exit */
#include <sys/types.h>   /* pid_t */
#include <sys/wait.h>    /* wait, waitpid, WIFEXITED, WEXITSTATUS */
#include <errno.h>

void demo_fork(void);
void demo_exec(void);
void demo_wait_status(void);
void demo_multiple_children(void);
void demo_environment(void);

int main(void)
{
    printf("=== 21: Linux Processes ===\n\n");
    printf("Parent PID: %d\n\n", getpid());

    demo_fork();
    demo_exec();
    demo_wait_status();
    demo_multiple_children();
    demo_environment();

    printf("\n");
    return EXIT_SUCCESS;
}

/* ─── fork() ──────────────────────────────────────────────────────────────── */

void demo_fork(void)
{
    printf("--- fork() ---\n");

    /*
     * fork() creates a new process by duplicating the calling process.
     * Returns:
     *   - In parent: child's PID (positive)
     *   - In child:  0
     *   - On error:  -1
     *
     * After fork(), both processes execute the same code from the same point.
     * They have separate copies of all variables (copy-on-write optimization).
     */
    pid_t pid = fork();

    if (pid < 0) {
        perror("fork");
        return;
    }

    if (pid == 0) {
        /* ── Child process ── */
        printf("  [Child]  PID=%d, Parent PID=%d\n", getpid(), getppid());
        printf("  [Child]  I am the child process\n");
        _exit(0);  /* Use _exit() in child after fork to avoid flushing parent's buffers */
    } else {
        /* ── Parent process ── */
        printf("  [Parent] PID=%d, Child PID=%d\n", getpid(), pid);

        /* Wait for the child to finish to prevent zombie */
        int status;
        waitpid(pid, &status, 0);

        if (WIFEXITED(status)) {
            printf("  [Parent] Child exited with status %d\n", WEXITSTATUS(status));
        }
    }
    printf("\n");
}

/* ─── exec() family ──────────────────────────────────────────────────────── */

void demo_exec(void)
{
    printf("--- exec() ---\n");

    /*
     * exec() replaces the current process image with a new program.
     * The PID stays the same, but the code, data, and stack are replaced.
     *
     * exec variants:
     *   execl()  - args as list, uses PATH: no
     *   execlp() - args as list, uses PATH: yes
     *   execle() - args as list, custom environment
     *   execv()  - args as array, uses PATH: no
     *   execvp() - args as array, uses PATH: yes
     *   execve() - args as array, custom environment (the actual syscall)
     *
     * The 'l' variants take arguments as a variable argument list.
     * The 'v' variants take arguments as a NULL-terminated array.
     * The 'p' variants search PATH for the executable.
     * The 'e' variants accept a custom environment.
     */

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return; }

    if (pid == 0) {
        /* Child: replace itself with 'echo' */
        printf("  [Child]  About to exec 'echo'\n");

        /* execlp: search PATH, arguments as list, terminated by NULL */
        execlp("echo", "echo", "  [Child]  Hello from exec'd echo!", NULL);

        /* If exec returns, it failed */
        perror("execlp");
        _exit(1);
    }

    waitpid(pid, NULL, 0);

    /* execv example with array */
    pid = fork();
    if (pid < 0) { perror("fork"); return; }

    if (pid == 0) {
        char *args[] = {"ls", "-la", "/tmp", NULL};
        printf("  [Child]  About to exec 'ls -la /tmp' (first 3 lines):\n");

        /* Redirect to show we're running a real command */
        execvp("ls", args);
        perror("execvp");
        _exit(1);
    }

    waitpid(pid, NULL, 0);
    printf("\n");
}

/* ─── Wait and Exit Status ────────────────────────────────────────────────── */

void demo_wait_status(void)
{
    printf("--- Wait Status ---\n");

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return; }

    if (pid == 0) {
        /* Child exits with code 42 */
        _exit(42);
    }

    int status;
    waitpid(pid, &status, 0);

    /*
     * Status inspection macros:
     *   WIFEXITED(s)    - true if child exited normally
     *   WEXITSTATUS(s)  - exit code (only valid if WIFEXITED)
     *   WIFSIGNALED(s)  - true if child was killed by a signal
     *   WTERMSIG(s)     - signal number (only valid if WIFSIGNALED)
     *   WIFSTOPPED(s)   - true if child is stopped
     *   WSTOPSIG(s)     - stop signal number
     */
    if (WIFEXITED(status)) {
        printf("  Child exited normally with code %d\n", WEXITSTATUS(status));
    } else if (WIFSIGNALED(status)) {
        printf("  Child killed by signal %d\n", WTERMSIG(status));
    }

    printf("\n");
}

/* ─── Multiple Children ───────────────────────────────────────────────────── */

void demo_multiple_children(void)
{
    printf("--- Multiple Children ---\n");

    const int NUM_CHILDREN = 3;
    pid_t pids[3];

    for (int i = 0; i < NUM_CHILDREN; i++) {
        pids[i] = fork();
        if (pids[i] < 0) {
            perror("fork");
            return;
        }
        if (pids[i] == 0) {
            /* Child: do some "work" then exit */
            printf("  [Child %d] PID=%d starting\n", i, getpid());
            usleep((3 - i) * 100000);  /* Stagger completion times */
            printf("  [Child %d] PID=%d done\n", i, getpid());
            _exit(i);
        }
    }

    /* Parent: wait for all children */
    for (int i = 0; i < NUM_CHILDREN; i++) {
        int status;
        pid_t finished = waitpid(pids[i], &status, 0);
        if (WIFEXITED(status)) {
            printf("  [Parent] Child PID=%d exited with code %d\n",
                   finished, WEXITSTATUS(status));
        }
    }

    /* Alternative: wait for any child with wait() or waitpid(-1, ...) */
    printf("\n");
}

/* ─── Environment Variables ───────────────────────────────────────────────── */

void demo_environment(void)
{
    printf("--- Environment Variables ---\n");

    /* getenv: read an environment variable */
    const char *home = getenv("HOME");
    const char *path = getenv("PATH");
    const char *user = getenv("USER");

    printf("  HOME = %s\n", home ? home : "(not set)");
    printf("  USER = %s\n", user ? user : "(not set)");
    printf("  PATH = %.60s...\n", path ? path : "(not set)");

    /* setenv: set an environment variable (affects this process and children) */
    setenv("MY_CUSTOM_VAR", "hello_from_c", 1);  /* 1 = overwrite if exists */
    printf("  MY_CUSTOM_VAR = %s\n", getenv("MY_CUSTOM_VAR"));

    /* unsetenv: remove an environment variable */
    unsetenv("MY_CUSTOM_VAR");
    printf("  After unsetenv: MY_CUSTOM_VAR = %s\n",
           getenv("MY_CUSTOM_VAR") ? getenv("MY_CUSTOM_VAR") : "(not set)");

    /* Environment is inherited by child processes */
    setenv("CHILD_MSG", "inherited!", 1);
    pid_t pid = fork();
    if (pid == 0) {
        printf("  [Child] CHILD_MSG = %s\n", getenv("CHILD_MSG"));
        _exit(0);
    }
    waitpid(pid, NULL, 0);
    unsetenv("CHILD_MSG");
}
