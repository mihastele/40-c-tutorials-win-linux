/*
 * 13_variadic_functions.c - Variadic Functions
 *
 * Topics covered:
 *   - stdarg.h: va_list, va_start, va_arg, va_end, va_copy
 *   - Writing functions that accept a variable number of arguments
 *   - Implementing a simple printf-like function
 *   - Type safety concerns with variadic functions
 *   - Sentinel-terminated argument lists
 *
 * Compile: gcc -Wall -Wextra -o 13_variadic_functions 13_variadic_functions.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>  /* va_list, va_start, va_arg, va_end, va_copy */
#include <string.h>

/* ─── Function Prototypes ─────────────────────────────────────────────────── */

/* Sum a variable number of integers. 'count' tells us how many follow. */
int sum_ints(int count, ...);

/* Find the maximum of n doubles */
double max_doubles(int count, ...);

/* Concatenate multiple strings into a dynamically allocated buffer.
 * The list is terminated by a NULL sentinel. */
char *concat_strings(const char *first, ...);

/* A simplified printf that supports %d, %s, %f, %c, and %% */
void my_printf(const char *fmt, ...);

/* Log function with severity levels */
typedef enum { LOG_INFO, LOG_WARN, LOG_ERROR } LogLevel;
void log_msg(LogLevel level, const char *fmt, ...);

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 13: Variadic Functions ===\n\n");

    /* ── sum_ints ─────────────────────────────────────────────────────── */
    printf("--- sum_ints ---\n");
    printf("  sum(1,2,3) = %d\n", sum_ints(3, 1, 2, 3));
    printf("  sum(10,20,30,40,50) = %d\n", sum_ints(5, 10, 20, 30, 40, 50));
    printf("  sum() = %d\n", sum_ints(0));

    /* ── max_doubles ──────────────────────────────────────────────────── */
    printf("\n--- max_doubles ---\n");
    printf("  max(1.5, 3.7, 2.1) = %.1f\n", max_doubles(3, 1.5, 3.7, 2.1));
    printf("  max(-1.0, -5.0, -0.5) = %.1f\n", max_doubles(3, -1.0, -5.0, -0.5));

    /* ── concat_strings (sentinel-terminated) ─────────────────────────── */
    printf("\n--- concat_strings (NULL-terminated) ---\n");
    char *result = concat_strings("Hello", ", ", "World", "!", NULL);
    if (result) {
        printf("  concat: \"%s\"\n", result);
        free(result);
    }

    result = concat_strings("one", " + ", "two", " = ", "three", NULL);
    if (result) {
        printf("  concat: \"%s\"\n", result);
        free(result);
    }

    /* ── my_printf ────────────────────────────────────────────────────── */
    printf("\n--- my_printf ---\n");
    my_printf("  Integer: %d, String: %s, Float: %f, Char: %c, Literal: %%\n",
              42, "hello", 3.14, 'X');

    /* ── log_msg ──────────────────────────────────────────────────────── */
    printf("\n--- log_msg ---\n");
    log_msg(LOG_INFO,  "Server started on port %d", 8080);
    log_msg(LOG_WARN,  "Memory usage at %d%%", 85);
    log_msg(LOG_ERROR, "Failed to open file: %s", "/etc/config.txt");

    /* ── Type Safety Warning ──────────────────────────────────────────── */
    printf("\n--- Type Safety ---\n");
    printf("  Variadic functions have NO type checking for the ... arguments.\n");
    printf("  If you pass an int where a double is expected, you get garbage.\n");
    printf("  Use __attribute__((format(printf, ...))) with GCC for printf-like checks.\n");

    printf("\n");
    return EXIT_SUCCESS;
}

/* ─── Function Definitions ────────────────────────────────────────────────── */

/*
 * va_start(ap, last_named_param) - initializes the va_list
 * va_arg(ap, type)               - retrieves the next argument as 'type'
 * va_end(ap)                     - cleans up the va_list
 * va_copy(dest, src)             - copies a va_list (C99)
 *
 * The caller must ensure the correct number and types of arguments.
 * There is NO runtime type information - the function trusts the caller.
 */

int sum_ints(int count, ...)
{
    va_list ap;
    va_start(ap, count);  /* Initialize, starting after 'count' */

    int total = 0;
    for (int i = 0; i < count; i++) {
        total += va_arg(ap, int);  /* Retrieve next int argument */
    }

    va_end(ap);  /* Always call va_end when done */
    return total;
}

double max_doubles(int count, ...)
{
    if (count <= 0) return 0.0;

    va_list ap;
    va_start(ap, count);

    double max = va_arg(ap, double);
    for (int i = 1; i < count; i++) {
        double val = va_arg(ap, double);
        if (val > max) max = val;
    }

    va_end(ap);
    return max;
}

/*
 * Sentinel-terminated variadic function: instead of passing a count,
 * the argument list ends with a special value (NULL for pointers).
 * This is the pattern used by execl(), for example.
 */
char *concat_strings(const char *first, ...)
{
    if (!first) return NULL;

    /* First pass: calculate total length using va_copy */
    va_list ap, ap_copy;
    va_start(ap, first);
    va_copy(ap_copy, ap);  /* Save a copy for the second pass */

    size_t total_len = strlen(first);
    const char *s;
    while ((s = va_arg(ap, const char *)) != NULL) {
        total_len += strlen(s);
    }
    va_end(ap);

    /* Allocate buffer */
    char *result = malloc(total_len + 1);
    if (!result) {
        va_end(ap_copy);
        return NULL;
    }

    /* Second pass: copy strings using the saved va_list copy */
    strcpy(result, first);
    while ((s = va_arg(ap_copy, const char *)) != NULL) {
        strcat(result, s);
    }
    va_end(ap_copy);

    return result;
}

/* A simplified printf implementation demonstrating format string parsing */
void my_printf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);

    for (const char *p = fmt; *p != '\0'; p++) {
        if (*p != '%') {
            putchar(*p);
            continue;
        }

        p++;  /* Move past '%' */
        switch (*p) {
        case 'd': {
            int val = va_arg(ap, int);
            printf("%d", val);
            break;
        }
        case 'f': {
            /* float is promoted to double when passed through ... */
            double val = va_arg(ap, double);
            printf("%.2f", val);
            break;
        }
        case 's': {
            const char *val = va_arg(ap, const char *);
            printf("%s", val ? val : "(null)");
            break;
        }
        case 'c': {
            /* char is promoted to int when passed through ... */
            int val = va_arg(ap, int);
            putchar(val);
            break;
        }
        case '%':
            putchar('%');
            break;
        default:
            putchar('%');
            putchar(*p);
            break;
        }
    }

    va_end(ap);
}

/* GCC attribute tells the compiler to check format strings like printf.
 * The numbers (2,3) mean: format string is param 2, varargs start at param 3. */
__attribute__((format(printf, 2, 3)))
void log_msg(LogLevel level, const char *fmt, ...)
{
    const char *level_str;
    switch (level) {
    case LOG_INFO:  level_str = "INFO";  break;
    case LOG_WARN:  level_str = "WARN";  break;
    case LOG_ERROR: level_str = "ERROR"; break;
    default:        level_str = "???";   break;
    }

    printf("  [%s] ", level_str);

    va_list ap;
    va_start(ap, fmt);
    vprintf(fmt, ap);  /* vprintf takes a va_list instead of ... */
    va_end(ap);

    putchar('\n');
}
