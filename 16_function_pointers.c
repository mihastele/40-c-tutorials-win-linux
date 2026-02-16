/*
 * 16_function_pointers.c - Function Pointers and Callbacks
 *
 * Topics covered:
 *   - Function pointer syntax and usage
 *   - Callbacks (passing functions as arguments)
 *   - Dispatch tables (jump tables)
 *   - qsort and bsearch from stdlib
 *   - State machines with function pointers
 *   - typedef for cleaner function pointer syntax
 *
 * Compile: gcc -Wall -Wextra -o 16_function_pointers 16_function_pointers.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ─── Basic Function Pointer Syntax ───────────────────────────────────────── */

/* Regular functions that we'll point to */
int add(int a, int b) { return a + b; }
int sub(int a, int b) { return a - b; }
int mul(int a, int b) { return a * b; }
int divide(int a, int b) { return b != 0 ? a / b : 0; }

/* typedef makes function pointer types much more readable */
typedef int (*BinaryOp)(int, int);
typedef void (*Callback)(const char *msg);
typedef int (*Comparator)(const void *, const void *);

/* ─── Callback Pattern ────────────────────────────────────────────────────── */

/* A function that accepts a callback */
void process_items(int *arr, int n, void (*on_item)(int index, int value))
{
    for (int i = 0; i < n; i++) {
        on_item(i, arr[i]);
    }
}

void print_item(int index, int value)
{
    printf("    [%d] = %d\n", index, value);
}

void sum_callback(int index, int value)
{
    static int total = 0;
    total += value;
    (void)index;
    if (index == -1) {  /* Reset */
        printf("    Running total: %d\n", total);
        total = 0;
    }
}

/* ─── Generic transform using function pointers ──────────────────────────── */

typedef int (*Transform)(int);

int double_it(int x) { return x * 2; }
int square_it(int x) { return x * x; }
int negate_it(int x) { return -x; }

void array_map(int *arr, int n, Transform fn)
{
    for (int i = 0; i < n; i++) {
        arr[i] = fn(arr[i]);
    }
}

/* ─── Comparators for qsort/bsearch ──────────────────────────────────────── */

int cmp_int_asc(const void *a, const void *b)
{
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    /* Avoid subtraction trick (can overflow). Use comparisons instead. */
    return (ia > ib) - (ia < ib);
}

int cmp_int_desc(const void *a, const void *b)
{
    return cmp_int_asc(b, a);
}

int cmp_string(const void *a, const void *b)
{
    /* qsort passes pointers to the array elements.
     * For a char* array, each element is a char*, so we get char** */
    const char *sa = *(const char **)a;
    const char *sb = *(const char **)b;
    return strcmp(sa, sb);
}

int cmp_strlen(const void *a, const void *b)
{
    const char *sa = *(const char **)a;
    const char *sb = *(const char **)b;
    size_t la = strlen(sa), lb = strlen(sb);
    return (la > lb) - (la < lb);
}

/* ─── Dispatch Table ──────────────────────────────────────────────────────── */

typedef struct {
    const char *name;
    BinaryOp func;
} Operation;

/* A dispatch table maps names/keys to function pointers */
static const Operation operations[] = {
    {"add", add},
    {"sub", sub},
    {"mul", mul},
    {"div", divide},
};
static const int num_operations = sizeof(operations) / sizeof(operations[0]);

BinaryOp find_operation(const char *name)
{
    for (int i = 0; i < num_operations; i++) {
        if (strcmp(operations[i].name, name) == 0) {
            return operations[i].func;
        }
    }
    return NULL;
}

/* ─── Simple State Machine ────────────────────────────────────────────────── */

typedef enum { STATE_IDLE, STATE_RUNNING, STATE_DONE, STATE_COUNT } State;
typedef State (*StateHandler)(void);

State handle_idle(void)
{
    printf("    State: IDLE -> starting...\n");
    return STATE_RUNNING;
}

State handle_running(void)
{
    static int ticks = 0;
    ticks++;
    printf("    State: RUNNING (tick %d)\n", ticks);
    return (ticks >= 3) ? STATE_DONE : STATE_RUNNING;
}

State handle_done(void)
{
    printf("    State: DONE\n");
    return STATE_DONE;
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 16: Function Pointers ===\n\n");

    /* ── Basic function pointer usage ─────────────────────────────────── */
    printf("--- Basic Function Pointers ---\n");

    /* Declare a function pointer variable */
    int (*fp)(int, int) = add;  /* & is optional: add and &add are equivalent */

    printf("  fp = add: fp(3, 4) = %d\n", fp(3, 4));

    fp = mul;
    printf("  fp = mul: fp(3, 4) = %d\n", fp(3, 4));

    /* Using typedef for cleaner syntax */
    BinaryOp op = sub;
    printf("  op = sub: op(10, 3) = %d\n", op(10, 3));

    /* Array of function pointers */
    BinaryOp ops[] = {add, sub, mul, divide};
    const char *names[] = {"add", "sub", "mul", "div"};
    printf("\n  Array of function pointers:\n");
    for (int i = 0; i < 4; i++) {
        printf("    %s(10, 3) = %d\n", names[i], ops[i](10, 3));
    }

    /* ── Callbacks ────────────────────────────────────────────────────── */
    printf("\n--- Callbacks ---\n");

    int data[] = {10, 20, 30, 40, 50};
    printf("  Processing items with print callback:\n");
    process_items(data, 5, print_item);

    /* ── Array map (transform) ────────────────────────────────────────── */
    printf("\n--- Array Map ---\n");

    int arr[] = {1, 2, 3, 4, 5};
    int n = 5;

    printf("  Original: ");
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\n");

    array_map(arr, n, double_it);
    printf("  Doubled:  ");
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\n");

    array_map(arr, n, negate_it);
    printf("  Negated:  ");
    for (int i = 0; i < n; i++) printf("%d ", arr[i]);
    printf("\n");

    /* ── qsort (stdlib) ───────────────────────────────────────────────── */
    printf("\n--- qsort ---\n");

    int nums[] = {42, 17, 8, 93, 55, 3, 71};
    int nums_len = sizeof(nums) / sizeof(nums[0]);

    /* qsort(base, count, element_size, comparator) */
    qsort(nums, nums_len, sizeof(int), cmp_int_asc);
    printf("  Ascending:  ");
    for (int i = 0; i < nums_len; i++) printf("%d ", nums[i]);
    printf("\n");

    qsort(nums, nums_len, sizeof(int), cmp_int_desc);
    printf("  Descending: ");
    for (int i = 0; i < nums_len; i++) printf("%d ", nums[i]);
    printf("\n");

    /* Sort strings */
    const char *words[] = {"banana", "apple", "cherry", "date", "elderberry"};
    int words_len = sizeof(words) / sizeof(words[0]);

    qsort(words, words_len, sizeof(char *), cmp_string);
    printf("  Alphabetical: ");
    for (int i = 0; i < words_len; i++) printf("%s ", words[i]);
    printf("\n");

    qsort(words, words_len, sizeof(char *), cmp_strlen);
    printf("  By length:    ");
    for (int i = 0; i < words_len; i++) printf("%s ", words[i]);
    printf("\n");

    /* ── bsearch (binary search on sorted array) ──────────────────────── */
    printf("\n--- bsearch ---\n");

    int sorted[] = {3, 8, 17, 42, 55, 71, 93};
    int sorted_len = sizeof(sorted) / sizeof(sorted[0]);

    int key = 42;
    int *found = bsearch(&key, sorted, sorted_len, sizeof(int), cmp_int_asc);
    if (found) {
        printf("  Found %d at index %ld\n", key, found - sorted);
    }

    key = 50;
    found = bsearch(&key, sorted, sorted_len, sizeof(int), cmp_int_asc);
    printf("  Search for %d: %s\n", key, found ? "found" : "not found");

    /* ── Dispatch Table ───────────────────────────────────────────────── */
    printf("\n--- Dispatch Table ---\n");

    const char *test_ops[] = {"add", "mul", "div", "mod"};
    for (int i = 0; i < 4; i++) {
        BinaryOp func = find_operation(test_ops[i]);
        if (func) {
            printf("  %s(10, 3) = %d\n", test_ops[i], func(10, 3));
        } else {
            printf("  %s: operation not found\n", test_ops[i]);
        }
    }

    /* ── State Machine ────────────────────────────────────────────────── */
    printf("\n--- State Machine ---\n");

    /* Dispatch table indexed by state enum */
    StateHandler handlers[STATE_COUNT] = {
        [STATE_IDLE]    = handle_idle,
        [STATE_RUNNING] = handle_running,
        [STATE_DONE]    = handle_done,
    };

    State state = STATE_IDLE;
    for (int step = 0; step < 6 && state != STATE_DONE; step++) {
        state = handlers[state]();
    }

    printf("\n");
    return EXIT_SUCCESS;
}
