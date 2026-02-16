/*
 * 04_functions.c - Functions in C
 *
 * Topics covered:
 *   - Function declaration (prototypes) vs definition
 *   - Parameters: pass by value vs pass by pointer
 *   - Return values and void functions
 *   - Scope: local, global, block scope
 *   - Recursion and tail recursion
 *   - Static local variables
 *   - Inline functions (C99+)
 *
 * Compile: gcc -Wall -Wextra -o 04_functions 04_functions.c
 */

#include <stdio.h>
#include <stdlib.h>

/* ─── Function Prototypes (Declarations) ──────────────────────────────────
 * Prototypes tell the compiler about a function's return type and parameters
 * before the function is defined. This allows calling functions before their
 * definition appears in the file. */
int add(int a, int b);
void swap_broken(int a, int b);
void swap_correct(int *a, int *b);
void modify_array(int arr[], int size);
int factorial_recursive(int n);
int factorial_iterative(int n);
int fibonacci(int n);
int call_counter(void);
static int internal_helper(int x);  /* static = visible only in this file */

/* Global variable - accessible from any function in this file.
 * Avoid globals when possible; they make code harder to reason about. */
int g_total = 0;

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 04: Functions ===\n\n");

    /* ── Basic function call ──────────────────────────────────────────── */
    printf("--- Basic Function Call ---\n");
    int sum = add(3, 7);
    printf("  add(3, 7) = %d\n", sum);

    /* ── Pass by value vs pass by pointer ─────────────────────────────── */
    printf("\n--- Pass by Value vs Pointer ---\n");
    int x = 10, y = 20;

    /* Pass by value: the function gets COPIES of x and y.
     * Modifications inside the function don't affect the originals. */
    printf("  Before swap_broken: x=%d, y=%d\n", x, y);
    swap_broken(x, y);
    printf("  After swap_broken:  x=%d, y=%d (unchanged!)\n", x, y);

    /* Pass by pointer: the function receives the ADDRESSES of x and y.
     * It can modify the original values through the pointers. */
    swap_correct(&x, &y);
    printf("  After swap_correct: x=%d, y=%d (swapped!)\n", x, y);

    /* ── Arrays are always passed by reference (as a pointer) ─────────── */
    printf("\n--- Array Parameters ---\n");
    int arr[] = {1, 2, 3, 4, 5};
    int arr_size = sizeof(arr) / sizeof(arr[0]);

    printf("  Before: ");
    for (int i = 0; i < arr_size; i++) printf("%d ", arr[i]);
    printf("\n");

    modify_array(arr, arr_size);

    printf("  After:  ");
    for (int i = 0; i < arr_size; i++) printf("%d ", arr[i]);
    printf(" (doubled)\n");

    /* ── Recursion ────────────────────────────────────────────────────── */
    printf("\n--- Recursion ---\n");
    for (int n = 0; n <= 10; n++) {
        printf("  %d! = %d (recursive) = %d (iterative)\n",
               n, factorial_recursive(n), factorial_iterative(n));
    }

    printf("\n  Fibonacci sequence: ");
    for (int n = 0; n < 15; n++) {
        printf("%d ", fibonacci(n));
    }
    printf("\n");

    /* ── Static local variables ───────────────────────────────────────── */
    printf("\n--- Static Local Variables ---\n");
    for (int i = 0; i < 5; i++) {
        printf("  call_counter() = %d\n", call_counter());
    }

    /* ── Global variable demo ─────────────────────────────────────────── */
    printf("\n--- Global Variable ---\n");
    g_total = 100;
    printf("  g_total = %d\n", g_total);
    printf("  internal_helper(5) = %d\n", internal_helper(5));
    printf("  g_total after helper = %d\n", g_total);

    /* ── Scope demonstration ──────────────────────────────────────────── */
    printf("\n--- Scope ---\n");
    {
        /* Block scope: this variable only exists within these braces */
        int block_var = 42;
        printf("  Inside block: block_var = %d\n", block_var);
    }
    /* block_var is no longer accessible here */

    /* Variable shadowing: an inner scope variable hides an outer one */
    int val = 100;
    printf("  Outer val = %d\n", val);
    {
        int val = 200;  /* Shadows the outer 'val' - compilers may warn */
        printf("  Inner val = %d (shadows outer)\n", val);
    }
    printf("  Outer val still = %d\n", val);

    printf("\n");
    return EXIT_SUCCESS;
}

/* ─── Function Definitions ────────────────────────────────────────────────── */

/* Simple function returning the sum of two integers */
int add(int a, int b)
{
    return a + b;
}

/* BROKEN swap: parameters are copies, so swapping them has no effect on caller */
void swap_broken(int a, int b)
{
    int temp = a;
    a = b;
    b = temp;
    /* These changes are lost when the function returns */
    (void)a; (void)b;
}

/* CORRECT swap: using pointers to modify the caller's variables */
void swap_correct(int *a, int *b)
{
    int temp = *a;  /* Dereference pointer to get the value */
    *a = *b;
    *b = temp;
}

/*
 * When arrays are passed to functions, they decay to pointers.
 * This means:
 *   - sizeof(arr) inside the function gives pointer size, not array size
 *   - The function can modify the original array
 *   - You must pass the size separately
 */
void modify_array(int arr[], int size)
{
    for (int i = 0; i < size; i++) {
        arr[i] *= 2;
    }
}

/* Recursive factorial: n! = n * (n-1)!
 * Base case: 0! = 1
 * Each recursive call adds a stack frame; deep recursion can cause stack overflow. */
int factorial_recursive(int n)
{
    if (n <= 1) return 1;        /* Base case */
    return n * factorial_recursive(n - 1);  /* Recursive case */
}

/* Iterative factorial: same result, but uses a loop instead of recursion.
 * Generally preferred for performance (no stack frame overhead). */
int factorial_iterative(int n)
{
    int result = 1;
    for (int i = 2; i <= n; i++) {
        result *= i;
    }
    return result;
}

/* Recursive Fibonacci - intentionally naive O(2^n) implementation.
 * See 19_sorting_searching.c for efficient approaches. */
int fibonacci(int n)
{
    if (n <= 0) return 0;
    if (n == 1) return 1;
    return fibonacci(n - 1) + fibonacci(n - 2);
}

/*
 * Static local variable: retains its value between function calls.
 * Initialized only once (at program start), not on each call.
 */
int call_counter(void)
{
    static int count = 0;  /* Initialized once, persists across calls */
    return ++count;
}

/* Static function: only visible within this translation unit (file).
 * Other .c files cannot call this function even if they declare it. */
static int internal_helper(int x)
{
    g_total += x;
    return g_total;
}
