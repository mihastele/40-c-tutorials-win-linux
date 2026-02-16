/*
 * 32_win_threads.c - Windows Threading
 *
 * Topics covered:
 *   - CreateThread / WaitForSingleObject / WaitForMultipleObjects
 *   - Critical sections (lightweight mutex)
 *   - Events (manual-reset and auto-reset)
 *   - Slim Reader/Writer locks (SRWLock)
 *   - Interlocked operations (atomic operations)
 *   - Thread-local storage (TlsAlloc/TlsGetValue/TlsSetValue)
 *
 * Compile (MSVC):  cl /W4 32_win_threads.c
 * Compile (MinGW): gcc -Wall -o 32_win_threads 32_win_threads.c
 * Platform: Windows only
 */

#ifdef _WIN32

#include <windows.h>
#include <stdio.h>

/* ─── Basic Thread Creation ───────────────────────────────────────────────── */

/*
 * Windows thread function signature:
 *   DWORD WINAPI ThreadFunc(LPVOID lpParameter);
 *
 * Returns a DWORD exit code. WINAPI = __stdcall calling convention.
 */
DWORD WINAPI hello_thread(LPVOID param)
{
    int id = *(int *)param;
    printf("  [Thread %d] Hello! (TID=%lu)\n", id, GetCurrentThreadId());
    Sleep(100);  /* Sleep for 100 milliseconds */
    return id * 10;  /* Thread exit code */
}

void demo_basic_threads(void)
{
    printf("--- CreateThread ---\n");

    #define NUM_THREADS 4
    HANDLE threads[NUM_THREADS];
    int ids[NUM_THREADS];

    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i;
        /*
         * CreateThread(security, stack_size, function, parameter, flags, thread_id)
         *   security   = NULL (default security)
         *   stack_size = 0 (default stack size)
         *   function   = thread entry point
         *   parameter  = argument passed to the thread function
         *   flags      = 0 (start immediately) or CREATE_SUSPENDED
         *   thread_id  = receives the thread ID (can be NULL)
         */
        threads[i] = CreateThread(NULL, 0, hello_thread, &ids[i], 0, NULL);
        if (!threads[i]) {
            printf("  CreateThread failed: %lu\n", GetLastError());
        }
    }

    /*
     * WaitForMultipleObjects waits for all (or any) threads to finish.
     * TRUE = wait for ALL objects. INFINITE = no timeout.
     */
    WaitForMultipleObjects(NUM_THREADS, threads, TRUE, INFINITE);

    /* Get thread exit codes */
    for (int i = 0; i < NUM_THREADS; i++) {
        DWORD exit_code;
        GetExitCodeThread(threads[i], &exit_code);
        printf("  Thread %d exit code: %lu\n", i, exit_code);
        CloseHandle(threads[i]);  /* Always close handles when done */
    }
    printf("\n");
}

/* ─── Critical Section (Lightweight Mutex) ────────────────────────────────── */

/*
 * CRITICAL_SECTION is Windows' lightweight mutex for same-process synchronization.
 * Faster than a Mutex kernel object because it avoids kernel transitions
 * when there's no contention (uses a spin count first).
 */
static CRITICAL_SECTION cs;
static int shared_counter = 0;

DWORD WINAPI increment_thread(LPVOID param)
{
    int iterations = *(int *)param;
    for (int i = 0; i < iterations; i++) {
        EnterCriticalSection(&cs);
        shared_counter++;
        LeaveCriticalSection(&cs);
    }
    return 0;
}

void demo_critical_section(void)
{
    printf("--- Critical Section ---\n");

    InitializeCriticalSection(&cs);
    shared_counter = 0;

    int iterations = 100000;
    HANDLE threads[4];
    for (int i = 0; i < 4; i++) {
        threads[i] = CreateThread(NULL, 0, increment_thread, &iterations, 0, NULL);
    }

    WaitForMultipleObjects(4, threads, TRUE, INFINITE);
    for (int i = 0; i < 4; i++) CloseHandle(threads[i]);

    printf("  Expected: %d, Got: %d (%s)\n",
           4 * iterations, shared_counter,
           shared_counter == 4 * iterations ? "CORRECT" : "RACE!");

    DeleteCriticalSection(&cs);
    printf("\n");
}

/* ─── Events ──────────────────────────────────────────────────────────────── */

/*
 * Events are synchronization objects that can be in signaled or non-signaled state.
 *   Manual-reset: stays signaled until explicitly reset (wakes ALL waiters)
 *   Auto-reset:   automatically resets after one waiter is released
 */
static HANDLE work_ready_event;
static HANDLE work_done_event;

DWORD WINAPI worker_thread(LPVOID param)
{
    (void)param;
    printf("  [Worker] Waiting for work...\n");

    /* Block until the event is signaled */
    WaitForSingleObject(work_ready_event, INFINITE);

    printf("  [Worker] Doing work...\n");
    Sleep(200);
    printf("  [Worker] Work complete!\n");

    /* Signal that work is done */
    SetEvent(work_done_event);
    return 0;
}

void demo_events(void)
{
    printf("--- Events ---\n");

    /* CreateEvent(security, manual_reset, initial_state, name) */
    work_ready_event = CreateEvent(NULL, FALSE, FALSE, NULL);  /* Auto-reset */
    work_done_event = CreateEvent(NULL, FALSE, FALSE, NULL);

    HANDLE thread = CreateThread(NULL, 0, worker_thread, NULL, 0, NULL);

    Sleep(100);  /* Let worker start and begin waiting */

    printf("  [Main] Signaling work_ready...\n");
    SetEvent(work_ready_event);  /* Wake the worker */

    /* Wait for worker to finish */
    WaitForSingleObject(work_done_event, INFINITE);
    printf("  [Main] Worker reported done.\n");

    WaitForSingleObject(thread, INFINITE);
    CloseHandle(thread);
    CloseHandle(work_ready_event);
    CloseHandle(work_done_event);
    printf("\n");
}

/* ─── Interlocked Operations (Atomic) ─────────────────────────────────────── */

static volatile LONG atomic_counter = 0;

DWORD WINAPI atomic_increment_thread(LPVOID param)
{
    int iterations = *(int *)param;
    for (int i = 0; i < iterations; i++) {
        /*
         * InterlockedIncrement performs an atomic increment.
         * No mutex needed - the CPU guarantees atomicity.
         * Other interlocked functions:
         *   InterlockedDecrement, InterlockedExchange,
         *   InterlockedCompareExchange, InterlockedAdd
         */
        InterlockedIncrement(&atomic_counter);
    }
    return 0;
}

void demo_interlocked(void)
{
    printf("--- Interlocked Operations ---\n");

    atomic_counter = 0;
    int iterations = 100000;
    HANDLE threads[4];

    for (int i = 0; i < 4; i++) {
        threads[i] = CreateThread(NULL, 0, atomic_increment_thread, &iterations, 0, NULL);
    }

    WaitForMultipleObjects(4, threads, TRUE, INFINITE);
    for (int i = 0; i < 4; i++) CloseHandle(threads[i]);

    printf("  Expected: %d, Got: %ld (atomic, no mutex needed)\n",
           4 * iterations, atomic_counter);
    printf("\n");
}

int main(void)
{
    printf("=== 32: Windows Threading ===\n\n");

    demo_basic_threads();
    demo_critical_section();
    demo_events();
    demo_interlocked();

    printf("--- Windows Synchronization Summary ---\n");
    printf("  CriticalSection: Fast same-process mutex (user-mode first)\n");
    printf("  Mutex:           Cross-process mutex (kernel object)\n");
    printf("  Event:           Signal/wait mechanism (manual or auto reset)\n");
    printf("  Semaphore:       Counting semaphore (limit concurrent access)\n");
    printf("  SRWLock:         Slim reader/writer lock (Vista+)\n");
    printf("  Interlocked*:    Lock-free atomic operations\n");

    printf("\n");
    return 0;
}

#else

#include <stdio.h>
int main(void)
{
    printf("=== 32: Windows Threading ===\n\n");
    printf("This file is a Windows threading reference.\n");
    printf("Compile on Windows with MSVC or MinGW.\n\n");
    printf("Key concepts:\n");
    printf("  CreateThread():          Create a new thread\n");
    printf("  WaitForSingleObject():   Wait for a thread/event/mutex\n");
    printf("  WaitForMultipleObjects(): Wait for multiple objects\n");
    printf("  CRITICAL_SECTION:        Lightweight mutex (same-process)\n");
    printf("  CreateEvent():           Signaling mechanism between threads\n");
    printf("  InterlockedIncrement():  Atomic operations (no lock needed)\n");
    printf("\n");
    return 0;
}

#endif
