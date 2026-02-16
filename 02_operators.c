/*
 * 02_operators.c - Operators in C
 *
 * Topics covered:
 *   - Arithmetic operators (+, -, *, /, %)
 *   - Relational and equality operators
 *   - Logical operators (&&, ||, !)
 *   - Assignment operators (=, +=, -=, etc.)
 *   - Increment/decrement (prefix vs postfix)
 *   - Ternary (conditional) operator
 *   - Comma operator
 *   - sizeof operator
 *   - Operator precedence and associativity
 *
 * Compile: gcc -Wall -Wextra -o 02_operators 02_operators.c
 */

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    printf("=== 02: Operators ===\n\n");

    /* ── Arithmetic Operators ─────────────────────────────────────────── */
    printf("--- Arithmetic ---\n");
    int a = 17, b = 5;
    printf("  %d + %d = %d\n", a, b, a + b);
    printf("  %d - %d = %d\n", a, b, a - b);
    printf("  %d * %d = %d\n", a, b, a * b);
    printf("  %d / %d = %d (integer division truncates)\n", a, b, a / b);
    printf("  %d %% %d = %d (modulo/remainder)\n", a, b, a % b);

    /* Division by zero is undefined behavior for integers.
     * For floats, it produces inf or nan. */
    double fa = 17.0, fb = 0.0;
    printf("  %.1f / %.1f = %f (float division by zero = inf)\n", fa, fb, fa / fb);

    /* Negative modulo: the sign of the result is implementation-defined in C89,
     * but in C99+ it follows the sign of the dividend */
    printf("  -17 %% 5 = %d (sign follows dividend in C99+)\n", -17 % 5);

    /* ── Relational & Equality Operators ──────────────────────────────── */
    printf("\n--- Relational & Equality ---\n");
    int x = 10, y = 20;
    printf("  %d == %d : %d\n", x, y, x == y);  /* 0 (false) */
    printf("  %d != %d : %d\n", x, y, x != y);  /* 1 (true) */
    printf("  %d <  %d : %d\n", x, y, x < y);
    printf("  %d >  %d : %d\n", x, y, x > y);
    printf("  %d <= %d : %d\n", x, y, x <= y);
    printf("  %d >= %d : %d\n", x, y, x >= y);

    /* Common bug: using = instead of == in conditions.
     * if (x = 5) assigns 5 to x and evaluates as true (non-zero). */

    /* ── Logical Operators ────────────────────────────────────────────── */
    printf("\n--- Logical ---\n");
    int t = 1, f = 0;

    /* && and || use short-circuit evaluation:
     * - (A && B): if A is false, B is never evaluated
     * - (A || B): if A is true, B is never evaluated */
    printf("  %d && %d = %d\n", t, f, t && f);
    printf("  %d || %d = %d\n", t, f, t || f);
    printf("  !%d = %d\n", t, !t);
    printf("  !%d = %d\n", f, !f);

    /* Short-circuit demonstration */
    int counter = 0;
    int result = (0 && ++counter);  /* counter is NOT incremented */
    printf("  Short-circuit: (0 && ++counter) -> counter=%d (not incremented)\n", counter);
    (void)result;

    /* ── Assignment Operators ─────────────────────────────────────────── */
    printf("\n--- Assignment ---\n");
    int v = 100;
    printf("  v = %d\n", v);
    v += 10;  printf("  v += 10 -> %d\n", v);
    v -= 5;   printf("  v -= 5  -> %d\n", v);
    v *= 2;   printf("  v *= 2  -> %d\n", v);
    v /= 3;   printf("  v /= 3  -> %d\n", v);
    v %= 13;  printf("  v %%= 13 -> %d\n", v);

    /* Bitwise assignment operators (covered in detail in 12_bitwise_ops.c) */
    v = 0xFF;
    v &= 0x0F;  printf("  0xFF &= 0x0F -> 0x%02X\n", v);
    v |= 0xA0;  printf("  0x0F |= 0xA0 -> 0x%02X\n", v);
    v ^= 0xFF;  printf("  0xAF ^= 0xFF -> 0x%02X\n", v);
    v <<= 4;    printf("  0x50 <<= 4   -> 0x%02X\n", v);
    v >>= 2;    printf("  >>= 2        -> 0x%02X\n", v);

    /* ── Increment / Decrement ────────────────────────────────────────── */
    printf("\n--- Increment / Decrement ---\n");
    int n = 5;

    /* Prefix: increment first, then use the value */
    printf("  n = %d\n", n);
    printf("  ++n = %d (prefix: increment, then return)\n", ++n);

    /* Postfix: use the value first, then increment */
    printf("  n++ = %d (postfix: return, then increment)\n", n++);
    printf("  n is now %d\n", n);

    /* Same logic applies to -- (decrement) */
    printf("  --n = %d\n", --n);
    printf("  n-- = %d\n", n--);
    printf("  n is now %d\n", n);

    /* WARNING: Modifying a variable more than once between sequence points
     * is undefined behavior. Never write: i = i++ + ++i; */

    /* ── Ternary (Conditional) Operator ───────────────────────────────── */
    printf("\n--- Ternary Operator ---\n");
    int age = 20;
    /* condition ? value_if_true : value_if_false */
    const char *status = (age >= 18) ? "adult" : "minor";
    printf("  Age %d -> %s\n", age, status);

    /* Can be nested, but readability suffers quickly */
    int score = 75;
    char grade = (score >= 90) ? 'A' :
                 (score >= 80) ? 'B' :
                 (score >= 70) ? 'C' :
                 (score >= 60) ? 'D' : 'F';
    printf("  Score %d -> Grade %c\n", score, grade);

    /* ── Comma Operator ───────────────────────────────────────────────── */
    printf("\n--- Comma Operator ---\n");
    /* The comma operator evaluates left-to-right and returns the rightmost value.
     * Most commonly seen in for-loop expressions. */
    int p, q;
    p = (q = 3, q + 2);  /* q gets 3, then p gets q+2 = 5 */
    printf("  p = (q = 3, q + 2) -> p=%d, q=%d\n", p, q);

    /* Practical use in for loops */
    printf("  for(i=0, j=10; ...): ");
    for (int i = 0, j = 10; i < j; i++, j--) {
        printf("(%d,%d) ", i, j);
    }
    printf("\n");

    /* ── sizeof Operator ──────────────────────────────────────────────── */
    printf("\n--- sizeof Operator ---\n");
    /* sizeof is a compile-time operator (except for VLAs).
     * It returns the size in bytes as a size_t value. */
    printf("  sizeof(char)      = %zu\n", sizeof(char));    /* Always 1 */
    printf("  sizeof(int)       = %zu\n", sizeof(int));
    printf("  sizeof(long)      = %zu\n", sizeof(long));
    printf("  sizeof(long long) = %zu\n", sizeof(long long));
    printf("  sizeof(float)     = %zu\n", sizeof(float));
    printf("  sizeof(double)    = %zu\n", sizeof(double));
    printf("  sizeof(void *)    = %zu\n", sizeof(void *));

    /* sizeof on arrays gives total byte size, not element count */
    int arr[10];
    printf("  sizeof(arr[10])   = %zu bytes (%zu elements)\n",
           sizeof(arr), sizeof(arr) / sizeof(arr[0]));

    /* ── Operator Precedence (highest to lowest, simplified) ──────────── */
    printf("\n--- Precedence Demo ---\n");
    /*
     * Key precedence levels (high to low):
     *   1. () [] -> .                  (postfix)
     *   2. ! ~ ++ -- + - * & sizeof   (unary/prefix)
     *   3. * / %%                      (multiplicative)
     *   4. + -                         (additive)
     *   5. << >>                       (shift)
     *   6. < <= > >=                   (relational)
     *   7. == !=                       (equality)
     *   8. &                           (bitwise AND)
     *   9. ^                           (bitwise XOR)
     *  10. |                           (bitwise OR)
     *  11. &&                          (logical AND)
     *  12. ||                          (logical OR)
     *  13. ?:                          (ternary)
     *  14. = += -= etc.               (assignment)
     *  15. ,                           (comma)
     *
     * When in doubt, use parentheses for clarity.
     */
    int r = 2 + 3 * 4;    /* 14, not 20: * has higher precedence than + */
    printf("  2 + 3 * 4 = %d (multiplication first)\n", r);

    r = (2 + 3) * 4;      /* 20: parentheses override precedence */
    printf("  (2 + 3) * 4 = %d (parentheses override)\n", r);

    /* A common pitfall: bitwise operators have LOWER precedence than comparison */
    int val = 5;
    /* if (val & 0x01 == 1) is parsed as if (val & (0x01 == 1)) -- probably not intended */
    printf("  val & 0x01 == 1 -> %d (WRONG: == binds tighter than &)\n", val & 0x01 == 1);
    printf("  (val & 0x01) == 1 -> %d (CORRECT)\n", (val & 0x01) == 1);

    printf("\n");
    return EXIT_SUCCESS;
}
