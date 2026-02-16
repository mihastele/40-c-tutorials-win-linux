/*
 * 39_security.c - Security Best Practices in C
 *
 * Topics covered:
 *   - Buffer overflow prevention
 *   - Format string vulnerabilities
 *   - Integer overflow and underflow
 *   - Safe string handling functions
 *   - Input validation and sanitization
 *   - Memory safety patterns
 *   - Compiler security flags and hardening
 *   - Common vulnerability classes (CWE)
 *
 * Compile: gcc -Wall -Wextra -Wformat-security -fstack-protector-strong \
 *          -D_FORTIFY_SOURCE=2 -o 39_security 39_security.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <limits.h>
#include <errno.h>

/* ═══════════════════════════════════════════════════════════════════════════
 * BUFFER OVERFLOW PREVENTION
 * ═══════════════════════════════════════════════════════════════════════════ */

void demo_buffer_overflow(void)
{
    printf("--- Buffer Overflow Prevention ---\n");

    /* ── VULNERABLE: strcpy with no bounds checking ── */
    /*
     * char buf[16];
     * strcpy(buf, user_input);  // If user_input > 15 chars -> OVERFLOW!
     *
     * This is CWE-120: Buffer Copy without Checking Size of Input
     * It can lead to: code execution, crashes, data corruption
     */

    /* ── SAFE: Use strncpy or snprintf ── */
    char safe_buf[16];

    /* strncpy: copies at most n-1 chars, but may NOT null-terminate! */
    strncpy(safe_buf, "This is a very long string that exceeds the buffer", sizeof(safe_buf) - 1);
    safe_buf[sizeof(safe_buf) - 1] = '\0';  /* ALWAYS null-terminate manually */
    printf("  strncpy (safe): \"%s\"\n", safe_buf);

    /* snprintf: ALWAYS null-terminates, returns total length needed */
    int needed = snprintf(safe_buf, sizeof(safe_buf), "Hello %s, you are %d", "World", 42);
    printf("  snprintf (safe): \"%s\" (needed %d chars, had %zu)\n",
           safe_buf, needed, sizeof(safe_buf));

    /* ── SAFE: strlcpy (BSD/glibc 2.38+) or manual bounds check ── */
    /* strlcpy(dest, src, sizeof(dest));  // Always null-terminates, returns src length */

    printf("  Rule: NEVER use strcpy, strcat, sprintf, gets\n");
    printf("  Use: strncpy+null, strncat, snprintf, fgets\n\n");
}

/* ═══════════════════════════════════════════════════════════════════════════
 * FORMAT STRING VULNERABILITIES
 * ═══════════════════════════════════════════════════════════════════════════ */

void demo_format_string(void)
{
    printf("--- Format String Vulnerabilities ---\n");

    /* ── VULNERABLE ── */
    /*
     * char *user_input = "%x %x %x %x";
     * printf(user_input);  // Reads values from the stack!
     *
     * Even worse:
     * char *evil = "%n";   // WRITES to memory via printf!
     *
     * This is CWE-134: Use of Externally-Controlled Format String
     */

    /* ── SAFE: Always use a format string literal ── */
    const char *user_data = "Hello %s %n";  /* Simulated malicious input */

    /* WRONG: printf(user_data);           -- user controls format string */
    /* RIGHT: */ printf("  User data: %s\n", user_data);  /* %s treats it as data */

    /* WRONG: fprintf(fp, user_data);      -- same problem */
    /* RIGHT: fprintf(fp, "%s", user_data); */

    /* WRONG: syslog(LOG_INFO, user_data); */
    /* RIGHT: syslog(LOG_INFO, "%s", user_data); */

    printf("  Rule: NEVER pass user input as the format string\n");
    printf("  Use -Wformat-security to catch these at compile time\n\n");
}

/* ═══════════════════════════════════════════════════════════════════════════
 * INTEGER OVERFLOW
 * ═══════════════════════════════════════════════════════════════════════════ */

/* Safe addition that checks for overflow */
bool safe_add_i32(int32_t a, int32_t b, int32_t *result)
{
    if ((b > 0 && a > INT32_MAX - b) ||
        (b < 0 && a < INT32_MIN - b)) {
        return false;  /* Would overflow */
    }
    *result = a + b;
    return true;
}

/* Safe multiplication that checks for overflow */
bool safe_mul_i32(int32_t a, int32_t b, int32_t *result)
{
    if (a > 0 && b > 0 && a > INT32_MAX / b) return false;
    if (a > 0 && b < 0 && b < INT32_MIN / a) return false;
    if (a < 0 && b > 0 && a < INT32_MIN / b) return false;
    if (a < 0 && b < 0 && a < INT32_MAX / b) return false;
    *result = a * b;
    return true;
}

/* Safe size_t multiplication (for malloc sizes) */
bool safe_mul_size(size_t a, size_t b, size_t *result)
{
    if (a != 0 && b > SIZE_MAX / a) return false;
    *result = a * b;
    return true;
}

void demo_integer_overflow(void)
{
    printf("--- Integer Overflow ---\n");

    /* ── VULNERABLE: unchecked arithmetic for allocation size ── */
    /*
     * size_t count = user_input;  // e.g., 0x40000001
     * size_t size = count * sizeof(int);  // Overflows to a small number!
     * int *arr = malloc(size);  // Allocates tiny buffer
     * for (size_t i = 0; i < count; i++)
     *     arr[i] = 0;  // Writes WAY past the allocation -> heap overflow
     *
     * This is CWE-190: Integer Overflow or Wraparound
     */

    /* ── SAFE: Check before arithmetic ── */
    int32_t result;
    if (safe_add_i32(INT32_MAX, 1, &result)) {
        printf("  %d + 1 = %d\n", INT32_MAX, result);
    } else {
        printf("  %d + 1 would overflow (caught!)\n", INT32_MAX);
    }

    if (safe_mul_i32(100000, 100000, &result)) {
        printf("  100000 * 100000 = %d\n", result);
    } else {
        printf("  100000 * 100000 would overflow (caught!)\n");
    }

    /* Safe allocation size calculation */
    size_t count = 1000000;
    size_t alloc_size;
    if (safe_mul_size(count, sizeof(int), &alloc_size)) {
        printf("  Safe alloc: %zu * %zu = %zu bytes\n",
               count, sizeof(int), alloc_size);
    }

    /* GCC/Clang builtins for overflow checking */
    int a = INT_MAX, b = 1, c;
    if (__builtin_add_overflow(a, b, &c)) {
        printf("  __builtin_add_overflow detected overflow\n");
    }

    printf("\n");
}

/* ═══════════════════════════════════════════════════════════════════════════
 * INPUT VALIDATION
 * ═══════════════════════════════════════════════════════════════════════════ */

/* Safe string-to-integer conversion (unlike atoi which has no error checking) */
bool safe_strtol(const char *str, long *out, long min_val, long max_val)
{
    if (!str || !*str) return false;

    char *endptr;
    errno = 0;
    long val = strtol(str, &endptr, 10);

    /* Check for conversion errors */
    if (errno == ERANGE) return false;       /* Overflow/underflow */
    if (endptr == str) return false;         /* No digits found */
    if (*endptr != '\0') return false;       /* Trailing garbage */
    if (val < min_val || val > max_val) return false;  /* Out of range */

    *out = val;
    return true;
}

void demo_input_validation(void)
{
    printf("--- Input Validation ---\n");

    /* ── VULNERABLE: atoi has no error checking ── */
    /*
     * int port = atoi(user_input);
     * // atoi("") returns 0, atoi("abc") returns 0, atoi("99999999999") is UB
     * // No way to distinguish valid "0" from invalid input
     */

    /* ── SAFE: Use strtol with full error checking ── */
    const char *test_inputs[] = {
        "42", "-10", "0", "99999999999", "abc", "12abc", "", "  42  "
    };

    for (int i = 0; i < 8; i++) {
        long val;
        bool ok = safe_strtol(test_inputs[i], &val, -1000, 65535);
        printf("  \"%s\" -> %s", test_inputs[i], ok ? "valid" : "INVALID");
        if (ok) printf(" (%ld)", val);
        printf("\n");
    }

    /* ── SAFE: fgets instead of gets ── */
    /* gets() was removed from C11 because it CANNOT be used safely.
     * It has no buffer size parameter, so any input can overflow. */
    printf("\n  Rule: NEVER use gets(). Use fgets(buf, sizeof(buf), stdin)\n");

    /* ── SAFE: Validate array indices ── */
    int arr[10] = {0};
    int index = 15;  /* Simulated user input */
    if (index >= 0 && index < 10) {
        arr[index] = 42;
    } else {
        printf("  Index %d out of bounds [0, 9] (caught!)\n", index);
    }

    printf("\n");
}

/* ═══════════════════════════════════════════════════════════════════════════
 * MEMORY SAFETY
 * ═══════════════════════════════════════════════════════════════════════════ */

void demo_memory_safety(void)
{
    printf("--- Memory Safety ---\n");

    /* 1. Always check malloc return value */
    int *p = malloc(sizeof(int) * 100);
    if (!p) {
        fprintf(stderr, "  malloc failed\n");
        return;
    }

    /* 2. Initialize allocated memory */
    memset(p, 0, sizeof(int) * 100);  /* Or use calloc() */

    /* 3. Set pointer to NULL after free */
    free(p);
    p = NULL;  /* Prevents use-after-free and double-free */

    /* 4. Check for NULL before dereferencing */
    if (p != NULL) {
        *p = 42;
    }

    /* 5. Use-after-free detection pattern */
    /*
     * free(ptr);
     * ptr = NULL;  // Always do this
     * // Later code that checks ptr != NULL will safely skip
     */

    /* 6. Avoid returning pointers to local variables */
    /*
     * WRONG:
     * int *bad_func(void) {
     *     int local = 42;
     *     return &local;  // Dangling pointer! Stack frame is gone.
     * }
     */

    /* 7. Clear sensitive data before freeing */
    char *password = malloc(64);
    if (password) {
        strcpy(password, "secret123");
        /* ... use password ... */

        /* Securely erase before freeing (compiler may optimize out memset) */
        volatile char *vp = (volatile char *)password;
        for (size_t i = 0; i < 64; i++) vp[i] = 0;
        /* Or use explicit_bzero(password, 64) on Linux */

        free(password);
    }

    printf("  1. Always check malloc() return value\n");
    printf("  2. Initialize allocated memory (calloc or memset)\n");
    printf("  3. Set pointer to NULL after free()\n");
    printf("  4. Never return pointers to local variables\n");
    printf("  5. Clear sensitive data before freeing\n");
    printf("  6. Use valgrind and AddressSanitizer to find bugs\n\n");
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 39: Security Best Practices ===\n\n");

    demo_buffer_overflow();
    demo_format_string();
    demo_integer_overflow();
    demo_input_validation();
    demo_memory_safety();

    printf("--- Compiler Security Flags ---\n");
    printf("  -Wall -Wextra -Werror        Enable and enforce warnings\n");
    printf("  -Wformat-security            Warn about format string issues\n");
    printf("  -fstack-protector-strong      Stack canaries (detect overflow)\n");
    printf("  -D_FORTIFY_SOURCE=2          Runtime buffer overflow checks\n");
    printf("  -fPIE -pie                   Position-independent executable (ASLR)\n");
    printf("  -Wl,-z,relro,-z,now          Full RELRO (GOT protection)\n");
    printf("  -fsanitize=address           AddressSanitizer (debug builds)\n");
    printf("  -fsanitize=undefined         UBSan (debug builds)\n");

    printf("\n--- Common Vulnerability Classes ---\n");
    printf("  CWE-120: Buffer overflow (strcpy, memcpy without bounds)\n");
    printf("  CWE-134: Format string vulnerability (printf(user_input))\n");
    printf("  CWE-190: Integer overflow (unchecked arithmetic)\n");
    printf("  CWE-416: Use-after-free (accessing freed memory)\n");
    printf("  CWE-415: Double-free (freeing the same pointer twice)\n");
    printf("  CWE-476: NULL pointer dereference\n");
    printf("  CWE-787: Out-of-bounds write\n");
    printf("  CWE-125: Out-of-bounds read\n");

    printf("\n--- Tools for Finding Vulnerabilities ---\n");
    printf("  valgrind --leak-check=full    Memory leaks, invalid access\n");
    printf("  gcc -fsanitize=address        AddressSanitizer (fast)\n");
    printf("  gcc -fsanitize=undefined      Undefined behavior sanitizer\n");
    printf("  cppcheck                      Static analysis\n");
    printf("  clang-tidy                    Static analysis + modernization\n");
    printf("  AFL / libFuzzer               Fuzz testing\n");

    printf("\n");
    return EXIT_SUCCESS;
}
