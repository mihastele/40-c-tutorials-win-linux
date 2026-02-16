/*
 * 01_basics.c - Introduction to C Programming
 *
 * Topics covered:
 *   - The main() function and program entry point
 *   - Basic data types (int, float, double, char)
 *   - Fixed-width integer types from <stdint.h>
 *   - printf() formatting and scanf() input
 *   - Type sizes and limits
 *   - Type casting (implicit and explicit)
 *   - Constants and literals
 *
 * Compile: gcc -Wall -Wextra -o 01_basics 01_basics.c
 */

#include <stdio.h>      /* printf, scanf, puts */
#include <stdint.h>     /* int8_t, uint32_t, etc. - fixed-width integers */
#include <limits.h>     /* INT_MAX, CHAR_BIT, etc. */
#include <float.h>      /* FLT_MAX, DBL_EPSILON, etc. */
#include <stdbool.h>    /* bool, true, false (C99+) */
#include <stdlib.h>     /* EXIT_SUCCESS */

/* Function prototypes - declaring functions before main() so the compiler
 * knows their signatures. Definitions appear below main(). */
void demo_basic_types(void);
void demo_fixed_width_types(void);
void demo_printf_formatting(void);
void demo_scanf_input(void);
void demo_type_casting(void);
void demo_constants(void);

/* ─── Program Entry Point ─────────────────────────────────────────────────── */

/*
 * main() is where every C program begins execution.
 * argc = argument count, argv = argument vector (command-line args).
 * Returns 0 (or EXIT_SUCCESS) to indicate success to the OS.
 */
int main(int argc, char *argv[])
{
    /* argc and argv are available even if unused; we silence warnings here */
    (void)argc;
    (void)argv;

    printf("=== 01: C Basics ===\n\n");

    demo_basic_types();
    demo_fixed_width_types();
    demo_printf_formatting();
    demo_type_casting();
    demo_constants();

    /* Uncomment to test interactive input: */
    /* demo_scanf_input(); */

    return EXIT_SUCCESS;
}

/* ─── Basic Data Types ────────────────────────────────────────────────────── */

void demo_basic_types(void)
{
    printf("--- Basic Data Types ---\n");

    /* Integer types - size varies by platform, but has guaranteed minimums */
    char c = 'A';                /* At least 8 bits. May be signed or unsigned. */
    short s = 32000;             /* At least 16 bits */
    int i = 2147483647;          /* At least 16 bits, usually 32 on modern systems */
    long l = 2147483647L;        /* At least 32 bits */
    long long ll = 9223372036854775807LL;  /* At least 64 bits (C99+) */

    /* Unsigned variants - cannot hold negative values, but double the positive range */
    unsigned int ui = 4294967295U;
    unsigned char uc = 255;

    /* Floating-point types */
    float f = 3.14f;             /* Single precision (~7 decimal digits) */
    double d = 3.141592653589793; /* Double precision (~15 decimal digits) */
    long double ld = 3.14159265358979323846L; /* Extended precision (platform-dependent) */

    /* Boolean type (C99+ with stdbool.h) */
    bool flag = true;

    /* Print sizes of each type using sizeof operator.
     * sizeof returns size_t, which is printed with %zu */
    printf("  char:        '%c' (value=%d, size=%zu byte)\n", c, c, sizeof(c));
    printf("  short:       %hd  (size=%zu bytes)\n", s, sizeof(s));
    printf("  int:         %d  (size=%zu bytes)\n", i, sizeof(i));
    printf("  long:        %ld  (size=%zu bytes)\n", l, sizeof(l));
    printf("  long long:   %lld  (size=%zu bytes)\n", ll, sizeof(ll));
    printf("  unsigned int: %u  (size=%zu bytes)\n", ui, sizeof(ui));
    printf("  unsigned char: %u  (size=%zu bytes)\n", uc, sizeof(uc));
    printf("  float:       %f  (size=%zu bytes)\n", f, sizeof(f));
    printf("  double:      %.15f  (size=%zu bytes)\n", d, sizeof(d));
    printf("  long double: %.18Lf  (size=%zu bytes)\n", ld, sizeof(ld));
    printf("  bool:        %d  (size=%zu byte)\n", flag, sizeof(flag));

    /* Platform limits from <limits.h> and <float.h> */
    printf("\n  CHAR_BIT  = %d (bits per byte)\n", CHAR_BIT);
    printf("  INT_MAX   = %d\n", INT_MAX);
    printf("  INT_MIN   = %d\n", INT_MIN);
    printf("  UINT_MAX  = %u\n", UINT_MAX);
    printf("  FLT_MAX   = %e\n", FLT_MAX);
    printf("  DBL_EPSILON = %e\n", DBL_EPSILON);
    printf("\n");
}

/* ─── Fixed-Width Integer Types ───────────────────────────────────────────── */

void demo_fixed_width_types(void)
{
    printf("--- Fixed-Width Integer Types (stdint.h) ---\n");

    /*
     * When you need exact sizes (e.g., for binary protocols, hardware registers),
     * use the fixed-width types from <stdint.h>.
     */
    int8_t   i8  = -128;          /* Exactly 8 bits, signed */
    uint8_t  u8  = 255;           /* Exactly 8 bits, unsigned */
    int16_t  i16 = -32768;        /* Exactly 16 bits, signed */
    uint16_t u16 = 65535;         /* Exactly 16 bits, unsigned */
    int32_t  i32 = -2147483647;   /* Exactly 32 bits, signed */
    uint32_t u32 = 4294967295U;   /* Exactly 32 bits, unsigned */
    int64_t  i64 = -1;            /* Exactly 64 bits, signed */
    uint64_t u64 = UINT64_MAX;    /* Exactly 64 bits, unsigned */

    /* Use PRI macros from <inttypes.h> for portable printf format specifiers,
     * but for simplicity we use standard specifiers here since we know our platform */
    printf("  int8_t:   %d\n", i8);
    printf("  uint8_t:  %u\n", u8);
    printf("  int16_t:  %d\n", i16);
    printf("  uint16_t: %u\n", u16);
    printf("  int32_t:  %d\n", i32);
    printf("  uint32_t: %u\n", u32);
    printf("  int64_t:  %ld\n", (long)i64);
    printf("  uint64_t: %lu\n", (unsigned long)u64);

    /* size_t: unsigned type for sizes and array indices.
     * ptrdiff_t: signed type for pointer differences. */
    size_t sz = sizeof(int);
    printf("  size_t (sizeof int): %zu\n\n", sz);
}

/* ─── printf Formatting ───────────────────────────────────────────────────── */

void demo_printf_formatting(void)
{
    printf("--- printf Formatting ---\n");

    int num = 42;
    double pi = 3.14159265358979;

    /* Width and alignment */
    printf("  Right-aligned (width 10): [%10d]\n", num);
    printf("  Left-aligned  (width 10): [%-10d]\n", num);
    printf("  Zero-padded   (width 10): [%010d]\n", num);

    /* Floating-point precision */
    printf("  Default float:   %f\n", pi);
    printf("  2 decimal places: %.2f\n", pi);
    printf("  Scientific:      %e\n", pi);
    printf("  Shortest repr:   %g\n", pi);

    /* Integer bases */
    printf("  Decimal:     %d\n", num);
    printf("  Octal:       %o (prefix: 0%o)\n", num, num);
    printf("  Hexadecimal: %x (prefix: 0x%x)\n", num, num);
    printf("  Hex (upper): %X (prefix: 0X%X)\n", num, num);

    /* Characters and strings */
    printf("  Character: %c\n", 'Z');
    printf("  String:    %s\n", "Hello, C!");
    printf("  Truncated: %.5s\n", "Hello, World!");  /* Only first 5 chars */

    /* The %n specifier writes the number of characters printed so far
     * into an int*. It's a security risk if misused, so just be aware of it. */

    /* Literal percent sign */
    printf("  Literal %%: 100%%\n\n");
}

/* ─── scanf Input ─────────────────────────────────────────────────────────── */

void demo_scanf_input(void)
{
    printf("--- scanf Input ---\n");

    int age;
    char name[64];

    /*
     * scanf reads formatted input from stdin.
     * Always check the return value - it returns the number of items
     * successfully matched and assigned.
     *
     * WARNING: %s without a width limit is a buffer overflow vulnerability.
     * Always use a width specifier like %63s (one less than buffer size for '\0').
     */
    printf("  Enter your name: ");
    if (scanf("%63s", name) != 1) {
        printf("  Failed to read name.\n");
        return;
    }

    printf("  Enter your age: ");
    if (scanf("%d", &age) != 1) {  /* &age: scanf needs a pointer to write into */
        printf("  Failed to read age.\n");
        return;
    }

    printf("  Hello %s, you are %d years old.\n\n", name, age);
}

/* ─── Type Casting ────────────────────────────────────────────────────────── */

void demo_type_casting(void)
{
    printf("--- Type Casting ---\n");

    /* Implicit conversion: the compiler automatically converts when types differ */
    int a = 5;
    double b = 2.0;
    double result = a + b;  /* 'a' is implicitly promoted to double */
    printf("  Implicit: %d + %.1f = %.1f\n", a, b, result);

    /* Integer division truncates toward zero */
    int x = 7, y = 2;
    printf("  Integer division: %d / %d = %d (truncated)\n", x, y, x / y);

    /* Explicit cast to get floating-point division */
    double precise = (double)x / y;
    printf("  Cast division:    %d / %d = %.1f\n", x, y, precise);

    /* Narrowing conversion - data loss is possible */
    int big = 100000;
    short small = (short)big;  /* May overflow if value exceeds short range */
    printf("  Narrowing: int %d -> short %hd (possible data loss!)\n", big, small);

    /* Unsigned/signed interaction - be careful with comparisons */
    unsigned int u = 1;
    int s = -1;
    /* This comparison is dangerous: s is implicitly converted to unsigned,
     * making -1 become a very large number (UINT_MAX) */
    if (u > (unsigned int)s) {
        printf("  Surprising: 1 > -1 is FALSE in unsigned comparison!\n");
    } else {
        printf("  Surprising: 1 > -1 is FALSE when -1 is treated as unsigned (%u)\n",
               (unsigned int)s);
    }
    printf("\n");
}

/* ─── Constants ───────────────────────────────────────────────────────────── */

void demo_constants(void)
{
    printf("--- Constants ---\n");

    /* #define creates a preprocessor macro - simple text replacement, no type safety */
    #define PI 3.14159265358979

    /* const creates a typed, read-only variable */
    const int MAX_ITEMS = 100;
    const char *greeting = "Hello";  /* Pointer to a string literal (immutable data) */

    /* enum constants - named integer values starting from 0 by default */
    enum Color { RED, GREEN, BLUE };
    enum Color favorite = GREEN;

    printf("  PI (macro):       %.15f\n", PI);
    printf("  MAX_ITEMS (const): %d\n", MAX_ITEMS);
    printf("  greeting:         %s\n", greeting);
    printf("  GREEN (enum):     %d\n", favorite);

    /* Integer literal suffixes */
    long big_l = 100000L;
    unsigned long big_ul = 100000UL;
    long long big_ll = 100000LL;
    printf("  long: %ld, unsigned long: %lu, long long: %lld\n",
           big_l, big_ul, big_ll);

    /* Escape sequences in character/string literals */
    printf("  Newline: \\n, Tab: \\t, Null: \\0, Backslash: \\\\\n");
    printf("  Hex char: \\x41 = '%c'\n", '\x41');  /* 'A' */
    printf("  Octal char: \\101 = '%c'\n", '\101'); /* 'A' */
    printf("\n");
}
