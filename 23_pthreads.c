/*
 * 23_pthreads.c - POSIX Threads (pthreads)
 *
 * Topics covered:
 *   - Thread creation and joining
 *   - Mutexes for mutual exclusion
 *   - Condition variables for synchronization
 *   - Thread-local storage
 *   - Read-write locks
 *   - Barriers
 *   - Detached threads
 *   - Common threading pitfalls (race conditions, deadlocks)
 *
 * Compile: gcc -Wall -Wextra -pthread -o 23_pthreads 23_pthreads.c
 * Platform: Linux / POSIX
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <stdbool.h>

/* ─── Basic Thread Creation ───────────────────────────────────────────────── */

/* Thread function signature: void *func(void *arg) */
void *thread_hello(void *arg)
{
    int id = *(int *)arg;
    printf("  [Thread %d] Hello from thread! (tid=%lu)\n",
           id, (unsigned long)pthread_self());
    /* Return value can be retrieved by pthread_join */
    int *result = malloc(sizeof(int));
    *result = id * 100;
    return result;
}

void demo_basic_threads(void)
{
    printf("--- Basic Thread Creation ---\n");

    const int NUM_THREADS = 4;
    pthread_t threads[NUM_THREADS];
    int ids[NUM_THREADS];

    /* Create threads */
    for (int i = 0; i < NUM_THREADS; i++) {
        ids[i] = i;
        int rc = pthread_create(&threads[i], NULL, thread_hello, &ids[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create failed: %s\n", strerror(rc));
            return;
        }
    }

    /* Join threads (wait for completion and get return values) */
    for (int i = 0; i < NUM_THREADS; i++) {
        void *retval;
        pthread_join(threads[i], &retval);
        printf("  [Main] Thread %d returned %d\n", i, *(int *)retval);
        free(retval);
    }
    printf("\n");
}

/* ─── Mutex (Mutual Exclusion) ────────────────────────────────────────────── */

/*
 * Without a mutex, concurrent access to shared data causes race conditions.
 * A mutex ensures only one thread accesses the critical section at a time.
 */

static int shared_counter = 0;
static pthread_mutex_t counter_mutex = PTHREAD_MUTEX_INITIALIZER;

void *thread_increment(void *arg)
{
    int iterations = *(int *)arg;
    for (int i = 0; i < iterations; i++) {
        pthread_mutex_lock(&counter_mutex);
        shared_counter++;  /* Critical section: only one thread at a time */
        pthread_mutex_unlock(&counter_mutex);
    }
    return NULL;
}

void demo_mutex(void)
{
    printf("--- Mutex ---\n");

    const int NUM_THREADS = 4;
    const int ITERATIONS = 100000;
    pthread_t threads[NUM_THREADS];
    int iter = ITERATIONS;

    shared_counter = 0;

    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, thread_increment, &iter);
    }
    for (int i = 0; i < NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
    }

    printf("  Expected: %d, Got: %d (%s)\n",
           NUM_THREADS * ITERATIONS, shared_counter,
           shared_counter == NUM_THREADS * ITERATIONS ? "CORRECT" : "RACE CONDITION!");
    printf("\n");
}

/* ─── Condition Variables ─────────────────────────────────────────────────── */

/*
 * Condition variables allow threads to wait for a condition to become true.
 * Always used together with a mutex.
 *
 * Pattern:
 *   Lock mutex -> check condition -> if false: wait (releases mutex) ->
 *   when signaled: re-acquire mutex -> re-check condition -> proceed
 */

#define QUEUE_SIZE 5

typedef struct {
    int buffer[QUEUE_SIZE];
    int count;
    int in;   /* Write index */
    int out;  /* Read index */
    pthread_mutex_t mutex;
    pthread_cond_t not_full;
    pthread_cond_t not_empty;
} BoundedQueue;

void bq_init(BoundedQueue *q)
{
    q->count = q->in = q->out = 0;
    pthread_mutex_init(&q->mutex, NULL);
    pthread_cond_init(&q->not_full, NULL);
    pthread_cond_init(&q->not_empty, NULL);
}

void bq_put(BoundedQueue *q, int item)
{
    pthread_mutex_lock(&q->mutex);

    /* Wait while queue is full (spurious wakeups require a while loop) */
    while (q->count == QUEUE_SIZE) {
        pthread_cond_wait(&q->not_full, &q->mutex);
    }

    q->buffer[q->in] = item;
    q->in = (q->in + 1) % QUEUE_SIZE;
    q->count++;

    pthread_cond_signal(&q->not_empty);  /* Wake one waiting consumer */
    pthread_mutex_unlock(&q->mutex);
}

int bq_get(BoundedQueue *q)
{
    pthread_mutex_lock(&q->mutex);

    while (q->count == 0) {
        pthread_cond_wait(&q->not_empty, &q->mutex);
    }

    int item = q->buffer[q->out];
    q->out = (q->out + 1) % QUEUE_SIZE;
    q->count--;

    pthread_cond_signal(&q->not_full);  /* Wake one waiting producer */
    pthread_mutex_unlock(&q->mutex);
    return item;
}

void bq_destroy(BoundedQueue *q)
{
    pthread_mutex_destroy(&q->mutex);
    pthread_cond_destroy(&q->not_full);
    pthread_cond_destroy(&q->not_empty);
}

static BoundedQueue queue;

void *producer(void *arg)
{
    int id = *(int *)arg;
    for (int i = 0; i < 5; i++) {
        int item = id * 100 + i;
        bq_put(&queue, item);
        printf("  [Producer %d] put %d\n", id, item);
    }
    return NULL;
}

void *consumer(void *arg)
{
    int id = *(int *)arg;
    for (int i = 0; i < 5; i++) {
        int item = bq_get(&queue);
        printf("  [Consumer %d] got %d\n", id, item);
    }
    return NULL;
}

void demo_condvar(void)
{
    printf("--- Condition Variables (Producer-Consumer) ---\n");

    bq_init(&queue);

    pthread_t prod[2], cons[2];
    int ids[] = {0, 1};

    /* 2 producers, each producing 5 items = 10 total
     * 2 consumers, each consuming 5 items = 10 total */
    for (int i = 0; i < 2; i++) {
        pthread_create(&prod[i], NULL, producer, &ids[i]);
        pthread_create(&cons[i], NULL, consumer, &ids[i]);
    }

    for (int i = 0; i < 2; i++) {
        pthread_join(prod[i], NULL);
        pthread_join(cons[i], NULL);
    }

    bq_destroy(&queue);
    printf("\n");
}

/* ─── Read-Write Lock ─────────────────────────────────────────────────────── */

/*
 * rwlock allows multiple concurrent readers OR one exclusive writer.
 * Better than a mutex when reads greatly outnumber writes.
 */

static int shared_data = 0;
static pthread_rwlock_t rwlock = PTHREAD_RWLOCK_INITIALIZER;

void *reader_thread(void *arg)
{
    int id = *(int *)arg;
    for (int i = 0; i < 3; i++) {
        pthread_rwlock_rdlock(&rwlock);
        printf("  [Reader %d] read value: %d\n", id, shared_data);
        pthread_rwlock_unlock(&rwlock);
        usleep(10000);
    }
    return NULL;
}

void *writer_thread(void *arg)
{
    int id = *(int *)arg;
    for (int i = 0; i < 3; i++) {
        pthread_rwlock_wrlock(&rwlock);
        shared_data += 10;
        printf("  [Writer %d] wrote value: %d\n", id, shared_data);
        pthread_rwlock_unlock(&rwlock);
        usleep(20000);
    }
    return NULL;
}

void demo_rwlock(void)
{
    printf("--- Read-Write Lock ---\n");

    shared_data = 0;
    pthread_t readers[3], writers[1];
    int rids[] = {0, 1, 2};
    int wids[] = {0};

    pthread_create(&writers[0], NULL, writer_thread, &wids[0]);
    for (int i = 0; i < 3; i++) {
        pthread_create(&readers[i], NULL, reader_thread, &rids[i]);
    }

    for (int i = 0; i < 3; i++) pthread_join(readers[i], NULL);
    pthread_join(writers[0], NULL);

    printf("\n");
}

/* ─── Thread-Local Storage ────────────────────────────────────────────────── */

static __thread int tls_value = 0;  /* Each thread gets its own copy */

void *tls_thread(void *arg)
{
    int id = *(int *)arg;
    tls_value = id * 10;
    usleep(10000);  /* Let other threads run */
    printf("  [Thread %d] tls_value = %d (thread-local, not shared)\n",
           id, tls_value);
    return NULL;
}

void demo_tls(void)
{
    printf("--- Thread-Local Storage ---\n");

    pthread_t threads[3];
    int ids[] = {1, 2, 3};

    for (int i = 0; i < 3; i++) {
        pthread_create(&threads[i], NULL, tls_thread, &ids[i]);
    }
    for (int i = 0; i < 3; i++) {
        pthread_join(threads[i], NULL);
    }
    printf("\n");
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 23: POSIX Threads ===\n\n");

    demo_basic_threads();
    demo_mutex();
    demo_condvar();
    demo_rwlock();
    demo_tls();

    printf("--- Threading Best Practices ---\n");
    printf("  1. Always protect shared data with a mutex or rwlock\n");
    printf("  2. Keep critical sections as short as possible\n");
    printf("  3. Always lock mutexes in the same order to prevent deadlocks\n");
    printf("  4. Use condition variables (not busy-waiting) for synchronization\n");
    printf("  5. Check return values of all pthread functions\n");
    printf("  6. Use thread-local storage for per-thread data\n");
    printf("  7. Join or detach every thread to avoid resource leaks\n");

    printf("\n");
    return EXIT_SUCCESS;
}
