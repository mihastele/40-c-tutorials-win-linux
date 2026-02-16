/*
 * 07_structs.c - Structures in C
 *
 * Topics covered:
 *   - Declaring and initializing structs
 *   - Accessing members (dot and arrow operators)
 *   - Nested structs
 *   - typedef with structs
 *   - Struct padding and alignment
 *   - Flexible array members (C99)
 *   - Struct assignment and comparison
 *   - Passing structs to functions (by value and by pointer)
 *
 * Compile: gcc -Wall -Wextra -o 07_structs 07_structs.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>  /* offsetof */

/* ─── Struct Declarations ─────────────────────────────────────────────────── */

/* Basic struct: groups related data under one name */
struct Point {
    double x;
    double y;
};

/* typedef eliminates the need to write "struct" every time */
typedef struct {
    char name[64];
    int age;
    double gpa;
} Student;

/* Nested struct */
struct Address {
    char street[128];
    char city[64];
    char country[32];
    int zip;
};

typedef struct {
    char name[64];
    struct Address address;  /* Struct within a struct */
    int employee_id;
} Employee;

/* Struct with pointer members (self-referential for linked structures) */
typedef struct Node {
    int data;
    struct Node *next;  /* Must use "struct Node" here, not just "Node" */
} Node;

/* Flexible array member (C99): last member can be an unsized array.
 * The struct must be allocated with extra space for the array. */
typedef struct {
    int length;
    double values[];  /* Flexible array member - must be last */
} DynamicArray;

/* ─── Function Prototypes ─────────────────────────────────────────────────── */

void print_point(struct Point p);           /* Pass by value (copies the struct) */
void scale_point(struct Point *p, double s); /* Pass by pointer (modifies original) */
double distance(const struct Point *a, const struct Point *b);
void print_student(const Student *s);
void print_employee(const Employee *e);

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 07: Structs ===\n\n");

    /* ── Basic Struct Usage ───────────────────────────────────────────── */
    printf("--- Basic Struct ---\n");

    /* Initialization with designated initializers (C99) */
    struct Point p1 = {.x = 3.0, .y = 4.0};
    struct Point p2 = {1.0, 2.0};  /* Positional initialization */
    struct Point p3 = {0};         /* Zero-initialize all members */

    printf("  p1 = (%.1f, %.1f)\n", p1.x, p1.y);  /* Dot operator for member access */
    printf("  p2 = (%.1f, %.1f)\n", p2.x, p2.y);

    /* Struct assignment copies all members */
    p3 = p1;
    printf("  p3 = p1 -> (%.1f, %.1f)\n", p3.x, p3.y);

    /* Pass by value and by pointer */
    print_point(p1);
    scale_point(&p1, 2.0);
    printf("  After scale(2.0): ");
    print_point(p1);

    printf("  Distance p1-p2: %.2f\n", distance(&p1, &p2));

    /* ── Pointer to Struct (Arrow Operator) ───────────────────────────── */
    printf("\n--- Arrow Operator ---\n");

    struct Point *pp = &p2;
    /* Arrow operator (->) dereferences and accesses in one step.
     * pp->x is equivalent to (*pp).x */
    printf("  pp->x = %.1f (same as (*pp).x = %.1f)\n", pp->x, (*pp).x);
    pp->x = 99.0;
    printf("  After pp->x = 99: p2.x = %.1f\n", p2.x);

    /* ── typedef'd Struct ─────────────────────────────────────────────── */
    printf("\n--- typedef'd Struct ---\n");

    Student s1 = {.name = "Alice", .age = 20, .gpa = 3.8};
    Student s2 = {"Bob", 22, 3.5};  /* Positional init */
    print_student(&s1);
    print_student(&s2);

    /* ── Nested Structs ───────────────────────────────────────────────── */
    printf("\n--- Nested Structs ---\n");

    Employee emp = {
        .name = "Charlie",
        .employee_id = 1001,
        .address = {
            .street = "123 Main St",
            .city = "Springfield",
            .country = "USA",
            .zip = 62701
        }
    };
    print_employee(&emp);

    /* ── Struct Padding and Alignment ─────────────────────────────────── */
    printf("\n--- Struct Padding ---\n");

    /*
     * The compiler inserts padding bytes between members to satisfy
     * alignment requirements. This means sizeof(struct) may be larger
     * than the sum of sizeof(members).
     */
    struct Padded {
        char a;    /* 1 byte + 3 bytes padding (to align int) */
        int b;     /* 4 bytes */
        char c;    /* 1 byte + 3 bytes padding (to align struct to 4) */
    };

    struct Packed {
        int b;     /* 4 bytes */
        char a;    /* 1 byte */
        char c;    /* 1 byte + 2 bytes padding */
    };

    printf("  struct Padded: sizeof=%zu (char + pad + int + char + pad)\n",
           sizeof(struct Padded));
    printf("  struct Packed: sizeof=%zu (reordered for less padding)\n",
           sizeof(struct Packed));

    /* offsetof macro shows the byte offset of each member */
    printf("  Padded offsets: a=%zu, b=%zu, c=%zu\n",
           offsetof(struct Padded, a),
           offsetof(struct Padded, b),
           offsetof(struct Padded, c));

    /* GCC/Clang extension: __attribute__((packed)) removes all padding.
     * Use with caution: unaligned access can be slow or crash on some architectures. */
    struct __attribute__((packed)) NoPadding {
        char a;
        int b;
        char c;
    };
    printf("  NoPadding (packed): sizeof=%zu\n", sizeof(struct NoPadding));

    /* ── Flexible Array Members ───────────────────────────────────────── */
    printf("\n--- Flexible Array Member ---\n");

    int n = 5;
    /* Must use malloc: sizeof(DynamicArray) doesn't include the flexible array */
    DynamicArray *da = malloc(sizeof(DynamicArray) + n * sizeof(double));
    if (da) {
        da->length = n;
        for (int i = 0; i < n; i++) {
            da->values[i] = i * 1.5;
        }
        printf("  DynamicArray (length=%d): ", da->length);
        for (int i = 0; i < da->length; i++) {
            printf("%.1f ", da->values[i]);
        }
        printf("\n");
        free(da);
    }

    /* ── Self-Referential Struct (Linked List Preview) ────────────────── */
    printf("\n--- Self-Referential Struct ---\n");

    /* Building a tiny linked list on the stack for demonstration */
    Node n3 = {.data = 30, .next = NULL};
    Node n2 = {.data = 20, .next = &n3};
    Node n1 = {.data = 10, .next = &n2};

    printf("  Linked list: ");
    for (Node *current = &n1; current != NULL; current = current->next) {
        printf("%d -> ", current->data);
    }
    printf("NULL\n");

    /* ── Struct Comparison ────────────────────────────────────────────── */
    printf("\n--- Struct Comparison ---\n");
    /* C does not support == for structs. You must compare member by member
     * or use memcmp (but memcmp can give wrong results due to padding bytes). */
    struct Point pa = {1.0, 2.0};
    struct Point pb = {1.0, 2.0};
    if (pa.x == pb.x && pa.y == pb.y) {
        printf("  pa and pb are equal (member-by-member comparison)\n");
    }

    printf("\n");
    return EXIT_SUCCESS;
}

/* ─── Function Definitions ────────────────────────────────────────────────── */

/* Receives a COPY of the struct - modifications don't affect the original */
void print_point(struct Point p)
{
    printf("  Point(%.1f, %.1f)\n", p.x, p.y);
}

/* Receives a POINTER - can modify the original struct */
void scale_point(struct Point *p, double s)
{
    p->x *= s;
    p->y *= s;
}

/* const pointer: promises not to modify the struct */
double distance(const struct Point *a, const struct Point *b)
{
    double dx = a->x - b->x;
    double dy = a->y - b->y;
    return dx * dx + dy * dy;  /* Squared distance (avoiding sqrt for simplicity) */
}

void print_student(const Student *s)
{
    printf("  Student: %s, age %d, GPA %.1f\n", s->name, s->age, s->gpa);
}

void print_employee(const Employee *e)
{
    printf("  Employee: %s (ID: %d)\n", e->name, e->employee_id);
    printf("    Address: %s, %s, %s %d\n",
           e->address.street, e->address.city,
           e->address.country, e->address.zip);
}
