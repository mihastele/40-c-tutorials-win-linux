/*
 * 22_linux_signals.c - Linux Signal Handling
 *
 * Topics covered:
 *   - What signals are and common signal types
 *   - signal() vs sigaction() (prefer sigaction)
 *   - Signal masks and blocking
 *   - Async-signal-safe functions
 *   - Sending signals with kill() and raise()
 *   - Handling SIGCHLD for child process cleanup
 *   - Using volatile sig_atomic_t for signal flags
 *
 * Compile: gcc -Wall -Wextra -o 22_linux_signals 22_linux_signals.c
 * Platform: Linux / POSIX
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <errno.h>

/*
 * Signal-safe flag: volatile sig_atomic_t is the ONLY type guaranteed
 * to be safely readable/writable from a signal handler.
 */
static volatile sig_atomic_t got_sigint = 0;
static volatile sig_atomic_t got_sigchld = 0;
static volatile sig_atomic_t alarm_fired = 0;

/* ─── Signal Handlers ─────────────────────────────────────────────────────── */

/*
 * Signal handlers must be async-signal-safe. This means they can only call
 * a limited set of functions (write, _exit, signal, etc.).
 * printf is NOT async-signal-safe (but we use it here for demonstration).
 *
 * Safe pattern: set a flag in the handler, check it in the main loop.
 */

void sigint_handler(int signo)
{
    (void)signo;
    got_sigint = 1;
    /* In production, only set a flag here. Don't call printf. */
    const char msg[] = "  [Handler] Caught SIGINT (Ctrl+C)\n";
    write(STDOUT_FILENO, msg, sizeof(msg) - 1);  /* write() is async-signal-safe */
}

void sigchld_handler(int signo)
{
    (void)signo;
    got_sigchld = 1;
    /* Reap all finished children to prevent zombies */
    while (waitpid(-1, NULL, WNOHANG) > 0) {
        /* Keep reaping */
    }
}

void sigalrm_handler(int signo)
{
    (void)signo;
    alarm_fired = 1;
}

/* ─── Demonstrations ──────────────────────────────────────────────────────── */

void demo_signal_basics(void)
{
    printf("--- Signal Basics ---\n");

    /*
     * Common signals:
     *   SIGINT   (2)  - Interrupt (Ctrl+C)
     *   SIGTERM  (15) - Termination request
     *   SIGKILL  (9)  - Kill (cannot be caught or ignored)
     *   SIGSTOP  (19) - Stop (cannot be caught or ignored)
     *   SIGSEGV  (11) - Segmentation fault
     *   SIGALRM  (14) - Alarm timer expired
     *   SIGCHLD  (17) - Child process status changed
     *   SIGUSR1  (10) - User-defined signal 1
     *   SIGUSR2  (12) - User-defined signal 2
     *   SIGPIPE  (13) - Broken pipe
     *   SIGHUP   (1)  - Hangup (terminal closed)
     */

    printf("  SIGINT=%d, SIGTERM=%d, SIGKILL=%d, SIGSEGV=%d\n",
           SIGINT, SIGTERM, SIGKILL, SIGSEGV);
    printf("  SIGALRM=%d, SIGCHLD=%d, SIGUSR1=%d, SIGUSR2=%d\n",
           SIGALRM, SIGCHLD, SIGUSR1, SIGUSR2);
    printf("\n");
}

void demo_sigaction(void)
{
    printf("--- sigaction() ---\n");

    /*
     * sigaction() is preferred over signal() because:
     *   1. Behavior is well-defined and portable
     *   2. Can block other signals during handler execution
     *   3. Can get information about the signal (siginfo_t)
     *   4. Handler stays installed (signal() may reset to default on some systems)
     */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));

    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);       /* Don't block additional signals during handler */
    sa.sa_flags = 0;                /* No special flags */
    /* sa.sa_flags = SA_RESTART;    // Restart interrupted system calls automatically */

    if (sigaction(SIGINT, &sa, NULL) < 0) {
        perror("sigaction");
        return;
    }

    printf("  SIGINT handler installed via sigaction()\n");
    printf("  Sending SIGINT to self...\n");
    raise(SIGINT);  /* Send signal to self */

    /* Check the flag */
    if (got_sigint) {
        printf("  got_sigint flag is set\n");
        got_sigint = 0;
    }

    /* Restore default handler */
    sa.sa_handler = SIG_DFL;
    sigaction(SIGINT, &sa, NULL);
    printf("  Restored default SIGINT handler\n\n");
}

void demo_alarm(void)
{
    printf("--- alarm() / SIGALRM ---\n");

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigalrm_handler;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGALRM, &sa, NULL);

    /*
     * alarm(seconds) schedules a SIGALRM to be delivered after 'seconds'.
     * Only one alarm can be pending at a time.
     * alarm(0) cancels any pending alarm.
     */
    alarm_fired = 0;
    alarm(1);  /* Fire SIGALRM in 1 second */
    printf("  Alarm set for 1 second. Waiting...\n");

    /* Busy-wait for the alarm (in practice, use pause() or sigsuspend()) */
    while (!alarm_fired) {
        usleep(10000);  /* 10ms */
    }
    printf("  Alarm fired!\n\n");
}

void demo_signal_mask(void)
{
    printf("--- Signal Masking ---\n");

    /*
     * Signal masks let you temporarily block signals from being delivered.
     * Blocked signals are held pending and delivered when unblocked.
     * SIGKILL and SIGSTOP cannot be blocked.
     */
    sigset_t block_set, old_set;

    /* Create a set containing SIGINT */
    sigemptyset(&block_set);
    sigaddset(&block_set, SIGINT);

    /* Block SIGINT */
    sigprocmask(SIG_BLOCK, &block_set, &old_set);
    printf("  SIGINT is now blocked\n");

    /* Send SIGINT - it will be held pending */
    printf("  Sending SIGINT (will be held pending)...\n");
    raise(SIGINT);
    printf("  SIGINT sent but not delivered (blocked)\n");

    /* Install handler before unblocking */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    got_sigint = 0;

    /* Unblock SIGINT - pending signal will be delivered now */
    printf("  Unblocking SIGINT...\n");
    sigprocmask(SIG_SETMASK, &old_set, NULL);

    if (got_sigint) {
        printf("  Pending SIGINT was delivered after unblock\n");
        got_sigint = 0;
    }

    /* Restore default handler */
    sa.sa_handler = SIG_DFL;
    sigaction(SIGINT, &sa, NULL);
    printf("\n");
}

void demo_sigchld(void)
{
    printf("--- SIGCHLD Handling ---\n");

    /*
     * SIGCHLD is sent to the parent when a child process exits.
     * Installing a handler that calls waitpid() prevents zombie processes.
     */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigchld_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    /* SA_RESTART: restart interrupted system calls
     * SA_NOCLDSTOP: don't send SIGCHLD when child stops (only on exit) */

    sigaction(SIGCHLD, &sa, NULL);

    pid_t pid = fork();
    if (pid == 0) {
        printf("  [Child] PID=%d exiting\n", getpid());
        _exit(0);
    }

    /* Give child time to exit */
    usleep(100000);

    if (got_sigchld) {
        printf("  [Parent] SIGCHLD received - child was reaped by handler\n");
        got_sigchld = 0;
    }

    /* Restore default */
    sa.sa_handler = SIG_DFL;
    sigaction(SIGCHLD, &sa, NULL);
    printf("\n");
}

void demo_kill(void)
{
    printf("--- Sending Signals with kill() ---\n");

    /*
     * kill(pid, signal) sends a signal to a process.
     *   kill(pid, 0) checks if the process exists without sending a signal.
     *   kill(0, sig) sends to all processes in the current process group.
     *   kill(-1, sig) sends to all processes the caller has permission to signal.
     */
    pid_t pid = fork();
    if (pid == 0) {
        /* Child: loop until killed */
        while (1) pause();  /* pause() suspends until a signal is received */
        _exit(0);
    }

    usleep(50000);

    /* Check if child is alive */
    if (kill(pid, 0) == 0) {
        printf("  Child PID=%d is alive\n", pid);
    }

    /* Send SIGTERM to child */
    printf("  Sending SIGTERM to child...\n");
    kill(pid, SIGTERM);

    int status;
    waitpid(pid, &status, 0);
    if (WIFSIGNALED(status)) {
        printf("  Child terminated by signal %d (%s)\n",
               WTERMSIG(status),
               strsignal(WTERMSIG(status)));
    }
    printf("\n");
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 22: Linux Signals ===\n\n");

    demo_signal_basics();
    demo_sigaction();
    demo_alarm();
    demo_signal_mask();
    demo_sigchld();
    demo_kill();

    printf("--- Best Practices ---\n");
    printf("  1. Use sigaction() instead of signal()\n");
    printf("  2. Only use async-signal-safe functions in handlers\n");
    printf("  3. Use volatile sig_atomic_t for handler-to-main communication\n");
    printf("  4. Block signals during critical sections with sigprocmask()\n");
    printf("  5. Handle SIGCHLD to prevent zombie processes\n");
    printf("  6. Consider using signalfd() for event-loop integration\n");

    printf("\n");
    return EXIT_SUCCESS;
}
