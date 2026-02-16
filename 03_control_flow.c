/*
 * 03_control_flow.c - Control Flow Statements
 *
 * Topics covered:
 *   - if / else if / else
 *   - switch / case with fall-through
 *   - for loops (including C99 declarations)
 *   - while and do-while loops
 *   - break, continue, goto
 *   - Nested loops and labeled breaks (via goto)
 *
 * Compile: gcc -Wall -Wextra -o 03_control_flow 03_control_flow.c
 */

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("=== 03: Control Flow ===\n\n");

    /* ── if / else if / else ──────────────────────────────────────────── */
    printf("--- if / else ---\n");
    int temperature = 22;

    if (temperature < 0) {
        printf("  Freezing\n");
    } else if (temperature < 10) {
        printf("  Cold\n");
    } else if (temperature < 25) {
        printf("  Comfortable (%d°C)\n", temperature);
    } else {
        printf("  Hot\n");
    }

    /* Single-statement if doesn't need braces, but it's safer to always use them.
     * The "dangling else" problem: else binds to the nearest if. */
    int x = 5;
    if (x > 0)
        if (x > 10)
            printf("  x > 10\n");
        else
            printf("  0 < x <= 10\n");  /* This else belongs to the inner if */

    /* ── switch / case ────────────────────────────────────────────────── */
    printf("\n--- switch / case ---\n");
    int day = 3;

    switch (day) {
    case 1:
        printf("  Monday\n");
        break;  /* Without break, execution "falls through" to the next case */
    case 2:
        printf("  Tuesday\n");
        break;
    case 3:
        printf("  Wednesday\n");
        break;
    case 4:
        printf("  Thursday\n");
        break;
    case 5:
        printf("  Friday\n");
        break;
    case 6:  /* Intentional fall-through: Saturday and Sunday share code */
    case 7:
        printf("  Weekend (day %d)\n", day);
        break;
    default:
        printf("  Invalid day\n");
        break;
    }

    /* Switch works only with integer types (int, char, enum).
     * You cannot switch on strings or floats. */
    char grade = 'B';
    switch (grade) {
    case 'A': printf("  Excellent\n"); break;
    case 'B': printf("  Good\n"); break;
    case 'C': printf("  Average\n"); break;
    default:  printf("  Below average\n"); break;
    }

    /* ── for loop ─────────────────────────────────────────────────────── */
    printf("\n--- for loop ---\n");

    /* Classic C89 style: declare loop variable before the loop */
    int i;
    for (i = 0; i < 5; i++) {
        printf("  i=%d", i);
    }
    printf("\n");

    /* C99 style: declare loop variable in the for statement.
     * The variable's scope is limited to the loop body. */
    for (int j = 10; j > 0; j -= 3) {
        printf("  j=%d", j);
    }
    printf("\n");

    /* All three parts of for(init; condition; update) are optional */
    int count = 0;
    for (;;) {  /* Infinite loop - must break out manually */
        if (count >= 3) break;
        printf("  infinite loop iteration %d\n", count);
        count++;
    }

    /* Multiple variables in a for loop using the comma operator */
    printf("  Two-variable loop: ");
    for (int lo = 0, hi = 4; lo < hi; lo++, hi--) {
        printf("[%d,%d] ", lo, hi);
    }
    printf("\n");

    /* ── while loop ───────────────────────────────────────────────────── */
    printf("\n--- while loop ---\n");

    /* while checks the condition BEFORE each iteration */
    int n = 1;
    while (n <= 16) {
        printf("  %d", n);
        n *= 2;  /* Powers of 2 */
    }
    printf("\n");

    /* If the condition is initially false, the body never executes */
    while (0) {
        printf("  This never prints\n");
    }

    /* ── do-while loop ────────────────────────────────────────────────── */
    printf("\n--- do-while loop ---\n");

    /* do-while checks the condition AFTER each iteration,
     * guaranteeing at least one execution */
    int input = 0;
    do {
        printf("  do-while iteration (input=%d)\n", input);
        input++;
    } while (input < 3);

    /* Useful pattern: input validation loop
     * do {
     *     printf("Enter a positive number: ");
     *     scanf("%d", &val);
     * } while (val <= 0);
     */

    /* ── break and continue ───────────────────────────────────────────── */
    printf("\n--- break and continue ---\n");

    /* break exits the innermost loop immediately */
    printf("  break demo: ");
    for (int k = 0; k < 10; k++) {
        if (k == 5) break;
        printf("%d ", k);
    }
    printf("(stopped at 5)\n");

    /* continue skips the rest of the current iteration */
    printf("  continue demo (skip evens): ");
    for (int k = 0; k < 10; k++) {
        if (k % 2 == 0) continue;  /* Skip even numbers */
        printf("%d ", k);
    }
    printf("\n");

    /* ── goto ─────────────────────────────────────────────────────────── */
    printf("\n--- goto ---\n");

    /*
     * goto is generally discouraged because it makes code harder to follow.
     * However, it has two legitimate uses in C:
     *   1. Breaking out of nested loops
     *   2. Centralized error cleanup in functions (very common in Linux kernel)
     */

    /* Use case 1: Breaking out of nested loops */
    printf("  Nested loop break with goto:\n");
    for (int row = 0; row < 5; row++) {
        for (int col = 0; col < 5; col++) {
            if (row == 2 && col == 3) {
                printf("  Found target at (%d,%d) - breaking out\n", row, col);
                goto done_searching;
            }
        }
    }
done_searching:

    /* Use case 2: Error cleanup pattern (pseudocode style) */
    /*
     * int function_with_resources(void) {
     *     FILE *f = fopen("file.txt", "r");
     *     if (!f) goto err_file;
     *
     *     char *buf = malloc(1024);
     *     if (!buf) goto err_malloc;
     *
     *     // ... do work ...
     *
     *     free(buf);
     *     fclose(f);
     *     return 0;
     *
     * err_malloc:
     *     fclose(f);
     * err_file:
     *     return -1;
     * }
     */
    printf("  (See source code for goto cleanup pattern)\n");

    /* ── Nested Loop Patterns ─────────────────────────────────────────── */
    printf("\n--- Nested Loop Pattern ---\n");

    /* Print a small multiplication table */
    printf("     ");
    for (int c = 1; c <= 5; c++) printf("%4d", c);
    printf("\n     ");
    for (int c = 1; c <= 5; c++) printf("----");
    printf("\n");

    for (int r = 1; r <= 5; r++) {
        printf("  %d |", r);
        for (int c = 1; c <= 5; c++) {
            printf("%4d", r * c);
        }
        printf("\n");
    }

    printf("\n");
    return EXIT_SUCCESS;
}
