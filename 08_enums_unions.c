/*
 * 08_enums_unions.c - Enumerations, Unions, and Bit Fields
 *
 * Topics covered:
 *   - Enumerations: named integer constants
 *   - Unions: overlapping storage for different types
 *   - Tagged unions (discriminated unions)
 *   - Bit fields: packing data at the bit level
 *   - Practical examples of each
 *
 * Compile: gcc -Wall -Wextra -o 08_enums_unions 08_enums_unions.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

/* ─── Enumerations ────────────────────────────────────────────────────────── */

/* By default, enum values start at 0 and increment by 1 */
enum Direction {
    NORTH,   /* 0 */
    EAST,    /* 1 */
    SOUTH,   /* 2 */
    WEST     /* 3 */
};

/* You can assign explicit values; subsequent values auto-increment from there */
enum HttpStatus {
    HTTP_OK            = 200,
    HTTP_CREATED       = 201,
    HTTP_BAD_REQUEST   = 400,
    HTTP_NOT_FOUND     = 404,
    HTTP_SERVER_ERROR  = 500
};

/* Enums as bit flags - each value is a power of 2 */
enum Permission {
    PERM_READ    = 1 << 0,  /* 0x01 */
    PERM_WRITE   = 1 << 1,  /* 0x02 */
    PERM_EXECUTE = 1 << 2,  /* 0x04 */
    PERM_DELETE  = 1 << 3   /* 0x08 */
};

/* ─── Unions ──────────────────────────────────────────────────────────────── */

/*
 * A union stores all members in the SAME memory location.
 * Only one member is valid at a time.
 * The union's size equals the size of its largest member.
 */
union Data {
    int i;
    float f;
    char str[20];
};

/* ─── Tagged Union (Discriminated Union) ──────────────────────────────────── */

/*
 * A tagged union pairs a union with an enum "tag" that tracks which
 * member is currently active. This is the C equivalent of a sum type
 * or variant type found in other languages.
 */
enum ValueType {
    VAL_INT,
    VAL_FLOAT,
    VAL_STRING
};

typedef struct {
    enum ValueType type;  /* The "tag" */
    union {
        int int_val;
        double float_val;
        char str_val[64];
    } data;               /* Anonymous union member (or named) */
} Value;

void print_value(const Value *v);

/* ─── Bit Fields ──────────────────────────────────────────────────────────── */

/*
 * Bit fields let you specify the exact number of bits for struct members.
 * Useful for hardware registers, protocol headers, and compact data.
 */
struct PacketHeader {
    unsigned int version  : 4;   /* 4 bits: values 0-15 */
    unsigned int type     : 4;   /* 4 bits */
    unsigned int flags    : 8;   /* 8 bits */
    unsigned int length   : 16;  /* 16 bits */
};
/* Total: 32 bits = 4 bytes (assuming no extra padding) */

/* TCP flags as bit fields */
struct TcpFlags {
    uint8_t fin : 1;
    uint8_t syn : 1;
    uint8_t rst : 1;
    uint8_t psh : 1;
    uint8_t ack : 1;
    uint8_t urg : 1;
    uint8_t ece : 1;
    uint8_t cwr : 1;
};

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 08: Enums, Unions, Bit Fields ===\n\n");

    /* ── Enum Usage ───────────────────────────────────────────────────── */
    printf("--- Enumerations ---\n");

    enum Direction dir = NORTH;
    printf("  NORTH=%d, EAST=%d, SOUTH=%d, WEST=%d\n",
           NORTH, EAST, SOUTH, WEST);

    /* Enums are just ints - the compiler doesn't enforce type safety */
    dir = 42;  /* Valid C, but logically wrong. No compiler error. */
    printf("  dir = %d (enums are just ints, no type safety)\n", dir);
    (void)dir;

    /* Enum as HTTP status */
    enum HttpStatus status = HTTP_NOT_FOUND;
    printf("  HTTP status: %d\n", status);

    /* Enum as bit flags - combine with bitwise OR */
    unsigned int perms = PERM_READ | PERM_WRITE;
    printf("  Permissions: 0x%02X (read+write)\n", perms);
    if (perms & PERM_READ)    printf("    - Can read\n");
    if (perms & PERM_WRITE)   printf("    - Can write\n");
    if (perms & PERM_EXECUTE) printf("    - Can execute\n");
    else                      printf("    - Cannot execute\n");

    /* sizeof enum is implementation-defined but usually sizeof(int) */
    printf("  sizeof(enum Direction) = %zu\n", sizeof(enum Direction));

    /* ── Union Usage ──────────────────────────────────────────────────── */
    printf("\n--- Unions ---\n");

    union Data d;
    printf("  sizeof(union Data) = %zu (size of largest member)\n", sizeof(d));

    /* Writing to one member and reading from another is technically
     * undefined behavior (except for type-punning with char).
     * However, it's commonly used and supported by most compilers. */
    d.i = 42;
    printf("  d.i = %d\n", d.i);

    d.f = 3.14f;
    printf("  d.f = %.2f\n", d.f);
    printf("  d.i = %d (garbage - float overwrote the int)\n", d.i);

    strcpy(d.str, "Hello");
    printf("  d.str = \"%s\"\n", d.str);
    printf("  d.i = %d (garbage - string overwrote everything)\n", d.i);

    /* Type punning: viewing the same bits as different types.
     * This is how you can inspect the IEEE 754 representation of a float. */
    union {
        float f;
        uint32_t bits;
    } fp;
    fp.f = -1.5f;
    printf("\n  Type punning: float %.2f = 0x%08X in IEEE 754\n", fp.f, fp.bits);

    /* ── Tagged Union ─────────────────────────────────────────────────── */
    printf("\n--- Tagged Union ---\n");

    Value values[3];

    values[0].type = VAL_INT;
    values[0].data.int_val = 42;

    values[1].type = VAL_FLOAT;
    values[1].data.float_val = 3.14159;

    values[2].type = VAL_STRING;
    strncpy(values[2].data.str_val, "Hello, tagged union!", 63);
    values[2].data.str_val[63] = '\0';

    for (int i = 0; i < 3; i++) {
        printf("  values[%d]: ", i);
        print_value(&values[i]);
    }

    /* ── Bit Fields ───────────────────────────────────────────────────── */
    printf("\n--- Bit Fields ---\n");

    struct PacketHeader hdr = {
        .version = 4,
        .type = 1,
        .flags = 0xFF,
        .length = 1024
    };

    printf("  PacketHeader: version=%u, type=%u, flags=0x%02X, length=%u\n",
           hdr.version, hdr.type, hdr.flags, hdr.length);
    printf("  sizeof(PacketHeader) = %zu bytes\n", sizeof(hdr));

    /* Bit fields cannot exceed their specified width */
    hdr.version = 15;  /* Max for 4 bits */
    /* hdr.version = 16; would overflow (only 4 bits available) */

    /* TCP flags */
    struct TcpFlags tcp = {.syn = 1, .ack = 0};
    printf("  TCP SYN packet: syn=%d, ack=%d, fin=%d\n",
           tcp.syn, tcp.ack, tcp.fin);

    tcp.ack = 1;
    printf("  TCP SYN-ACK:    syn=%d, ack=%d\n", tcp.syn, tcp.ack);

    printf("  sizeof(TcpFlags) = %zu byte(s)\n", sizeof(struct TcpFlags));

    /* WARNING: Bit field layout (ordering, padding) is implementation-defined.
     * Don't use bit fields for portable binary protocols - use explicit
     * bit manipulation with shifts and masks instead (see 12_bitwise_ops.c). */

    /* ── Anonymous Unions and Structs (C11) ────────────────────────────── */
    printf("\n--- Anonymous Union (C11) ---\n");

    struct Shape {
        enum { SHAPE_CIRCLE, SHAPE_RECT } type;
        union {
            struct { double radius; };                  /* Anonymous struct */
            struct { double width; double height; };    /* Anonymous struct */
        };  /* Anonymous union - members accessed directly */
    };

    struct Shape circle = {.type = SHAPE_CIRCLE, .radius = 5.0};
    struct Shape rect = {.type = SHAPE_RECT, .width = 3.0, .height = 4.0};

    printf("  Circle: radius=%.1f\n", circle.radius);
    printf("  Rectangle: %.1f x %.1f\n", rect.width, rect.height);

    printf("\n");
    return EXIT_SUCCESS;
}

/* ─── Function Definitions ────────────────────────────────────────────────── */

void print_value(const Value *v)
{
    switch (v->type) {
    case VAL_INT:
        printf("int(%d)\n", v->data.int_val);
        break;
    case VAL_FLOAT:
        printf("float(%.5f)\n", v->data.float_val);
        break;
    case VAL_STRING:
        printf("string(\"%s\")\n", v->data.str_val);
        break;
    }
}
