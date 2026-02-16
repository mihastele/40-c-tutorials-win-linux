/*
 * 06_pointers.c - Pointers in C
 *
 * Topics covered:
 *   - What pointers are and why they matter
 *   - Declaring, initializing, and dereferencing pointers
 *   - Pointer arithmetic
 *   - Pointers and arrays (decay, equivalence)
 *   - Pointers to pointers
 *   - Pointer to const vs const pointer
 *   - NULL pointers and safety
 *   - void pointers (generic pointers)
 *
 * Compile: gcc -Wall -Wextra -o 06_pointers 06_pointers.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void)
{
    printf("=== 06: Pointers ===\n\n");

    /* ── Pointer Basics ───────────────────────────────────────────────── */
    printf("--- Pointer Basics ---\n");

    /*
     * A pointer stores the memory address of another variable.
     *
     * int *p;    declares p as a "pointer to int"
     * &x         the "address-of" operator: gets the address of x
     * *p         the "dereference" operator: accesses the value at the address
     */
    int x = 42;
    int *p = &x;  /* p now holds the address of x */

    printf("  x  = %d\n", x);
    printf("  &x = %p (address of x)\n", (void *)&x);
    printf("  p  = %p (pointer value = address of x)\n", (void *)p);
    printf("  *p = %d (dereferenced = value at that address)\n", *p);

    /* Modifying through the pointer changes the original variable */
    *p = 100;
    printf("  After *p = 100: x = %d\n", x);

    /* Pointer size depends on the platform (8 bytes on 64-bit) */
    printf("  sizeof(int *)    = %zu\n", sizeof(int *));
    printf("  sizeof(char *)   = %zu\n", sizeof(char *));
    printf("  sizeof(double *) = %zu\n", sizeof(double *));
    printf("  sizeof(void *)   = %zu\n", sizeof(void *));
    /* All pointer types have the same size on a given platform */

    /* ── Pointer Arithmetic ───────────────────────────────────────────── */
    printf("\n--- Pointer Arithmetic ---\n");

    /*
     * Pointer arithmetic operates in units of the pointed-to type's size.
     * If p points to an int (4 bytes), p+1 advances by 4 bytes.
     */
    int arr[] = {10, 20, 30, 40, 50};
    int *ap = arr;  /* Array name decays to pointer to first element */

    printf("  arr = {10, 20, 30, 40, 50}\n");
    printf("  *ap     = %d (arr[0])\n", *ap);
    printf("  *(ap+1) = %d (arr[1])\n", *(ap + 1));
    printf("  *(ap+4) = %d (arr[4])\n", *(ap + 4));

    /* Incrementing a pointer moves to the next element */
    ap++;
    printf("  After ap++: *ap = %d (arr[1])\n", *ap);

    /* Pointer subtraction gives the number of elements between two pointers */
    int *start = &arr[0];
    int *end = &arr[4];
    printf("  end - start = %ld elements\n", end - start);

    /* Iterating an array with pointer arithmetic */
    printf("  Pointer iteration: ");
    for (int *iter = arr; iter < arr + 5; iter++) {
        printf("%d ", *iter);
    }
    printf("\n");

    /* ── Arrays and Pointers ──────────────────────────────────────────── */
    printf("\n--- Arrays and Pointers ---\n");

    /*
     * Key relationship: arr[i] is equivalent to *(arr + i)
     * An array name "decays" to a pointer to its first element in most contexts.
     * Exceptions: sizeof(arr) and &arr give array-level information.
     */
    int data[] = {100, 200, 300};
    printf("  data[1]      = %d\n", data[1]);
    printf("  *(data + 1)  = %d (equivalent)\n", *(data + 1));
    printf("  1[data]      = %d (also equivalent! a[b] = *(a+b) = *(b+a) = b[a])\n",
           1[data]);

    /* sizeof difference: array vs pointer */
    int local_arr[10];
    int *local_ptr = local_arr;
    printf("  sizeof(local_arr) = %zu (total array size)\n", sizeof(local_arr));
    printf("  sizeof(local_ptr) = %zu (just a pointer)\n", sizeof(local_ptr));

    /* ── Pointers to Pointers ─────────────────────────────────────────── */
    printf("\n--- Pointers to Pointers ---\n");

    /*
     * A pointer to a pointer stores the address of a pointer variable.
     * Common uses: modifying a pointer in a function, 2D dynamic arrays,
     * and argv in main(int argc, char **argv).
     */
    int val = 42;
    int *ptr1 = &val;
    int **ptr2 = &ptr1;  /* Pointer to pointer to int */

    printf("  val   = %d\n", val);
    printf("  *ptr1 = %d\n", *ptr1);
    printf("  **ptr2 = %d (double dereference)\n", **ptr2);

    /* Modifying through double pointer */
    **ptr2 = 99;
    printf("  After **ptr2 = 99: val = %d\n", val);

    /* Practical use: a function that allocates memory and returns it via parameter */
    /* void allocate(int **out) { *out = malloc(sizeof(int)); **out = 42; } */

    /* ── const and Pointers ───────────────────────────────────────────── */
    printf("\n--- const and Pointers ---\n");

    int a = 10, b = 20;

    /* Pointer to const: cannot modify the value through this pointer */
    const int *pc = &a;
    /* *pc = 5;  // ERROR: cannot modify through pointer-to-const */
    pc = &b;     /* OK: can change which address the pointer holds */
    printf("  const int *pc -> *pc = %d (can't modify value, can reassign pointer)\n", *pc);

    /* Const pointer: cannot change where the pointer points */
    int *const cp = &a;
    *cp = 15;    /* OK: can modify the value */
    /* cp = &b;  // ERROR: cannot reassign a const pointer */
    printf("  int *const cp -> *cp = %d (can modify value, can't reassign pointer)\n", *cp);

    /* Const pointer to const: neither can be changed */
    const int *const cpc = &a;
    /* *cpc = 5;  // ERROR */
    /* cpc = &b;  // ERROR */
    printf("  const int *const cpc -> *cpc = %d (nothing can change)\n", *cpc);

    /* Read declarations right-to-left:
     *   const int *p    -> p is a pointer to a const int
     *   int *const p    -> p is a const pointer to an int
     *   const int *const p -> p is a const pointer to a const int */

    /* ── NULL Pointers ────────────────────────────────────────────────── */
    printf("\n--- NULL Pointers ---\n");

    /* NULL represents "points to nothing". Always initialize pointers. */
    int *null_ptr = NULL;
    printf("  null_ptr = %p\n", (void *)null_ptr);

    /* Always check for NULL before dereferencing */
    if (null_ptr != NULL) {
        printf("  *null_ptr = %d\n", *null_ptr);
    } else {
        printf("  null_ptr is NULL - not dereferencing (would crash!)\n");
    }

    /* After free(), set pointer to NULL to avoid dangling pointer bugs */
    int *heap = malloc(sizeof(int));
    if (heap) {
        *heap = 42;
        printf("  *heap = %d\n", *heap);
        free(heap);
        heap = NULL;  /* Good practice: prevent use-after-free */
    }

    /* ── void Pointers ────────────────────────────────────────────────── */
    printf("\n--- void Pointers ---\n");

    /*
     * void* is a "generic" pointer that can hold any pointer type.
     * You cannot dereference a void* directly - must cast first.
     * malloc() returns void*, which is implicitly converted in C (not C++).
     */
    int int_val = 42;
    double dbl_val = 3.14;
    char str_val[] = "hello";

    void *generic;

    generic = &int_val;
    printf("  void* -> int: %d\n", *(int *)generic);

    generic = &dbl_val;
    printf("  void* -> double: %.2f\n", *(double *)generic);

    generic = str_val;
    printf("  void* -> string: %s\n", (char *)generic);

    /* void* arithmetic is a GCC extension (not standard C).
     * Standard C requires casting to a concrete pointer type first. */

    /* ── Pointer to Array vs Array of Pointers ────────────────────────── */
    printf("\n--- Pointer to Array vs Array of Pointers ---\n");

    int numbers[5] = {1, 2, 3, 4, 5};

    /* Pointer to an array of 5 ints */
    int (*ptr_to_arr)[5] = &numbers;
    printf("  (*ptr_to_arr)[2] = %d\n", (*ptr_to_arr)[2]);

    /* Array of pointers (e.g., for a string table) */
    const char *names[] = {"Alice", "Bob", "Charlie"};
    for (int i = 0; i < 3; i++) {
        printf("  names[%d] = \"%s\"\n", i, names[i]);
    }

    printf("\n");
    return EXIT_SUCCESS;
}
