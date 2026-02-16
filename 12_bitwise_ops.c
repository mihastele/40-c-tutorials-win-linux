/*
 * 12_bitwise_ops.c - Bitwise Operations
 *
 * Topics covered:
 *   - AND (&), OR (|), XOR (^), NOT (~)
 *   - Left shift (<<) and right shift (>>)
 *   - Bitmasks: setting, clearing, toggling, checking bits
 *   - Practical bit manipulation tricks
 *   - Bit counting and power-of-two checks
 *   - Endianness detection
 *
 * Compile: gcc -Wall -Wextra -o 12_bitwise_ops 12_bitwise_ops.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

void print_bits(uint32_t value, int num_bits);
int count_set_bits(uint32_t n);
int is_power_of_two(uint32_t n);
uint32_t next_power_of_two(uint32_t n);
uint16_t swap_bytes_16(uint16_t val);
uint32_t swap_bytes_32(uint32_t val);

int main(void)
{
    printf("=== 12: Bitwise Operations ===\n\n");

    /* ── Basic Bitwise Operators ──────────────────────────────────────── */
    printf("--- Basic Operators ---\n");

    uint8_t a = 0b11001010;  /* 0xCA = 202 (GCC binary literal extension) */
    uint8_t b = 0b10110101;  /* 0xB5 = 181 */

    printf("  a     = "); print_bits(a, 8); printf(" (0x%02X)\n", a);
    printf("  b     = "); print_bits(b, 8); printf(" (0x%02X)\n", b);

    /* AND: both bits must be 1 */
    printf("  a & b = "); print_bits(a & b, 8); printf(" (0x%02X)\n", a & b);

    /* OR: at least one bit must be 1 */
    printf("  a | b = "); print_bits(a | b, 8); printf(" (0x%02X)\n", a | b);

    /* XOR: bits must differ */
    printf("  a ^ b = "); print_bits(a ^ b, 8); printf(" (0x%02X)\n", a ^ b);

    /* NOT: inverts all bits */
    printf("  ~a    = "); print_bits((uint8_t)~a, 8); printf(" (0x%02X)\n", (uint8_t)~a);

    /* ── Shift Operators ──────────────────────────────────────────────── */
    printf("\n--- Shift Operators ---\n");

    uint8_t val = 0b00010100;  /* 20 */
    printf("  val      = "); print_bits(val, 8); printf(" (%d)\n", val);

    /* Left shift: shifts bits left, fills with 0s. Equivalent to multiply by 2^n */
    printf("  val << 1 = "); print_bits(val << 1, 8); printf(" (%d = %d*2)\n",
           val << 1, val);
    printf("  val << 3 = "); print_bits(val << 3, 8); printf(" (%d = %d*8)\n",
           val << 3, val);

    /* Right shift: shifts bits right. For unsigned, fills with 0s.
     * Equivalent to integer divide by 2^n */
    printf("  val >> 1 = "); print_bits(val >> 1, 8); printf(" (%d = %d/2)\n",
           val >> 1, val);
    printf("  val >> 2 = "); print_bits(val >> 2, 8); printf(" (%d = %d/4)\n",
           val >> 2, val);

    /* WARNING: Right shift of signed negative numbers is implementation-defined.
     * It may be arithmetic (sign-extending) or logical (zero-filling). */
    int8_t neg = -4;
    printf("  -4 >> 1  = %d (arithmetic shift on most platforms)\n", neg >> 1);

    /* ── Bitmask Operations ───────────────────────────────────────────── */
    printf("\n--- Bitmask Operations ---\n");

    uint8_t flags = 0;
    printf("  Initial flags: "); print_bits(flags, 8); printf("\n");

    /* Set bit n: use OR with (1 << n) */
    #define BIT(n) (1U << (n))
    flags |= BIT(0);  /* Set bit 0 */
    flags |= BIT(3);  /* Set bit 3 */
    flags |= BIT(7);  /* Set bit 7 */
    printf("  After setting 0,3,7: "); print_bits(flags, 8); printf("\n");

    /* Clear bit n: use AND with inverted mask */
    flags &= ~BIT(3);  /* Clear bit 3 */
    printf("  After clearing 3:    "); print_bits(flags, 8); printf("\n");

    /* Toggle bit n: use XOR */
    flags ^= BIT(0);  /* Toggle bit 0 (was 1, becomes 0) */
    flags ^= BIT(4);  /* Toggle bit 4 (was 0, becomes 1) */
    printf("  After toggling 0,4:  "); print_bits(flags, 8); printf("\n");

    /* Check if bit n is set */
    for (int i = 7; i >= 0; i--) {
        if (flags & BIT(i)) {
            printf("  Bit %d is SET\n", i);
        }
    }

    /* Extract a range of bits: shift right then mask */
    uint32_t packet = 0xABCD1234;
    uint8_t byte2 = (packet >> 16) & 0xFF;  /* Extract byte at position 2 */
    printf("\n  Packet: 0x%08X, byte[2] = 0x%02X\n", packet, byte2);

    /* ── Practical Tricks ─────────────────────────────────────────────── */
    printf("\n--- Practical Tricks ---\n");

    /* Check if a number is even or odd */
    int num = 42;
    printf("  %d is %s (n & 1)\n", num, (num & 1) ? "odd" : "even");

    /* Multiply/divide by powers of 2 (faster than * and / on some platforms) */
    printf("  7 * 8 = %d (7 << 3)\n", 7 << 3);
    printf("  100 / 4 = %d (100 >> 2)\n", 100 >> 2);

    /* Swap two values without a temporary variable using XOR */
    int x = 42, y = 99;
    printf("  Before XOR swap: x=%d, y=%d\n", x, y);
    x ^= y;
    y ^= x;
    x ^= y;
    printf("  After XOR swap:  x=%d, y=%d\n", x, y);

    /* Check if power of two: n & (n-1) clears the lowest set bit */
    for (uint32_t n = 0; n <= 16; n++) {
        if (is_power_of_two(n)) {
            printf("  %u is a power of 2\n", n);
        }
    }

    /* Count set bits (population count) */
    printf("\n  Bit counts:\n");
    uint32_t test_vals[] = {0, 1, 7, 255, 0xFFFFFFFF};
    for (int i = 0; i < 5; i++) {
        printf("    popcount(0x%08X) = %d\n", test_vals[i], count_set_bits(test_vals[i]));
    }

    /* Round up to next power of 2 */
    printf("\n  Next power of 2:\n");
    uint32_t round_vals[] = {0, 1, 3, 5, 13, 100, 1000};
    for (int i = 0; i < 7; i++) {
        printf("    %u -> %u\n", round_vals[i], next_power_of_two(round_vals[i]));
    }

    /* ── Endianness ───────────────────────────────────────────────────── */
    printf("\n--- Endianness ---\n");

    /* Detect system endianness at runtime */
    uint32_t test = 0x01020304;
    uint8_t *bytes = (uint8_t *)&test;

    if (bytes[0] == 0x01) {
        printf("  System is BIG-endian (most significant byte first)\n");
    } else if (bytes[0] == 0x04) {
        printf("  System is LITTLE-endian (least significant byte first)\n");
    }

    printf("  0x01020304 in memory: %02X %02X %02X %02X\n",
           bytes[0], bytes[1], bytes[2], bytes[3]);

    /* Byte swapping for network byte order conversion */
    uint16_t host16 = 0x1234;
    uint32_t host32 = 0x12345678;
    printf("  swap_bytes_16(0x%04X) = 0x%04X\n", host16, swap_bytes_16(host16));
    printf("  swap_bytes_32(0x%08X) = 0x%08X\n", host32, swap_bytes_32(host32));

    printf("\n");
    return EXIT_SUCCESS;
}

/* ─── Helper Functions ────────────────────────────────────────────────────── */

void print_bits(uint32_t value, int num_bits)
{
    for (int i = num_bits - 1; i >= 0; i--) {
        putchar((value & (1U << i)) ? '1' : '0');
        if (i > 0 && i % 4 == 0) putchar('_');  /* Visual separator every 4 bits */
    }
}

/* Brian Kernighan's algorithm: clears the lowest set bit each iteration */
int count_set_bits(uint32_t n)
{
    int count = 0;
    while (n) {
        n &= (n - 1);  /* Clear lowest set bit */
        count++;
    }
    return count;
}

/* A power of 2 has exactly one bit set. n & (n-1) clears that bit. */
int is_power_of_two(uint32_t n)
{
    return n > 0 && (n & (n - 1)) == 0;
}

/* Round up to the next power of 2 by filling all bits below the highest set bit */
uint32_t next_power_of_two(uint32_t n)
{
    if (n == 0) return 1;
    n--;
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    return n + 1;
}

uint16_t swap_bytes_16(uint16_t val)
{
    return (val >> 8) | (val << 8);
}

uint32_t swap_bytes_32(uint32_t val)
{
    return ((val >> 24) & 0x000000FF) |
           ((val >> 8)  & 0x0000FF00) |
           ((val << 8)  & 0x00FF0000) |
           ((val << 24) & 0xFF000000);
}
