/*
 * 20_generic_void_ptr.c - Generic Programming with void*
 *
 * Topics covered:
 *   - void* as a generic pointer type
 *   - Building type-agnostic data structures
 *   - Generic swap, copy, and comparison functions
 *   - A generic dynamic array (vector) using void*
 *   - Type safety strategies and limitations
 *
 * Compile: gcc -Wall -Wextra -o 20_generic_void_ptr 20_generic_void_ptr.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

/* ─── Generic Utility Functions ───────────────────────────────────────────── */

/* Generic swap: works with any type by copying raw bytes */
void generic_swap(void *a, void *b, size_t size)
{
    unsigned char *pa = a, *pb = b;
    for (size_t i = 0; i < size; i++) {
        unsigned char tmp = pa[i];
        pa[i] = pb[i];
        pb[i] = tmp;
    }
}

/* Generic comparison function type */
typedef int (*CmpFunc)(const void *, const void *);

/* ─── Generic Dynamic Array ───────────────────────────────────────────────── */

/*
 * A type-agnostic resizable array. Stores elements as raw bytes.
 * The caller provides the element size at creation time and
 * comparison/print functions as needed.
 */
typedef struct {
    void *data;           /* Raw byte buffer */
    size_t elem_size;     /* Size of each element in bytes */
    size_t size;          /* Number of elements stored */
    size_t capacity;      /* Allocated capacity (in elements) */
} GenericVector;

GenericVector *gvec_create(size_t elem_size, size_t initial_cap)
{
    GenericVector *v = malloc(sizeof(GenericVector));
    if (!v) return NULL;

    v->data = malloc(elem_size * initial_cap);
    if (!v->data) { free(v); return NULL; }

    v->elem_size = elem_size;
    v->size = 0;
    v->capacity = initial_cap;
    return v;
}

/* Get a pointer to the element at index i */
void *gvec_at(const GenericVector *v, size_t i)
{
    return (char *)v->data + i * v->elem_size;
}

bool gvec_push(GenericVector *v, const void *elem)
{
    if (v->size >= v->capacity) {
        size_t new_cap = v->capacity * 2;
        void *new_data = realloc(v->data, new_cap * v->elem_size);
        if (!new_data) return false;
        v->data = new_data;
        v->capacity = new_cap;
    }
    memcpy(gvec_at(v, v->size), elem, v->elem_size);
    v->size++;
    return true;
}

bool gvec_pop(GenericVector *v, void *out)
{
    if (v->size == 0) return false;
    v->size--;
    if (out) memcpy(out, gvec_at(v, v->size), v->elem_size);
    return true;
}

void gvec_sort(GenericVector *v, CmpFunc cmp)
{
    qsort(v->data, v->size, v->elem_size, cmp);
}

/* Linear search returning index, or -1 if not found */
int gvec_find(const GenericVector *v, const void *target, CmpFunc cmp)
{
    for (size_t i = 0; i < v->size; i++) {
        if (cmp(gvec_at(v, i), target) == 0) return (int)i;
    }
    return -1;
}

void gvec_destroy(GenericVector *v)
{
    if (v) { free(v->data); free(v); }
}

/* ─── Comparators and Printers ────────────────────────────────────────────── */

int cmp_int(const void *a, const void *b)
{
    int ia = *(const int *)a, ib = *(const int *)b;
    return (ia > ib) - (ia < ib);
}

int cmp_double(const void *a, const void *b)
{
    double da = *(const double *)a, db = *(const double *)b;
    return (da > db) - (da < db);
}

/* For an array of char* (string pointers) */
int cmp_str_ptr(const void *a, const void *b)
{
    const char *sa = *(const char *const *)a;
    const char *sb = *(const char *const *)b;
    return strcmp(sa, sb);
}

typedef void (*PrintFunc)(const void *elem);

void print_int(const void *elem)    { printf("%d", *(const int *)elem); }
void print_double(const void *elem) { printf("%.2f", *(const double *)elem); }
void print_str(const void *elem)    { printf("\"%s\"", *(const char *const *)elem); }

void gvec_print(const GenericVector *v, PrintFunc print_elem)
{
    printf("[");
    for (size_t i = 0; i < v->size; i++) {
        if (i > 0) printf(", ");
        print_elem(gvec_at(v, i));
    }
    printf("] (size=%zu, cap=%zu)\n", v->size, v->capacity);
}

/* ─── Generic Linked List ─────────────────────────────────────────────────── */

typedef struct GNode {
    void *data;           /* Dynamically allocated copy of the element */
    struct GNode *next;
} GNode;

typedef struct {
    GNode *head;
    size_t elem_size;
    size_t size;
} GList;

GList *glist_create(size_t elem_size)
{
    GList *list = calloc(1, sizeof(GList));
    if (list) list->elem_size = elem_size;
    return list;
}

void glist_push_front(GList *list, const void *elem)
{
    GNode *node = malloc(sizeof(GNode));
    if (!node) return;
    node->data = malloc(list->elem_size);
    if (!node->data) { free(node); return; }
    memcpy(node->data, elem, list->elem_size);
    node->next = list->head;
    list->head = node;
    list->size++;
}

void glist_print(const GList *list, PrintFunc print_elem)
{
    for (GNode *n = list->head; n; n = n->next) {
        print_elem(n->data);
        printf(" -> ");
    }
    printf("NULL (size=%zu)\n", list->size);
}

void glist_destroy(GList *list)
{
    GNode *curr = list->head;
    while (curr) {
        GNode *next = curr->next;
        free(curr->data);
        free(curr);
        curr = next;
    }
    free(list);
}

/* ─── Type-Safe Wrapper Macros ────────────────────────────────────────────── */

/*
 * These macros provide some compile-time type checking on top of
 * the generic void* interface. This is a common C pattern.
 */
#define TYPED_VEC_PUSH(vec, val) do { \
    __typeof__(val) _tmp = (val);     \
    gvec_push((vec), &_tmp);          \
} while(0)

#define TYPED_VEC_AT(vec, index, type) \
    (*(type *)gvec_at((vec), (index)))

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 20: Generic Programming with void* ===\n\n");

    /* ── Generic swap ─────────────────────────────────────────────────── */
    printf("--- Generic Swap ---\n");

    int a = 10, b = 20;
    printf("  Before: a=%d, b=%d\n", a, b);
    generic_swap(&a, &b, sizeof(int));
    printf("  After:  a=%d, b=%d\n", a, b);

    double da = 1.5, db = 9.9;
    printf("  Before: da=%.1f, db=%.1f\n", da, db);
    generic_swap(&da, &db, sizeof(double));
    printf("  After:  da=%.1f, db=%.1f\n", da, db);

    /* ── Generic Vector with ints ─────────────────────────────────────── */
    printf("\n--- Generic Vector (int) ---\n");

    GenericVector *ivec = gvec_create(sizeof(int), 4);
    int vals[] = {42, 17, 8, 93, 55, 3, 71};
    for (int i = 0; i < 7; i++) {
        gvec_push(ivec, &vals[i]);
    }

    printf("  Unsorted: ");
    gvec_print(ivec, print_int);

    gvec_sort(ivec, cmp_int);
    printf("  Sorted:   ");
    gvec_print(ivec, print_int);

    int target = 55;
    int idx = gvec_find(ivec, &target, cmp_int);
    printf("  Find %d: index %d\n", target, idx);

    int popped;
    gvec_pop(ivec, &popped);
    printf("  Popped: %d\n", popped);
    printf("  After pop: ");
    gvec_print(ivec, print_int);

    gvec_destroy(ivec);

    /* ── Generic Vector with doubles ──────────────────────────────────── */
    printf("\n--- Generic Vector (double) ---\n");

    GenericVector *dvec = gvec_create(sizeof(double), 4);
    double dvals[] = {3.14, 2.72, 1.41, 1.73, 0.58};
    for (int i = 0; i < 5; i++) {
        gvec_push(dvec, &dvals[i]);
    }

    printf("  Unsorted: ");
    gvec_print(dvec, print_double);

    gvec_sort(dvec, cmp_double);
    printf("  Sorted:   ");
    gvec_print(dvec, print_double);

    gvec_destroy(dvec);

    /* ── Generic Vector with string pointers ──────────────────────────── */
    printf("\n--- Generic Vector (strings) ---\n");

    GenericVector *svec = gvec_create(sizeof(char *), 4);
    const char *words[] = {"banana", "apple", "cherry", "date"};
    for (int i = 0; i < 4; i++) {
        gvec_push(svec, &words[i]);
    }

    printf("  Unsorted: ");
    gvec_print(svec, print_str);

    gvec_sort(svec, cmp_str_ptr);
    printf("  Sorted:   ");
    gvec_print(svec, print_str);

    gvec_destroy(svec);

    /* ── Generic Linked List ──────────────────────────────────────────── */
    printf("\n--- Generic Linked List ---\n");

    GList *ilist = glist_create(sizeof(int));
    for (int i = 5; i >= 1; i--) {
        glist_push_front(ilist, &i);
    }
    printf("  Int list: ");
    glist_print(ilist, print_int);
    glist_destroy(ilist);

    GList *slist = glist_create(sizeof(char *));
    const char *names[] = {"Alice", "Bob", "Charlie"};
    for (int i = 2; i >= 0; i--) {
        glist_push_front(slist, &names[i]);
    }
    printf("  Str list: ");
    glist_print(slist, print_str);
    glist_destroy(slist);

    /* ── Type-Safe Wrapper Macros ─────────────────────────────────────── */
    printf("\n--- Type-Safe Wrappers ---\n");

    GenericVector *tvec = gvec_create(sizeof(int), 4);
    TYPED_VEC_PUSH(tvec, 100);
    TYPED_VEC_PUSH(tvec, 200);
    TYPED_VEC_PUSH(tvec, 300);

    printf("  tvec[0] = %d\n", TYPED_VEC_AT(tvec, 0, int));
    printf("  tvec[1] = %d\n", TYPED_VEC_AT(tvec, 1, int));
    printf("  tvec[2] = %d\n", TYPED_VEC_AT(tvec, 2, int));

    gvec_destroy(tvec);

    /* ── Limitations of void* generics ────────────────────────────────── */
    printf("\n--- Limitations ---\n");
    printf("  1. No compile-time type checking (wrong type = silent corruption)\n");
    printf("  2. Extra indirection and memcpy overhead\n");
    printf("  3. Cannot store different types in the same container\n");
    printf("  4. Caller must track element size and provide correct comparators\n");
    printf("  5. For type-safe generics, consider C11 _Generic or code generation\n");

    printf("\n");
    return EXIT_SUCCESS;
}
