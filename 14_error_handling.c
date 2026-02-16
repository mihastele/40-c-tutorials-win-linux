/*
 * 14_error_handling.c - Error Handling in C
 *
 * Topics covered:
 *   - Return codes and error conventions
 *   - errno, perror(), strerror()
 *   - setjmp/longjmp for non-local jumps (C's "exception" mechanism)
 *   - Cleanup patterns with goto
 *   - assert() for debugging
 *   - Custom error handling frameworks
 *
 * Compile: gcc -Wall -Wextra -o 14_error_handling 14_error_handling.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>     /* errno, ENOENT, ENOMEM, etc. */
#include <setjmp.h>    /* setjmp, longjmp, jmp_buf */
#include <assert.h>    /* assert() */

/* ─── Error Code Convention ───────────────────────────────────────────────── */

/* Define your own error codes as an enum for clarity */
typedef enum {
    ERR_OK = 0,
    ERR_NULL_PTR = -1,
    ERR_OUT_OF_MEMORY = -2,
    ERR_INVALID_ARG = -3,
    ERR_FILE_NOT_FOUND = -4,
    ERR_IO_ERROR = -5
} ErrorCode;

/* Convert error code to human-readable string */
const char *error_string(ErrorCode err)
{
    switch (err) {
    case ERR_OK:             return "Success";
    case ERR_NULL_PTR:       return "Null pointer";
    case ERR_OUT_OF_MEMORY:  return "Out of memory";
    case ERR_INVALID_ARG:    return "Invalid argument";
    case ERR_FILE_NOT_FOUND: return "File not found";
    case ERR_IO_ERROR:       return "I/O error";
    default:                 return "Unknown error";
    }
}

/* ─── Functions Demonstrating Error Patterns ──────────────────────────────── */

/* Pattern 1: Return error code, output via pointer parameter */
ErrorCode safe_divide(int a, int b, int *result)
{
    if (!result) return ERR_NULL_PTR;
    if (b == 0)  return ERR_INVALID_ARG;
    *result = a / b;
    return ERR_OK;
}

/* Pattern 2: Return NULL on failure, set errno */
char *read_file_contents(const char *path)
{
    FILE *fp = fopen(path, "r");
    if (!fp) return NULL;  /* errno is set by fopen */

    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    rewind(fp);

    char *buf = malloc(size + 1);
    if (!buf) {
        fclose(fp);
        errno = ENOMEM;
        return NULL;
    }

    size_t read = fread(buf, 1, size, fp);
    buf[read] = '\0';
    fclose(fp);
    return buf;
}

/* Pattern 3: goto cleanup (Linux kernel style) */
ErrorCode process_data(const char *filename)
{
    ErrorCode err = ERR_OK;

    FILE *fp = fopen(filename, "r");
    if (!fp) {
        err = ERR_FILE_NOT_FOUND;
        goto err_open;
    }

    char *buffer = malloc(1024);
    if (!buffer) {
        err = ERR_OUT_OF_MEMORY;
        goto err_malloc;
    }

    char *result = malloc(2048);
    if (!result) {
        err = ERR_OUT_OF_MEMORY;
        goto err_result;
    }

    /* ... do work with fp, buffer, result ... */
    if (fgets(buffer, 1024, fp) == NULL && !feof(fp)) {
        err = ERR_IO_ERROR;
        goto err_work;
    }

    printf("    Read: %s", buffer);

    /* Success path: clean up everything */
err_work:
    free(result);
err_result:
    free(buffer);
err_malloc:
    fclose(fp);
err_open:
    return err;
}

/* ─── setjmp/longjmp ──────────────────────────────────────────────────────── */

static jmp_buf jump_buffer;

/*
 * setjmp/longjmp provide non-local jumps - C's closest equivalent to exceptions.
 *
 * setjmp(buf) saves the current execution state and returns 0.
 * longjmp(buf, val) restores the saved state, making setjmp return 'val'.
 *
 * WARNING: This is dangerous if misused:
 *   - The function that called setjmp must not have returned
 *   - Local variables may have indeterminate values after longjmp
 *     (unless declared volatile)
 *   - No automatic cleanup of resources (no destructors in C)
 */
void risky_function(int trigger_error)
{
    printf("    Entering risky_function (trigger=%d)\n", trigger_error);
    if (trigger_error) {
        printf("    Error detected! Jumping back...\n");
        longjmp(jump_buffer, trigger_error);  /* Jump back to setjmp */
    }
    printf("    risky_function completed normally\n");
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 14: Error Handling ===\n\n");

    /* ── Return Code Pattern ──────────────────────────────────────────── */
    printf("--- Return Code Pattern ---\n");

    int result;
    ErrorCode err;

    err = safe_divide(10, 3, &result);
    if (err == ERR_OK) {
        printf("  10 / 3 = %d\n", result);
    }

    err = safe_divide(10, 0, &result);
    if (err != ERR_OK) {
        printf("  10 / 0 failed: %s (code %d)\n", error_string(err), err);
    }

    err = safe_divide(10, 3, NULL);
    if (err != ERR_OK) {
        printf("  NULL result ptr: %s (code %d)\n", error_string(err), err);
    }

    /* ── errno and perror ─────────────────────────────────────────────── */
    printf("\n--- errno / perror / strerror ---\n");

    /*
     * errno is a thread-local integer set by system calls and library functions
     * on failure. Always check it immediately after a failed call, because
     * successful calls may also modify errno.
     */
    errno = 0;  /* Reset before the call */
    FILE *fp = fopen("/nonexistent/path/file.txt", "r");
    if (!fp) {
        /* Three ways to report the error: */
        printf("  errno = %d\n", errno);
        printf("  strerror(errno) = \"%s\"\n", strerror(errno));
        perror("  perror says");  /* Prints prefix + ": " + error message */
    }

    /* Common errno values:
     *   ENOENT  - No such file or directory
     *   EACCES  - Permission denied
     *   ENOMEM  - Out of memory
     *   EINVAL  - Invalid argument
     *   EEXIST  - File exists
     *   EAGAIN  - Resource temporarily unavailable
     *   EINTR   - Interrupted system call
     */

    /* ── Read file with errno ─────────────────────────────────────────── */
    printf("\n--- File Read with Error Handling ---\n");
    char *contents = read_file_contents("/etc/hostname");
    if (contents) {
        printf("  /etc/hostname: %s", contents);
        free(contents);
    } else {
        perror("  read_file_contents");
    }

    contents = read_file_contents("/nonexistent");
    if (!contents) {
        printf("  /nonexistent: %s\n", strerror(errno));
    }

    /* ── goto Cleanup Pattern ─────────────────────────────────────────── */
    printf("\n--- goto Cleanup Pattern ---\n");

    /* Create a temp file to test with */
    fp = fopen("/tmp/test_error.txt", "w");
    if (fp) {
        fprintf(fp, "Test data for error handling demo\n");
        fclose(fp);
    }

    err = process_data("/tmp/test_error.txt");
    printf("  process_data result: %s\n", error_string(err));

    err = process_data("/nonexistent");
    printf("  process_data(/nonexistent): %s\n", error_string(err));

    remove("/tmp/test_error.txt");

    /* ── setjmp / longjmp ─────────────────────────────────────────────── */
    printf("\n--- setjmp / longjmp ---\n");

    /*
     * setjmp returns 0 on initial call.
     * When longjmp is called, setjmp returns the value passed to longjmp.
     */
    volatile int resource_acquired = 0;  /* volatile: survives longjmp */

    int jmp_val = setjmp(jump_buffer);
    if (jmp_val == 0) {
        /* Normal execution path (first time through) */
        printf("  setjmp returned 0 (initial call)\n");
        resource_acquired = 1;

        risky_function(0);  /* No error */
        risky_function(42); /* Triggers longjmp */

        /* This line is never reached */
        printf("  This should not print\n");
    } else {
        /* Error recovery path (returned from longjmp) */
        printf("  setjmp returned %d (from longjmp)\n", jmp_val);
        if (resource_acquired) {
            printf("  Cleaning up resources...\n");
            resource_acquired = 0;
        }
    }

    /* ── assert() ─────────────────────────────────────────────────────── */
    printf("\n--- assert() ---\n");

    /*
     * assert(expression) aborts the program if expression is false (0).
     * It prints the failed expression, file, and line number.
     * Disabled when NDEBUG is defined (e.g., gcc -DNDEBUG).
     * Use for conditions that should NEVER be false (programmer errors).
     * Do NOT use for runtime errors like file-not-found or bad user input.
     */
    int value = 42;
    assert(value > 0);       /* Passes */
    assert(value == 42);     /* Passes */
    /* assert(value == 0);   // Would abort with: "Assertion `value == 0' failed" */

    printf("  All assertions passed\n");
    printf("  Compile with -DNDEBUG to disable assertions in release builds\n");

    /* ── Custom Error Context ─────────────────────────────────────────── */
    printf("\n--- Error Handling Best Practices ---\n");
    printf("  1. Always check return values of system calls and library functions\n");
    printf("  2. Use errno immediately after a failed call (before any other call)\n");
    printf("  3. Use goto for cleanup in functions with multiple resources\n");
    printf("  4. Use assert() only for programmer errors, not runtime errors\n");
    printf("  5. Define clear error codes and provide human-readable messages\n");
    printf("  6. Use setjmp/longjmp sparingly - prefer return codes\n");
    printf("  7. Always clean up resources (files, memory) on error paths\n");

    printf("\n");
    return EXIT_SUCCESS;
}
