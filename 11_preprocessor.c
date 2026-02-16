/*
 * 11_preprocessor.c - The C Preprocessor
 *
 * Topics covered:
 *   - #include and header search paths
 *   - #define: object-like and function-like macros
 *   - Macro pitfalls and how to avoid them
 *   - Stringification (#) and token pasting (##)
 *   - #if, #ifdef, #ifndef, #elif, #else, #endif
 *   - Include guards and #pragma once
 *   - Predefined macros (__FILE__, __LINE__, etc.)
 *   - X-macros pattern
 *   - _Generic (C11 type-generic selection)
 *
 * Compile: gcc -Wall -Wextra -o 11_preprocessor 11_preprocessor.c
 * See preprocessor output: gcc -E 11_preprocessor.c | less
 */

#include <stdio.h>
#include <stdlib.h>

/* ─── Object-Like Macros ──────────────────────────────────────────────────── */

/* Simple text replacement - no type checking, no scope */
#define MAX_BUFFER_SIZE 1024
#define PI 3.14159265358979
#define GREETING "Hello from a macro!"

/* Multi-line macro using backslash continuation */
#define LONG_MESSAGE "This is a very long " \
                     "message split across " \
                     "multiple lines"

/* ─── Function-Like Macros ────────────────────────────────────────────────── */

/* ALWAYS parenthesize macro parameters and the entire expression
 * to prevent operator precedence bugs */
#define SQUARE(x)    ((x) * (x))
#define MAX(a, b)    ((a) > (b) ? (a) : (b))
#define MIN(a, b)    ((a) < (b) ? (a) : (b))
#define ABS(x)       ((x) < 0 ? -(x) : (x))
#define SWAP(a, b, type) do { type _tmp = (a); (a) = (b); (b) = _tmp; } while(0)

/* Array element count - only works on actual arrays, not pointers */
#define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

/* ─── Stringification and Token Pasting ───────────────────────────────────── */

/* # turns a macro argument into a string literal */
#define STRINGIFY(x) #x
#define TO_STRING(x) STRINGIFY(x)  /* Two-level macro for expanding x first */

/* ## concatenates two tokens into one */
#define CONCAT(a, b) a##b
#define MAKE_VAR(prefix, num) prefix##_##num

/* ─── Conditional Compilation ─────────────────────────────────────────────── */

/* Define a platform flag for demonstration */
#define PLATFORM_LINUX 1
/* #define DEBUG 1 */

/* ─── X-Macro Pattern ────────────────────────────────────────────────────── */

/*
 * X-macros let you define a list once and generate multiple code constructs
 * from it (enum values, string tables, switch cases, etc.)
 */
#define COLOR_LIST \
    X(RED,    "Red")    \
    X(GREEN,  "Green")  \
    X(BLUE,   "Blue")   \
    X(YELLOW, "Yellow") \
    X(WHITE,  "White")

/* Generate the enum */
#define X(name, str) COLOR_##name,
enum Color { COLOR_LIST COLOR_COUNT };
#undef X

/* Generate the string table */
#define X(name, str) str,
static const char *color_names[] = { COLOR_LIST };
#undef X

/* ─── C11 _Generic ───────────────────────────────────────────────────────── */

/* _Generic provides compile-time type dispatch (like function overloading) */
#define type_name(x) _Generic((x), \
    int:          "int",           \
    float:        "float",        \
    double:       "double",       \
    char *:       "char *",       \
    const char *: "const char *", \
    default:      "unknown"       \
)

#define print_value(x) _Generic((x),          \
    int:          printf("%d", (x)),          \
    float:        printf("%.2f", (x)),        \
    double:       printf("%.4f", (x)),        \
    char *:       printf("\"%s\"", (x)),      \
    const char *: printf("\"%s\"", (x)),      \
    default:      printf("?")                 \
)

/* ─── Debug Macros ────────────────────────────────────────────────────────── */

/* Compile-time assertion (C11 has _Static_assert, but this works in C99) */
#define STATIC_ASSERT(cond, msg) typedef char static_assert_##msg[(cond) ? 1 : -1]

/* Debug logging macro that includes file and line information */
#ifdef DEBUG
    #define LOG_DEBUG(fmt, ...) \
        fprintf(stderr, "[DEBUG %s:%d] " fmt "\n", __FILE__, __LINE__, ##__VA_ARGS__)
#else
    #define LOG_DEBUG(fmt, ...) ((void)0)  /* Compiles to nothing in release */
#endif

/* Assert-like macro with message */
#define ASSERT_MSG(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "ASSERTION FAILED: %s\n  %s:%d: %s\n", \
                #cond, __FILE__, __LINE__, msg); \
        abort(); \
    } \
} while(0)

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 11: Preprocessor ===\n\n");

    /* ── Object-like macros ───────────────────────────────────────────── */
    printf("--- Object-Like Macros ---\n");
    printf("  MAX_BUFFER_SIZE = %d\n", MAX_BUFFER_SIZE);
    printf("  PI = %.15f\n", PI);
    printf("  GREETING = %s\n", GREETING);
    printf("  LONG_MESSAGE = %s\n", LONG_MESSAGE);

    /* ── Function-like macros ─────────────────────────────────────────── */
    printf("\n--- Function-Like Macros ---\n");
    printf("  SQUARE(5) = %d\n", SQUARE(5));
    printf("  MAX(10, 20) = %d\n", MAX(10, 20));
    printf("  MIN(10, 20) = %d\n", MIN(10, 20));
    printf("  ABS(-42) = %d\n", ABS(-42));

    /* Macro pitfall: SQUARE(x++) would increment x twice!
     * SQUARE(x++) expands to ((x++) * (x++)) - undefined behavior */
    printf("  WARNING: Never pass expressions with side effects to macros\n");

    /* SWAP macro using do-while(0) pattern */
    int a = 10, b = 20;
    printf("  Before SWAP: a=%d, b=%d\n", a, b);
    SWAP(a, b, int);
    printf("  After SWAP:  a=%d, b=%d\n", a, b);

    /* ARRAY_SIZE */
    int arr[] = {1, 2, 3, 4, 5, 6, 7};
    printf("  ARRAY_SIZE(arr) = %zu\n", ARRAY_SIZE(arr));

    /* ── Stringification and Token Pasting ─────────────────────────────── */
    printf("\n--- Stringification & Token Pasting ---\n");
    printf("  STRINGIFY(hello) = \"%s\"\n", STRINGIFY(hello));

    /* Two-level stringification expands macros first */
    #define VERSION 42
    printf("  TO_STRING(VERSION) = \"%s\" (expanded)\n", TO_STRING(VERSION));
    printf("  STRINGIFY(VERSION) = \"%s\" (not expanded)\n", STRINGIFY(VERSION));

    /* Token pasting creates new identifiers */
    int CONCAT(my, var) = 100;  /* Creates: int myvar = 100; */
    printf("  CONCAT(my, var) = %d\n", myvar);

    int MAKE_VAR(count, 1) = 42;  /* Creates: int count_1 = 42; */
    printf("  MAKE_VAR(count, 1) = %d\n", count_1);

    /* ── Conditional Compilation ──────────────────────────────────────── */
    printf("\n--- Conditional Compilation ---\n");

    #if PLATFORM_LINUX
        printf("  Compiled for Linux\n");
    #elif defined(_WIN32)
        printf("  Compiled for Windows\n");
    #else
        printf("  Unknown platform\n");
    #endif

    #ifdef DEBUG
        printf("  Debug mode is ON\n");
    #else
        printf("  Debug mode is OFF (define DEBUG to enable)\n");
    #endif

    /* You can also use -DDEBUG on the command line:
     * gcc -DDEBUG -o 11_preprocessor 11_preprocessor.c */

    LOG_DEBUG("This only appears in debug builds");

    /* ── Predefined Macros ────────────────────────────────────────────── */
    printf("\n--- Predefined Macros ---\n");
    printf("  __FILE__    = %s\n", __FILE__);
    printf("  __LINE__    = %d\n", __LINE__);
    printf("  __DATE__    = %s\n", __DATE__);
    printf("  __TIME__    = %s\n", __TIME__);
    printf("  __func__    = %s\n", __func__);  /* C99: current function name */

    #ifdef __STDC_VERSION__
        printf("  __STDC_VERSION__ = %ldL", __STDC_VERSION__);
        #if __STDC_VERSION__ >= 201112L
            printf(" (C11 or later)\n");
        #elif __STDC_VERSION__ >= 199901L
            printf(" (C99)\n");
        #endif
    #endif

    #ifdef __GNUC__
        printf("  __GNUC__    = %d.%d.%d (GCC version)\n",
               __GNUC__, __GNUC_MINOR__, __GNUC_PATCHLEVEL__);
    #endif

    /* ── X-Macro Usage ────────────────────────────────────────────────── */
    printf("\n--- X-Macro Pattern ---\n");
    printf("  Color enum has %d values:\n", COLOR_COUNT);
    for (int i = 0; i < COLOR_COUNT; i++) {
        printf("    %d = %s\n", i, color_names[i]);
    }

    /* ── C11 _Generic ─────────────────────────────────────────────────── */
    printf("\n--- C11 _Generic ---\n");
    int iv = 42;
    float fv = 3.14f;
    double dv = 2.718;
    char *sv = "hello";

    printf("  type of iv: %s, value: ", type_name(iv));
    print_value(iv);
    printf("\n");

    printf("  type of fv: %s, value: ", type_name(fv));
    print_value(fv);
    printf("\n");

    printf("  type of dv: %s, value: ", type_name(dv));
    print_value(dv);
    printf("\n");

    printf("  type of sv: %s, value: ", type_name(sv));
    print_value(sv);
    printf("\n");

    /* ── Compile-time assertion ────────────────────────────────────────── */
    STATIC_ASSERT(sizeof(int) >= 4, int_must_be_at_least_4_bytes);
    STATIC_ASSERT(sizeof(void *) == 8, expecting_64bit_platform);
    printf("\n  Static assertions passed (compile-time checks)\n");

    printf("\n");
    return EXIT_SUCCESS;
}
