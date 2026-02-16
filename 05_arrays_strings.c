/*
 * 05_arrays_strings.c - Arrays and Strings
 *
 * Topics covered:
 *   - Array declaration, initialization, and access
 *   - Multidimensional arrays
 *   - Variable-length arrays (VLAs, C99)
 *   - C strings (null-terminated char arrays)
 *   - String library functions (string.h)
 *   - Common string pitfalls
 *
 * Compile: gcc -Wall -Wextra -o 05_arrays_strings 05_arrays_strings.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>  /* strlen, strcpy, strncpy, strcmp, strcat, strstr, strtok, memcpy */
#include <ctype.h>   /* toupper, tolower, isalpha, isdigit */

int main(void)
{
    printf("=== 05: Arrays & Strings ===\n\n");

    /* ── Array Basics ─────────────────────────────────────────────────── */
    printf("--- Array Basics ---\n");

    /* Arrays are contiguous blocks of memory holding elements of the same type */
    int nums[5] = {10, 20, 30, 40, 50};

    /* Access elements with 0-based indexing */
    printf("  nums[0]=%d, nums[4]=%d\n", nums[0], nums[4]);

    /* Partial initialization: remaining elements are zero-initialized */
    int partial[5] = {1, 2};  /* {1, 2, 0, 0, 0} */
    printf("  partial: ");
    for (int i = 0; i < 5; i++) printf("%d ", partial[i]);
    printf("\n");

    /* Zero-initialize entire array */
    int zeros[5] = {0};

    /* Let compiler determine size from initializer */
    int auto_size[] = {100, 200, 300};
    int count = sizeof(auto_size) / sizeof(auto_size[0]);  /* 3 */
    printf("  auto_size has %d elements\n", count);

    /* Designated initializers (C99): initialize specific indices */
    int sparse[10] = {[0] = 1, [5] = 50, [9] = 99};
    printf("  sparse: ");
    for (int i = 0; i < 10; i++) printf("%d ", sparse[i]);
    printf("\n");

    /* Array bounds are NOT checked at runtime in C.
     * Accessing out-of-bounds indices is undefined behavior. */

    /* ── Multidimensional Arrays ──────────────────────────────────────── */
    printf("\n--- Multidimensional Arrays ---\n");

    /* 2D array: stored in row-major order (row 0 first, then row 1, etc.) */
    int matrix[3][4] = {
        {1,  2,  3,  4},
        {5,  6,  7,  8},
        {9, 10, 11, 12}
    };

    for (int r = 0; r < 3; r++) {
        printf("  ");
        for (int c = 0; c < 4; c++) {
            printf("%3d ", matrix[r][c]);
        }
        printf("\n");
    }

    /* Memory layout: matrix[0][0], matrix[0][1], ..., matrix[1][0], ... */
    printf("  matrix[1][2] = %d (same as *(*(matrix+1)+2))\n", matrix[1][2]);

    /* ── Variable-Length Arrays (C99) ─────────────────────────────────── */
    printf("\n--- Variable-Length Arrays ---\n");
    int vla_size = 7;
    int vla[vla_size];  /* Size determined at runtime, allocated on the stack */
    for (int i = 0; i < vla_size; i++) vla[i] = i * i;
    printf("  VLA (size %d): ", vla_size);
    for (int i = 0; i < vla_size; i++) printf("%d ", vla[i]);
    printf("\n");
    /* VLAs cannot be initialized with {}, and sizeof is evaluated at runtime.
     * VLAs were made optional in C11 - prefer malloc for large/variable sizes. */

    /* ── C Strings ────────────────────────────────────────────────────── */
    printf("\n--- C Strings ---\n");

    /* A C string is a char array terminated by a null byte '\0' */
    char greeting[] = "Hello";  /* Compiler adds '\0', size is 6 */
    printf("  greeting = \"%s\" (length=%zu, sizeof=%zu)\n",
           greeting, strlen(greeting), sizeof(greeting));

    /* Equivalent to: */
    char manual[] = {'H', 'e', 'l', 'l', 'o', '\0'};
    printf("  manual = \"%s\"\n", manual);

    /* String literal: stored in read-only memory. Do NOT modify through this pointer. */
    const char *literal = "Immutable string";
    printf("  literal = \"%s\"\n", literal);

    /* Mutable string: a char array initialized from a literal (copies the data) */
    char mutable_str[] = "Mutable";
    mutable_str[0] = 'm';  /* This is fine - it's our own array */
    printf("  mutable_str = \"%s\"\n", mutable_str);

    /* ── String Library Functions ──────────────────────────────────────── */
    printf("\n--- string.h Functions ---\n");

    /* strlen: returns length excluding the null terminator */
    printf("  strlen(\"Hello\") = %zu\n", strlen("Hello"));

    /* strcpy / strncpy: copy strings */
    char dest[32];
    strcpy(dest, "Copied!");
    printf("  strcpy: \"%s\"\n", dest);

    /* strncpy is safer: copies at most n bytes. But beware: if src is longer
     * than n, the result is NOT null-terminated! Always null-terminate manually. */
    char safe[8];
    strncpy(safe, "A very long string", sizeof(safe) - 1);
    safe[sizeof(safe) - 1] = '\0';  /* Ensure null termination */
    printf("  strncpy (7 chars): \"%s\"\n", safe);

    /* strcat / strncat: concatenate strings */
    char buffer[64] = "Hello";
    strcat(buffer, ", ");
    strncat(buffer, "World!", sizeof(buffer) - strlen(buffer) - 1);
    printf("  strcat: \"%s\"\n", buffer);

    /* strcmp: compare strings lexicographically
     * Returns: 0 if equal, <0 if s1 < s2, >0 if s1 > s2 */
    printf("  strcmp(\"abc\", \"abd\") = %d (negative: 'c' < 'd')\n",
           strcmp("abc", "abd"));
    printf("  strcmp(\"abc\", \"abc\") = %d (equal)\n", strcmp("abc", "abc"));
    printf("  strcmp(\"abd\", \"abc\") = %d (positive: 'd' > 'c')\n",
           strcmp("abd", "abc"));

    /* strstr: find substring */
    const char *haystack = "Hello, World!";
    const char *found = strstr(haystack, "World");
    if (found) {
        printf("  strstr: found \"World\" at position %ld\n", found - haystack);
    }

    /* strchr / strrchr: find character (first / last occurrence) */
    const char *p = strchr(haystack, 'o');
    printf("  strchr 'o': position %ld\n", p - haystack);
    p = strrchr(haystack, 'o');
    printf("  strrchr 'o': position %ld\n", p - haystack);

    /* strtok: tokenize a string (MODIFIES the original string!) */
    printf("\n  strtok demo:\n");
    char csv[] = "apple,banana,cherry,date";
    char *token = strtok(csv, ",");
    while (token != NULL) {
        printf("    token: \"%s\"\n", token);
        token = strtok(NULL, ",");  /* Pass NULL to continue tokenizing */
    }

    /* memcpy / memmove: copy raw memory (not just strings) */
    int src[] = {1, 2, 3, 4, 5};
    int dst[5];
    memcpy(dst, src, sizeof(src));  /* Fast copy, but src and dst must NOT overlap */
    printf("\n  memcpy result: ");
    for (int i = 0; i < 5; i++) printf("%d ", dst[i]);
    printf("\n");

    /* memmove handles overlapping regions safely */
    memmove(&src[1], &src[0], 4 * sizeof(int));  /* Shift right by 1 */
    printf("  memmove (shift right): ");
    for (int i = 0; i < 5; i++) printf("%d ", src[i]);
    printf("\n");

    /* memset: fill memory with a byte value */
    char fill[16];
    memset(fill, 'X', sizeof(fill) - 1);
    fill[sizeof(fill) - 1] = '\0';
    printf("  memset: \"%s\"\n", fill);

    /* ── Character Classification (ctype.h) ───────────────────────────── */
    printf("\n--- Character Functions (ctype.h) ---\n");
    char test_chars[] = "Hello, World! 123";
    printf("  Input: \"%s\"\n", test_chars);
    printf("  Upper: ");
    for (int i = 0; test_chars[i]; i++) {
        putchar(toupper((unsigned char)test_chars[i]));
    }
    printf("\n  Lower: ");
    for (int i = 0; test_chars[i]; i++) {
        putchar(tolower((unsigned char)test_chars[i]));
    }
    printf("\n  Digits only: ");
    for (int i = 0; test_chars[i]; i++) {
        if (isdigit((unsigned char)test_chars[i]))
            putchar(test_chars[i]);
    }
    printf("\n");

    /* ── Common Pitfalls ──────────────────────────────────────────────── */
    printf("\n--- Common Pitfalls ---\n");

    /* 1. Buffer overflow: writing past array bounds */
    /* char small[5]; strcpy(small, "This is way too long"); // DANGER! */
    printf("  1. Always check buffer sizes before copying\n");

    /* 2. Missing null terminator */
    /* char bad[5] = {'H','e','l','l','o'}; // No room for '\\0'! */
    printf("  2. Ensure strings are null-terminated\n");

    /* 3. Comparing strings with == compares pointers, not content */
    char s1[] = "hello";
    char s2[] = "hello";
    printf("  3. s1 == s2: %d (compares pointers, not content!)\n", s1 == s2);
    printf("     strcmp(s1,s2): %d (correct comparison)\n", strcmp(s1, s2));

    /* 4. sizeof on a pointer gives pointer size, not string length */
    const char *ptr = "Hello";
    printf("  4. sizeof(ptr)=%zu (pointer size), strlen(ptr)=%zu (string length)\n",
           sizeof(ptr), strlen(ptr));

    (void)zeros;
    printf("\n");
    return EXIT_SUCCESS;
}
