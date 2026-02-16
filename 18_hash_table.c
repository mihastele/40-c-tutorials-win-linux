/*
 * 18_hash_table.c - Hash Table Implementation
 *
 * Topics covered:
 *   - Hash functions (djb2, FNV-1a)
 *   - Collision resolution via separate chaining
 *   - Insert, lookup, delete operations
 *   - Dynamic resizing (rehashing)
 *   - Load factor and performance considerations
 *
 * Compile: gcc -Wall -Wextra -o 18_hash_table 18_hash_table.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

/* ─── Hash Functions ──────────────────────────────────────────────────────── */

/* djb2 by Dan Bernstein - simple and effective for strings */
uint32_t hash_djb2(const char *str)
{
    uint32_t hash = 5381;
    int c;
    while ((c = (unsigned char)*str++)) {
        hash = ((hash << 5) + hash) + c;  /* hash * 33 + c */
    }
    return hash;
}

/* FNV-1a - good distribution, widely used */
uint32_t hash_fnv1a(const char *str)
{
    uint32_t hash = 2166136261u;  /* FNV offset basis */
    while (*str) {
        hash ^= (unsigned char)*str++;
        hash *= 16777619u;  /* FNV prime */
    }
    return hash;
}

/* ─── Hash Table with Separate Chaining ───────────────────────────────────── */

typedef struct Entry {
    char *key;
    char *value;
    struct Entry *next;  /* Chain for collision resolution */
} Entry;

typedef struct {
    Entry **buckets;     /* Array of linked list heads */
    int capacity;        /* Number of buckets */
    int size;            /* Number of key-value pairs stored */
    float max_load;      /* Resize threshold (size/capacity) */
} HashTable;

#define INITIAL_CAPACITY 16
#define MAX_LOAD_FACTOR 0.75f

HashTable *ht_create(int capacity);
void ht_destroy(HashTable *ht);
bool ht_set(HashTable *ht, const char *key, const char *value);
const char *ht_get(const HashTable *ht, const char *key);
bool ht_delete(HashTable *ht, const char *key);
void ht_print(const HashTable *ht);
static bool ht_resize(HashTable *ht, int new_capacity);

/* ─── Implementation ──────────────────────────────────────────────────────── */

HashTable *ht_create(int capacity)
{
    HashTable *ht = malloc(sizeof(HashTable));
    if (!ht) return NULL;

    ht->buckets = calloc(capacity, sizeof(Entry *));
    if (!ht->buckets) {
        free(ht);
        return NULL;
    }

    ht->capacity = capacity;
    ht->size = 0;
    ht->max_load = MAX_LOAD_FACTOR;
    return ht;
}

static Entry *entry_create(const char *key, const char *value)
{
    Entry *e = malloc(sizeof(Entry));
    if (!e) return NULL;

    e->key = strdup(key);
    e->value = strdup(value);
    e->next = NULL;

    if (!e->key || !e->value) {
        free(e->key);
        free(e->value);
        free(e);
        return NULL;
    }
    return e;
}

static void entry_destroy(Entry *e)
{
    free(e->key);
    free(e->value);
    free(e);
}

bool ht_set(HashTable *ht, const char *key, const char *value)
{
    /* Check if we need to resize */
    if ((float)ht->size / ht->capacity >= ht->max_load) {
        ht_resize(ht, ht->capacity * 2);
    }

    uint32_t index = hash_fnv1a(key) % ht->capacity;

    /* Check if key already exists - update value if so */
    for (Entry *e = ht->buckets[index]; e; e = e->next) {
        if (strcmp(e->key, key) == 0) {
            char *new_val = strdup(value);
            if (!new_val) return false;
            free(e->value);
            e->value = new_val;
            return true;
        }
    }

    /* Key doesn't exist - create new entry and prepend to chain */
    Entry *new_entry = entry_create(key, value);
    if (!new_entry) return false;

    new_entry->next = ht->buckets[index];
    ht->buckets[index] = new_entry;
    ht->size++;
    return true;
}

const char *ht_get(const HashTable *ht, const char *key)
{
    uint32_t index = hash_fnv1a(key) % ht->capacity;

    for (Entry *e = ht->buckets[index]; e; e = e->next) {
        if (strcmp(e->key, key) == 0) {
            return e->value;
        }
    }
    return NULL;  /* Key not found */
}

bool ht_delete(HashTable *ht, const char *key)
{
    uint32_t index = hash_fnv1a(key) % ht->capacity;

    /* Use pointer-to-pointer for clean deletion */
    Entry **pp = &ht->buckets[index];
    while (*pp) {
        if (strcmp((*pp)->key, key) == 0) {
            Entry *doomed = *pp;
            *pp = doomed->next;
            entry_destroy(doomed);
            ht->size--;
            return true;
        }
        pp = &(*pp)->next;
    }
    return false;
}

static bool ht_resize(HashTable *ht, int new_capacity)
{
    Entry **new_buckets = calloc(new_capacity, sizeof(Entry *));
    if (!new_buckets) return false;

    /* Rehash all existing entries into the new bucket array */
    for (int i = 0; i < ht->capacity; i++) {
        Entry *e = ht->buckets[i];
        while (e) {
            Entry *next = e->next;
            uint32_t new_index = hash_fnv1a(e->key) % new_capacity;
            e->next = new_buckets[new_index];
            new_buckets[new_index] = e;
            e = next;
        }
    }

    free(ht->buckets);
    ht->buckets = new_buckets;
    ht->capacity = new_capacity;
    return true;
}

void ht_print(const HashTable *ht)
{
    printf("  HashTable (size=%d, capacity=%d, load=%.2f):\n",
           ht->size, ht->capacity, (float)ht->size / ht->capacity);

    for (int i = 0; i < ht->capacity; i++) {
        if (!ht->buckets[i]) continue;
        printf("    [%d]: ", i);
        for (Entry *e = ht->buckets[i]; e; e = e->next) {
            printf("\"%s\"=\"%s\" ", e->key, e->value);
            if (e->next) printf("-> ");
        }
        printf("\n");
    }
}

void ht_destroy(HashTable *ht)
{
    for (int i = 0; i < ht->capacity; i++) {
        Entry *e = ht->buckets[i];
        while (e) {
            Entry *next = e->next;
            entry_destroy(e);
            e = next;
        }
    }
    free(ht->buckets);
    free(ht);
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 18: Hash Table ===\n\n");

    /* ── Hash function comparison ─────────────────────────────────────── */
    printf("--- Hash Functions ---\n");
    const char *test_keys[] = {"hello", "world", "foo", "bar", "hash", "table"};
    int num_keys = sizeof(test_keys) / sizeof(test_keys[0]);

    printf("  %-10s  %-12s  %-12s\n", "Key", "djb2", "FNV-1a");
    for (int i = 0; i < num_keys; i++) {
        printf("  %-10s  0x%08X  0x%08X\n",
               test_keys[i], hash_djb2(test_keys[i]), hash_fnv1a(test_keys[i]));
    }

    /* ── Basic operations ─────────────────────────────────────────────── */
    printf("\n--- Basic Operations ---\n");

    HashTable *ht = ht_create(INITIAL_CAPACITY);
    if (!ht) {
        fprintf(stderr, "Failed to create hash table\n");
        return EXIT_FAILURE;
    }

    /* Insert key-value pairs */
    ht_set(ht, "name", "Alice");
    ht_set(ht, "age", "30");
    ht_set(ht, "city", "Springfield");
    ht_set(ht, "language", "C");
    ht_set(ht, "editor", "vim");

    ht_print(ht);

    /* Lookup */
    printf("\n  Lookups:\n");
    const char *lookup_keys[] = {"name", "age", "missing"};
    for (int i = 0; i < 3; i++) {
        const char *val = ht_get(ht, lookup_keys[i]);
        printf("    ht[\"%s\"] = %s\n", lookup_keys[i],
               val ? val : "(not found)");
    }

    /* Update existing key */
    ht_set(ht, "age", "31");
    printf("\n  After updating age: ht[\"age\"] = %s\n", ht_get(ht, "age"));

    /* Delete */
    printf("\n  Deleting \"city\": %s\n",
           ht_delete(ht, "city") ? "deleted" : "not found");
    printf("  ht[\"city\"] = %s\n",
           ht_get(ht, "city") ? ht_get(ht, "city") : "(not found)");

    /* ── Resize demonstration ─────────────────────────────────────────── */
    printf("\n--- Resize Demo ---\n");

    HashTable *ht2 = ht_create(4);  /* Small initial capacity to trigger resize */
    if (!ht2) return EXIT_FAILURE;

    char key[16], value[16];
    for (int i = 0; i < 20; i++) {
        snprintf(key, sizeof(key), "key_%d", i);
        snprintf(value, sizeof(value), "val_%d", i);
        ht_set(ht2, key, value);
    }

    printf("  Inserted 20 items into capacity-4 table:\n");
    printf("  Final size=%d, capacity=%d, load=%.2f\n",
           ht2->size, ht2->capacity,
           (float)ht2->size / ht2->capacity);

    /* Verify all items are still accessible after resizing */
    bool all_found = true;
    for (int i = 0; i < 20; i++) {
        snprintf(key, sizeof(key), "key_%d", i);
        if (!ht_get(ht2, key)) {
            printf("  MISSING: %s\n", key);
            all_found = false;
        }
    }
    printf("  All items accessible after resize: %s\n",
           all_found ? "YES" : "NO");

    ht_destroy(ht2);
    ht_destroy(ht);

    printf("\n");
    return EXIT_SUCCESS;
}
