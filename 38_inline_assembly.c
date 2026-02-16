/*
 * 38_inline_assembly.c - Inline Assembly in C
 *
 * Topics covered:
 *   - GCC inline assembly syntax (AT&T style)
 *   - Basic asm statements
 *   - Extended asm with input/output operands
 *   - Clobber lists
 *   - CPUID instruction for CPU feature detection
 *   - Practical examples: RDTSC, atomic operations
 *   - When to use (and when NOT to use) inline assembly
 *
 * Compile: gcc -Wall -Wextra -o 38_inline_assembly 38_inline_assembly.c
 * Platform: x86/x86_64 Linux (GCC/Clang)
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

/* Only compile assembly examples on x86/x86_64 with GCC/Clang */
#if (defined(__x86_64__) || defined(__i386__)) && (defined(__GNUC__) || defined(__clang__))
#define HAS_X86_ASM 1
#else
#define HAS_X86_ASM 0
#endif

#if HAS_X86_ASM

/* ═══════════════════════════════════════════════════════════════════════════
 * GCC INLINE ASSEMBLY SYNTAX
 * ═══════════════════════════════════════════════════════════════════════════
 *
 * Basic syntax:
 *   asm("instruction");
 *   __asm__("instruction");  // Alternative keyword (avoids conflicts)
 *
 * Extended syntax:
 *   asm [volatile] (
 *       "assembly template"
 *       : output operands      // Optional
 *       : input operands       // Optional
 *       : clobber list          // Optional
 *   );
 *
 * AT&T syntax (GCC default):
 *   - Source on left, destination on right: movl %eax, %ebx (eax -> ebx)
 *   - Register names prefixed with %: %eax, %rax
 *   - Immediate values prefixed with $: $42
 *   - Size suffixes: b(byte), w(word/16), l(long/32), q(quad/64)
 *   - Memory: offset(%base, %index, scale) e.g., 8(%rbp)
 *
 * Operand constraints:
 *   "r" = any general-purpose register
 *   "a" = %eax/%rax
 *   "b" = %ebx/%rbx
 *   "c" = %ecx/%rcx
 *   "d" = %edx/%rdx
 *   "m" = memory operand
 *   "i" = immediate integer
 *   "=" = write-only output
 *   "+" = read-write output
 *   "&" = early-clobber (output written before all inputs consumed)
 */

/* ─── Basic Examples ──────────────────────────────────────────────────────── */

/* Simple addition using inline assembly */
int asm_add(int a, int b)
{
    int result;
    __asm__ (
        "addl %2, %0"          /* result = a + b */
        : "=r" (result)        /* Output: result in any register */
        : "0" (a), "r" (b)    /* Inputs: a in same reg as output, b in any reg */
    );
    return result;
}

/* Swap two values using XCHG instruction */
void asm_swap(int *a, int *b)
{
    __asm__ (
        "xchgl %0, %1"
        : "+r" (*a), "+r" (*b)  /* Both are read-write */
    );
}

/* ─── RDTSC: Read Time Stamp Counter ─────────────────────────────────────── */

/*
 * RDTSC reads the CPU's cycle counter. Useful for micro-benchmarking.
 * Returns a 64-bit value in EDX:EAX (high:low).
 */
uint64_t rdtsc(void)
{
    uint32_t lo, hi;
    __asm__ __volatile__ (
        "rdtsc"
        : "=a" (lo), "=d" (hi)  /* EAX -> lo, EDX -> hi */
        :                         /* No inputs */
        :                         /* No clobbers */
    );
    return ((uint64_t)hi << 32) | lo;
}

/* RDTSCP: serializing version (waits for prior instructions to complete) */
uint64_t rdtscp(void)
{
    uint32_t lo, hi, aux;
    __asm__ __volatile__ (
        "rdtscp"
        : "=a" (lo), "=d" (hi), "=c" (aux)
    );
    (void)aux;
    return ((uint64_t)hi << 32) | lo;
}

/* ─── CPUID: CPU Feature Detection ───────────────────────────────────────── */

typedef struct {
    uint32_t eax, ebx, ecx, edx;
} CpuidResult;

CpuidResult cpuid(uint32_t leaf, uint32_t subleaf)
{
    CpuidResult r;
    __asm__ __volatile__ (
        "cpuid"
        : "=a" (r.eax), "=b" (r.ebx), "=c" (r.ecx), "=d" (r.edx)
        : "a" (leaf), "c" (subleaf)
    );
    return r;
}

void print_cpu_info(void)
{
    /* Leaf 0: Vendor string */
    CpuidResult r = cpuid(0, 0);
    char vendor[13];
    memcpy(vendor + 0, &r.ebx, 4);
    memcpy(vendor + 4, &r.edx, 4);
    memcpy(vendor + 8, &r.ecx, 4);
    vendor[12] = '\0';
    printf("  CPU Vendor: %s\n", vendor);
    printf("  Max CPUID leaf: %u\n", r.eax);

    /* Leaf 1: Feature flags */
    r = cpuid(1, 0);
    printf("  SSE2:    %s\n", (r.edx & (1 << 26)) ? "yes" : "no");
    printf("  SSE4.1:  %s\n", (r.ecx & (1 << 19)) ? "yes" : "no");
    printf("  SSE4.2:  %s\n", (r.ecx & (1 << 20)) ? "yes" : "no");
    printf("  AVX:     %s\n", (r.ecx & (1 << 28)) ? "yes" : "no");
    printf("  AES-NI:  %s\n", (r.ecx & (1 << 25)) ? "yes" : "no");
    printf("  POPCNT:  %s\n", (r.ecx & (1 << 23)) ? "yes" : "no");

    /* Leaf 0x80000002-4: Brand string */
    char brand[49] = {0};
    for (uint32_t i = 0; i < 3; i++) {
        r = cpuid(0x80000002 + i, 0);
        memcpy(brand + i * 16 + 0,  &r.eax, 4);
        memcpy(brand + i * 16 + 4,  &r.ebx, 4);
        memcpy(brand + i * 16 + 8,  &r.ecx, 4);
        memcpy(brand + i * 16 + 12, &r.edx, 4);
    }
    brand[48] = '\0';
    printf("  CPU Brand: %s\n", brand);
}

/* ─── Atomic Compare-and-Swap ─────────────────────────────────────────────── */

/*
 * CAS (Compare-And-Swap) is the foundation of lock-free programming.
 * Atomically: if *ptr == expected, set *ptr = desired and return true.
 * Otherwise, set expected = *ptr and return false.
 */
int atomic_cas(volatile int *ptr, int expected, int desired)
{
    int result;
    __asm__ __volatile__ (
        "lock cmpxchgl %2, %1"
        : "=a" (result), "+m" (*ptr)
        : "r" (desired), "0" (expected)
        : "cc"  /* Clobbers condition codes (flags register) */
    );
    return result == expected;
}

/* Atomic fetch-and-add */
int atomic_fetch_add(volatile int *ptr, int val)
{
    __asm__ __volatile__ (
        "lock xaddl %0, %1"
        : "+r" (val), "+m" (*ptr)
        :
        : "cc"
    );
    return val;  /* Returns the OLD value */
}

/* ─── Bit Manipulation ────────────────────────────────────────────────────── */

/* Count leading zeros using BSR (Bit Scan Reverse) */
int count_leading_zeros(uint32_t val)
{
    if (val == 0) return 32;
    uint32_t result;
    __asm__ (
        "bsrl %1, %0"
        : "=r" (result)
        : "r" (val)
    );
    return 31 - (int)result;
}

/* Population count using POPCNT instruction (requires SSE4.2) */
int popcount_asm(uint32_t val)
{
    uint32_t result;
    __asm__ (
        "popcntl %1, %0"
        : "=r" (result)
        : "r" (val)
    );
    return (int)result;
}

#endif /* HAS_X86_ASM */

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 38: Inline Assembly ===\n\n");

#if HAS_X86_ASM

    /* ── Basic operations ─────────────────────────────────────────────── */
    printf("--- Basic Inline Assembly ---\n");
    printf("  asm_add(10, 20) = %d\n", asm_add(10, 20));

    int x = 42, y = 99;
    printf("  Before swap: x=%d, y=%d\n", x, y);
    asm_swap(&x, &y);
    printf("  After swap:  x=%d, y=%d\n", x, y);

    /* ── CPUID ────────────────────────────────────────────────────────── */
    printf("\n--- CPUID ---\n");
    print_cpu_info();

    /* ── RDTSC benchmarking ───────────────────────────────────────────── */
    printf("\n--- RDTSC Benchmarking ---\n");
    uint64_t start = rdtscp();

    /* Something to measure */
    volatile int sum = 0;
    for (int i = 0; i < 1000000; i++) sum += i;

    uint64_t end = rdtscp();
    printf("  1M additions: %lu cycles\n", (unsigned long)(end - start));
    printf("  (~%.1f cycles per iteration)\n", (double)(end - start) / 1000000.0);

    /* ── Atomic operations ────────────────────────────────────────────── */
    printf("\n--- Atomic Operations ---\n");
    volatile int counter = 0;

    int old = atomic_fetch_add(&counter, 5);
    printf("  fetch_add(&counter, 5): old=%d, new=%d\n", old, counter);

    int success = atomic_cas(&counter, 5, 10);
    printf("  CAS(&counter, 5, 10): %s, counter=%d\n",
           success ? "success" : "failed", counter);

    success = atomic_cas(&counter, 5, 20);
    printf("  CAS(&counter, 5, 20): %s, counter=%d\n",
           success ? "success" : "failed", counter);

    /* ── Bit manipulation ─────────────────────────────────────────────── */
    printf("\n--- Bit Manipulation ---\n");
    printf("  CLZ(1) = %d\n", count_leading_zeros(1));
    printf("  CLZ(256) = %d\n", count_leading_zeros(256));
    printf("  CLZ(0x80000000) = %d\n", count_leading_zeros(0x80000000));

    /* POPCNT may not be available on all CPUs */
    CpuidResult r = cpuid(1, 0);
    if (r.ecx & (1 << 23)) {
        printf("  POPCNT(0xFF) = %d\n", popcount_asm(0xFF));
        printf("  POPCNT(0xAAAAAAAA) = %d\n", popcount_asm(0xAAAAAAAA));
    } else {
        printf("  POPCNT not supported on this CPU\n");
    }

#else
    printf("  Inline assembly examples require x86/x86_64 with GCC or Clang.\n");
    printf("  This platform is not supported for the assembly demos.\n");
#endif

    /* ── When to use inline assembly ──────────────────────────────────── */
    printf("\n--- When to Use Inline Assembly ---\n");
    printf("  DO use for:\n");
    printf("    - CPU feature detection (CPUID)\n");
    printf("    - Precise cycle counting (RDTSC)\n");
    printf("    - Atomic operations not available in C11 <stdatomic.h>\n");
    printf("    - Accessing special CPU instructions (AES-NI, CRC32, etc.)\n");
    printf("    - OS kernel development (interrupt handling, context switching)\n");
    printf("\n");
    printf("  DON'T use for:\n");
    printf("    - General optimization (compilers are better at this)\n");
    printf("    - Portable code (assembly is architecture-specific)\n");
    printf("    - Anything that C or compiler intrinsics can do\n");
    printf("\n");
    printf("  Prefer compiler intrinsics when available:\n");
    printf("    __builtin_popcount(), __builtin_clz(), __builtin_ctz()\n");
    printf("    __sync_fetch_and_add(), __atomic_compare_exchange()\n");
    printf("    _mm_add_ps() (SSE), _mm256_add_ps() (AVX) via <immintrin.h>\n");

    printf("\n");
    return EXIT_SUCCESS;
}
