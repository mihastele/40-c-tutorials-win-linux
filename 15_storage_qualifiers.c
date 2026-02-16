/*
 * 15_storage_qualifiers.c - Storage Classes and Type Qualifiers
 *
 * Topics covered:
 *   - Storage classes: auto, static, extern, register
 *   - Type qualifiers: const, volatile, restrict
 *   - Linkage: internal vs external
 *   - Storage duration: automatic, static, allocated, thread
 *   - _Thread_local (C11)
 *   - Practical usage patterns
 *
 * Compile: gcc -Wall -Wextra -o 15_storage_qualifiers 15_storage_qualifiers.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ─── extern ──────────────────────────────────────────────────────────────── */

/*
 * extern declares a variable/function that is DEFINED elsewhere.
 * It says "this exists, but the actual storage is in another file."
 * Without extern, a global variable declaration is also a definition.
 *
 * In a multi-file project:
 *   globals.c:  int g_count = 0;          // definition
 *   main.c:     extern int g_count;       // declaration (uses the same variable)
 */
int g_shared = 42;  /* Definition: allocates storage, has external linkage */

/* extern int g_shared;  -- This is what another .c file would write to use it */

/* ─── static ──────────────────────────────────────────────────────────────── */

/*
 * 'static' has two different meanings depending on context:
 *
 * 1. At file scope: internal linkage (visible only in this file)
 * 2. At block scope: static storage duration (persists between calls)
 */

/* File-scope static: only accessible within this translation unit */
static int s_file_private = 100;

/* Static function: cannot be called from other .c files */
static void file_private_function(void)
{
    printf("    I'm a static (file-private) function\n");
}

/* Block-scope static: demonstrated inside a function */
int counter(void)
{
    /* Initialized once at program start, retains value between calls */
    static int count = 0;
    return ++count;
}

/* ─── volatile ────────────────────────────────────────────────────────────── */

/*
 * volatile tells the compiler: "this variable may change at any time
 * outside the program's normal flow of control."
 *
 * The compiler must NOT optimize away reads/writes to volatile variables.
 * It must re-read the variable from memory every time it's accessed.
 *
 * Use cases:
 *   - Memory-mapped hardware registers
 *   - Variables modified by signal handlers
 *   - Variables shared between threads (though atomics are preferred)
 */
volatile int hardware_register = 0;

/* Signal handler example: the flag must be volatile because the signal
 * handler modifies it asynchronously */
volatile int signal_flag = 0;

/* ─── restrict (C99) ──────────────────────────────────────────────────────── */

/*
 * restrict is a promise to the compiler that a pointer is the ONLY way
 * to access the memory it points to (no aliasing).
 * This allows the compiler to generate more optimized code.
 *
 * memcpy uses restrict: void *memcpy(void *restrict dest, const void *restrict src, size_t n)
 * memmove does NOT: it handles overlapping regions.
 */
void add_arrays(int *restrict result,
                const int *restrict a,
                const int *restrict b,
                int n)
{
    /* Because of restrict, the compiler knows result, a, and b don't overlap.
     * It can vectorize this loop more aggressively. */
    for (int i = 0; i < n; i++) {
        result[i] = a[i] + b[i];
    }
}

/* ─── const ───────────────────────────────────────────────────────────────── */

/* const at file scope: effectively a read-only global */
const double GRAVITY = 9.81;

/* const with pointers (see also 06_pointers.c for more detail) */
void demonstrate_const(void)
{
    printf("--- const ---\n");

    int x = 10, y = 20;

    /* Four combinations of const with pointers: */
    const int *p1 = &x;       /* Pointer to const int: can't modify *p1 */
    int *const p2 = &x;       /* Const pointer to int: can't reassign p2 */
    const int *const p3 = &x; /* Const pointer to const int: can't do either */
    int *p4 = &x;             /* Non-const pointer to non-const int: can do both */

    /* p1: can reassign pointer, can't modify value */
    p1 = &y;        /* OK */
    /* *p1 = 30;    // ERROR */

    /* p2: can't reassign pointer, can modify value */
    /* p2 = &y;     // ERROR */
    *p2 = 30;       /* OK */

    printf("  const int *p1 -> can reassign pointer, can't modify value\n");
    printf("  int *const p2 -> can't reassign pointer, can modify value\n");
    printf("  const int *const p3 -> can't do either\n");

    /* const function parameters: promise not to modify the argument */
    /* void print_string(const char *str) { ... } */

    (void)p3; (void)p4;
}

/* ─── register ────────────────────────────────────────────────────────────── */

/*
 * register is a HINT to the compiler to store the variable in a CPU register
 * for faster access. Modern compilers ignore this hint and make their own
 * register allocation decisions.
 *
 * Restrictions:
 *   - Cannot take the address of a register variable (&var is illegal)
 *   - Only for local variables
 */

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 15: Storage Classes & Type Qualifiers ===\n\n");

    /* ── auto (default for local variables) ───────────────────────────── */
    printf("--- auto (default local storage) ---\n");
    /*
     * 'auto' is the default storage class for local variables.
     * Nobody writes it explicitly anymore. It means:
     *   - Automatic storage duration (created on entry, destroyed on exit)
     *   - No linkage (only visible in the enclosing block)
     */
    auto int local_var = 5;  /* Same as: int local_var = 5; */
    printf("  auto int local_var = %d (auto is the default, never written)\n", local_var);

    /* ── static ───────────────────────────────────────────────────────── */
    printf("\n--- static ---\n");

    printf("  File-scope static: s_file_private = %d\n", s_file_private);
    file_private_function();

    /* Block-scope static: retains value between calls */
    printf("  counter() calls: ");
    for (int i = 0; i < 5; i++) {
        printf("%d ", counter());
    }
    printf("\n");

    /* Static local arrays are useful for returning pointers from functions,
     * but beware: they're not thread-safe and the data is shared across calls */

    /* ── extern ───────────────────────────────────────────────────────── */
    printf("\n--- extern ---\n");
    printf("  g_shared = %d (defined at file scope, external linkage)\n", g_shared);

    /* In a multi-file project, another file would declare:
     *   extern int g_shared;
     * to access this same variable. */

    /* ── const ────────────────────────────────────────────────────────── */
    printf("\n");
    demonstrate_const();
    printf("  GRAVITY = %.2f (file-scope const)\n", GRAVITY);

    /* ── volatile ─────────────────────────────────────────────────────── */
    printf("\n--- volatile ---\n");
    printf("  volatile prevents the compiler from optimizing away reads/writes\n");

    /* Without volatile, the compiler might optimize this loop away
     * because it sees that hardware_register never changes "normally" */
    hardware_register = 1;
    while (hardware_register == 1) {
        /* In real code, hardware might change this register.
         * Without volatile, compiler might turn this into an infinite loop
         * or remove the check entirely. */
        printf("  Reading volatile register: %d\n", hardware_register);
        hardware_register = 0;  /* Simulate hardware clearing the register */
    }

    /* const volatile: the program can't modify it, but hardware can.
     * Example: a read-only hardware status register */
    /* const volatile uint32_t *status_reg = (uint32_t *)0xFFFF0000; */
    printf("  const volatile: read-only from code, but hardware can change it\n");

    /* ── restrict ─────────────────────────────────────────────────────── */
    printf("\n--- restrict (C99) ---\n");
    int a[] = {1, 2, 3, 4, 5};
    int b[] = {10, 20, 30, 40, 50};
    int result[5];

    add_arrays(result, a, b, 5);
    printf("  add_arrays result: ");
    for (int i = 0; i < 5; i++) printf("%d ", result[i]);
    printf("\n");
    printf("  restrict promises no pointer aliasing -> better optimization\n");

    /* ── register ─────────────────────────────────────────────────────── */
    printf("\n--- register ---\n");
    register int fast_var = 0;
    for (register int i = 0; i < 1000000; i++) {
        fast_var += i;
    }
    printf("  register hint (ignored by modern compilers): sum = %d\n", fast_var);
    /* printf("  &fast_var would be illegal - can't take address of register var\n"); */

    /* ── Storage Duration Summary ─────────────────────────────────────── */
    printf("\n--- Storage Duration Summary ---\n");
    printf("  ┌─────────────┬──────────────────┬───────────────────────────┐\n");
    printf("  │ Duration    │ Keyword          │ Lifetime                  │\n");
    printf("  ├─────────────┼──────────────────┼───────────────────────────┤\n");
    printf("  │ Automatic   │ auto (default)   │ Block entry to exit       │\n");
    printf("  │ Static      │ static / global  │ Entire program execution  │\n");
    printf("  │ Allocated   │ malloc/free      │ malloc() to free()        │\n");
    printf("  │ Thread      │ _Thread_local    │ Thread start to end (C11) │\n");
    printf("  └─────────────┴──────────────────┴───────────────────────────┘\n");

    /* ── Linkage Summary ──────────────────────────────────────────────── */
    printf("\n--- Linkage Summary ---\n");
    printf("  External linkage: visible across translation units (default for globals)\n");
    printf("  Internal linkage: visible only in this file (static at file scope)\n");
    printf("  No linkage:       visible only in the enclosing block (local variables)\n");

    printf("\n");
    return EXIT_SUCCESS;
}
