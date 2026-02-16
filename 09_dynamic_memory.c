/*
 * 09_dynamic_memory.c - Dynamic Memory Allocation
 *
 * Topics covered:
 *   - malloc, calloc, realloc, free
 *   - Dynamic arrays and resizable buffers
 *   - 2D dynamic arrays (array of pointers vs contiguous block)
 *   - Common memory bugs: leaks, double-free, use-after-free, buffer overflow
 *   - Valgrind-friendly patterns
 *
 * Compile: gcc -Wall -Wextra -o 09_dynamic_memory 09_dynamic_memory.c
 * Check for leaks: valgrind --leak-check=full ./09_dynamic_memory
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* A resizable dynamic array (vector) */
typedef struct {
    int *data;
    size_t size;      /* Number of elements currently stored */
    size_t capacity;  /* Total allocated capacity */
} IntVector;

IntVector *vec_create(size_t initial_cap);
void vec_push(IntVector *v, int value);
void vec_print(const IntVector *v);
void vec_destroy(IntVector *v);

int main(void)
{
    printf("=== 09: Dynamic Memory ===\n\n");

    /* ── malloc: allocate uninitialized memory ────────────────────────── */
    printf("--- malloc ---\n");

    /*
     * malloc(size) allocates 'size' bytes on the heap and returns a void*.
     * The memory is NOT initialized (contains garbage values).
     * Returns NULL if allocation fails.
     */
    int *arr = malloc(5 * sizeof(int));
    if (arr == NULL) {
        fprintf(stderr, "malloc failed\n");
        return EXIT_FAILURE;
    }

    /* Must initialize before reading */
    for (int i = 0; i < 5; i++) {
        arr[i] = (i + 1) * 10;
    }
    printf("  malloc'd array: ");
    for (int i = 0; i < 5; i++) printf("%d ", arr[i]);
    printf("\n");

    free(arr);      /* Release the memory back to the system */
    arr = NULL;     /* Prevent dangling pointer */

    /* ── calloc: allocate zero-initialized memory ─────────────────────── */
    printf("\n--- calloc ---\n");

    /*
     * calloc(count, size) allocates count*size bytes, all set to zero.
     * Preferred when you need zero-initialized memory.
     */
    int *zeros = calloc(5, sizeof(int));
    if (!zeros) {
        fprintf(stderr, "calloc failed\n");
        return EXIT_FAILURE;
    }

    printf("  calloc'd array (all zeros): ");
    for (int i = 0; i < 5; i++) printf("%d ", zeros[i]);
    printf("\n");

    free(zeros);
    zeros = NULL;

    /* ── realloc: resize an allocation ────────────────────────────────── */
    printf("\n--- realloc ---\n");

    /*
     * realloc(ptr, new_size) resizes the allocation.
     * - If it can grow in place, it does.
     * - Otherwise, it allocates new memory, copies data, and frees the old block.
     * - If ptr is NULL, realloc behaves like malloc.
     * - If new_size is 0, behavior is implementation-defined (don't rely on it).
     *
     * CRITICAL: Always assign realloc's result to a TEMPORARY pointer.
     * If realloc fails (returns NULL), the original pointer is still valid.
     * If you assign directly: ptr = realloc(ptr, ...) and it fails,
     * you lose the original pointer and leak memory.
     */
    int *buf = malloc(3 * sizeof(int));
    if (!buf) return EXIT_FAILURE;
    buf[0] = 1; buf[1] = 2; buf[2] = 3;

    printf("  Before realloc (3 elements): ");
    for (int i = 0; i < 3; i++) printf("%d ", buf[i]);
    printf("\n");

    /* Safe realloc pattern */
    int *tmp = realloc(buf, 6 * sizeof(int));
    if (!tmp) {
        fprintf(stderr, "realloc failed\n");
        free(buf);  /* Original memory is still valid - free it */
        return EXIT_FAILURE;
    }
    buf = tmp;  /* Only update after confirming success */

    /* New elements (indices 3-5) are uninitialized after realloc */
    buf[3] = 4; buf[4] = 5; buf[5] = 6;

    printf("  After realloc  (6 elements): ");
    for (int i = 0; i < 6; i++) printf("%d ", buf[i]);
    printf("\n");

    free(buf);
    buf = NULL;

    /* ── Dynamic String ───────────────────────────────────────────────── */
    printf("\n--- Dynamic String ---\n");

    /* strdup (POSIX) allocates and copies a string. You must free the result. */
    const char *original = "Hello, dynamic world!";
    char *copy = strdup(original);
    if (copy) {
        printf("  strdup: \"%s\"\n", copy);
        free(copy);
    }

    /* Manual equivalent of strdup */
    size_t len = strlen(original);
    char *manual_copy = malloc(len + 1);  /* +1 for null terminator */
    if (manual_copy) {
        memcpy(manual_copy, original, len + 1);
        printf("  manual copy: \"%s\"\n", manual_copy);
        free(manual_copy);
    }

    /* ── 2D Dynamic Array: Array of Pointers ──────────────────────────── */
    printf("\n--- 2D Dynamic Array (array of pointers) ---\n");

    int rows = 3, cols = 4;

    /* Allocate array of row pointers */
    int **matrix = malloc(rows * sizeof(int *));
    if (!matrix) return EXIT_FAILURE;

    /* Allocate each row separately */
    for (int r = 0; r < rows; r++) {
        matrix[r] = malloc(cols * sizeof(int));
        if (!matrix[r]) {
            /* Cleanup on failure: free already-allocated rows */
            for (int j = 0; j < r; j++) free(matrix[j]);
            free(matrix);
            return EXIT_FAILURE;
        }
        for (int c = 0; c < cols; c++) {
            matrix[r][c] = r * cols + c;
        }
    }

    printf("  Matrix:\n");
    for (int r = 0; r < rows; r++) {
        printf("    ");
        for (int c = 0; c < cols; c++) {
            printf("%3d ", matrix[r][c]);
        }
        printf("\n");
    }

    /* Free in reverse order: rows first, then the row-pointer array */
    for (int r = 0; r < rows; r++) free(matrix[r]);
    free(matrix);

    /* ── 2D Dynamic Array: Contiguous Block ───────────────────────────── */
    printf("\n--- 2D Dynamic Array (contiguous) ---\n");

    /*
     * Single allocation is more cache-friendly and easier to free.
     * Access with: data[r * cols + c]
     */
    int *flat = malloc(rows * cols * sizeof(int));
    if (!flat) return EXIT_FAILURE;

    for (int r = 0; r < rows; r++)
        for (int c = 0; c < cols; c++)
            flat[r * cols + c] = r * 10 + c;

    printf("  Flat matrix:\n");
    for (int r = 0; r < rows; r++) {
        printf("    ");
        for (int c = 0; c < cols; c++) {
            printf("%3d ", flat[r * cols + c]);
        }
        printf("\n");
    }
    free(flat);

    /* ── Resizable Vector ─────────────────────────────────────────────── */
    printf("\n--- Resizable Vector ---\n");

    IntVector *vec = vec_create(4);
    if (!vec) return EXIT_FAILURE;

    for (int i = 0; i < 20; i++) {
        vec_push(vec, i * i);
    }
    printf("  Vector (size=%zu, capacity=%zu): ", vec->size, vec->capacity);
    vec_print(vec);
    vec_destroy(vec);

    /* ── Common Memory Bugs ───────────────────────────────────────────── */
    printf("\n--- Common Memory Bugs (commented out) ---\n");

    /* 1. Memory leak: forgetting to free */
    /* int *leak = malloc(100); // never freed! */
    printf("  1. Memory leak: always free what you malloc\n");

    /* 2. Double free: freeing the same pointer twice */
    /* free(ptr); free(ptr); // undefined behavior, may crash */
    printf("  2. Double free: set pointer to NULL after free\n");

    /* 3. Use after free: accessing memory after it's been freed */
    /* free(ptr); ptr[0] = 5; // undefined behavior */
    printf("  3. Use-after-free: never access freed memory\n");

    /* 4. Buffer overflow: writing past allocated size */
    /* int *small = malloc(3 * sizeof(int)); small[5] = 99; */
    printf("  4. Buffer overflow: always respect allocation bounds\n");

    /* 5. Forgetting to check malloc's return value */
    printf("  5. Always check if malloc/calloc/realloc returned NULL\n");

    printf("\n  Use valgrind to detect these bugs:\n");
    printf("  $ valgrind --leak-check=full ./09_dynamic_memory\n");

    printf("\n");
    return EXIT_SUCCESS;
}

/* ─── IntVector Implementation ────────────────────────────────────────────── */

IntVector *vec_create(size_t initial_cap)
{
    IntVector *v = malloc(sizeof(IntVector));
    if (!v) return NULL;

    v->data = malloc(initial_cap * sizeof(int));
    if (!v->data) {
        free(v);
        return NULL;
    }

    v->size = 0;
    v->capacity = initial_cap;
    return v;
}

void vec_push(IntVector *v, int value)
{
    /* Double capacity when full (amortized O(1) insertion) */
    if (v->size >= v->capacity) {
        size_t new_cap = v->capacity * 2;
        int *tmp = realloc(v->data, new_cap * sizeof(int));
        if (!tmp) {
            fprintf(stderr, "vec_push: realloc failed\n");
            return;
        }
        v->data = tmp;
        v->capacity = new_cap;
    }
    v->data[v->size++] = value;
}

void vec_print(const IntVector *v)
{
    for (size_t i = 0; i < v->size; i++) {
        printf("%d ", v->data[i]);
    }
    printf("\n");
}

void vec_destroy(IntVector *v)
{
    if (v) {
        free(v->data);
        free(v);
    }
}
