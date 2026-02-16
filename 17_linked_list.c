/*
 * 17_linked_list.c - Linked List Implementation
 *
 * Topics covered:
 *   - Singly linked list: insert, delete, search, reverse
 *   - Doubly linked list: insert, delete, bidirectional traversal
 *   - Memory management for dynamic nodes
 *   - Common linked list algorithms
 *
 * Compile: gcc -Wall -Wextra -o 17_linked_list 17_linked_list.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

/* ═══════════════════════════════════════════════════════════════════════════
 * SINGLY LINKED LIST
 * ═══════════════════════════════════════════════════════════════════════════ */

typedef struct SNode {
    int data;
    struct SNode *next;
} SNode;

typedef struct {
    SNode *head;
    int size;
} SList;

SList *slist_create(void)
{
    SList *list = calloc(1, sizeof(SList));
    return list;
}

/* Insert at the front: O(1) */
void slist_push_front(SList *list, int value)
{
    SNode *node = malloc(sizeof(SNode));
    if (!node) return;
    node->data = value;
    node->next = list->head;
    list->head = node;
    list->size++;
}

/* Insert at the back: O(n) - must traverse to find the tail */
void slist_push_back(SList *list, int value)
{
    SNode *node = malloc(sizeof(SNode));
    if (!node) return;
    node->data = value;
    node->next = NULL;

    if (!list->head) {
        list->head = node;
    } else {
        SNode *curr = list->head;
        while (curr->next) curr = curr->next;
        curr->next = node;
    }
    list->size++;
}

/* Remove the first occurrence of value. Returns true if found. */
bool slist_remove(SList *list, int value)
{
    /* Use a pointer-to-pointer to avoid special-casing the head node.
     * This is an elegant C idiom for linked list deletion. */
    SNode **pp = &list->head;
    while (*pp) {
        if ((*pp)->data == value) {
            SNode *doomed = *pp;
            *pp = doomed->next;  /* Unlink the node */
            free(doomed);
            list->size--;
            return true;
        }
        pp = &(*pp)->next;
    }
    return false;
}

/* Search for a value: O(n) */
SNode *slist_find(const SList *list, int value)
{
    for (SNode *curr = list->head; curr; curr = curr->next) {
        if (curr->data == value) return curr;
    }
    return NULL;
}

/* Reverse the list in-place: O(n) time, O(1) space */
void slist_reverse(SList *list)
{
    SNode *prev = NULL;
    SNode *curr = list->head;
    while (curr) {
        SNode *next = curr->next;
        curr->next = prev;
        prev = curr;
        curr = next;
    }
    list->head = prev;
}

/* Insert in sorted order (assumes list is already sorted) */
void slist_insert_sorted(SList *list, int value)
{
    SNode **pp = &list->head;
    while (*pp && (*pp)->data < value) {
        pp = &(*pp)->next;
    }
    SNode *node = malloc(sizeof(SNode));
    if (!node) return;
    node->data = value;
    node->next = *pp;
    *pp = node;
    list->size++;
}

void slist_print(const SList *list)
{
    for (SNode *curr = list->head; curr; curr = curr->next) {
        printf("%d -> ", curr->data);
    }
    printf("NULL (size=%d)\n", list->size);
}

void slist_destroy(SList *list)
{
    SNode *curr = list->head;
    while (curr) {
        SNode *next = curr->next;
        free(curr);
        curr = next;
    }
    free(list);
}

/* ═══════════════════════════════════════════════════════════════════════════
 * DOUBLY LINKED LIST
 * ═══════════════════════════════════════════════════════════════════════════ */

typedef struct DNode {
    int data;
    struct DNode *prev;
    struct DNode *next;
} DNode;

typedef struct {
    DNode *head;
    DNode *tail;
    int size;
} DList;

DList *dlist_create(void)
{
    return calloc(1, sizeof(DList));
}

void dlist_push_front(DList *list, int value)
{
    DNode *node = malloc(sizeof(DNode));
    if (!node) return;
    node->data = value;
    node->prev = NULL;
    node->next = list->head;

    if (list->head) {
        list->head->prev = node;
    } else {
        list->tail = node;  /* First element: tail = head */
    }
    list->head = node;
    list->size++;
}

void dlist_push_back(DList *list, int value)
{
    DNode *node = malloc(sizeof(DNode));
    if (!node) return;
    node->data = value;
    node->next = NULL;
    node->prev = list->tail;

    if (list->tail) {
        list->tail->next = node;
    } else {
        list->head = node;
    }
    list->tail = node;
    list->size++;
}

bool dlist_remove(DList *list, int value)
{
    for (DNode *curr = list->head; curr; curr = curr->next) {
        if (curr->data == value) {
            /* Update the previous node's next pointer (or head) */
            if (curr->prev) curr->prev->next = curr->next;
            else             list->head = curr->next;

            /* Update the next node's prev pointer (or tail) */
            if (curr->next) curr->next->prev = curr->prev;
            else             list->tail = curr->prev;

            free(curr);
            list->size--;
            return true;
        }
    }
    return false;
}

void dlist_print_forward(const DList *list)
{
    printf("  Forward:  ");
    for (DNode *curr = list->head; curr; curr = curr->next) {
        printf("%d <-> ", curr->data);
    }
    printf("NULL (size=%d)\n", list->size);
}

void dlist_print_backward(const DList *list)
{
    printf("  Backward: ");
    for (DNode *curr = list->tail; curr; curr = curr->prev) {
        printf("%d <-> ", curr->data);
    }
    printf("NULL\n");
}

void dlist_destroy(DList *list)
{
    DNode *curr = list->head;
    while (curr) {
        DNode *next = curr->next;
        free(curr);
        curr = next;
    }
    free(list);
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 17: Linked Lists ===\n\n");

    /* ── Singly Linked List ───────────────────────────────────────────── */
    printf("--- Singly Linked List ---\n");

    SList *slist = slist_create();

    slist_push_back(slist, 10);
    slist_push_back(slist, 20);
    slist_push_back(slist, 30);
    slist_push_front(slist, 5);
    printf("  After push_back(10,20,30) and push_front(5):\n  ");
    slist_print(slist);

    slist_remove(slist, 20);
    printf("  After remove(20):\n  ");
    slist_print(slist);

    SNode *found = slist_find(slist, 30);
    printf("  find(30): %s\n", found ? "found" : "not found");
    found = slist_find(slist, 99);
    printf("  find(99): %s\n", found ? "found" : "not found");

    slist_reverse(slist);
    printf("  After reverse:\n  ");
    slist_print(slist);

    slist_destroy(slist);

    /* Sorted insertion */
    printf("\n  Sorted insertion:\n");
    SList *sorted = slist_create();
    int vals[] = {30, 10, 50, 20, 40};
    for (int i = 0; i < 5; i++) {
        slist_insert_sorted(sorted, vals[i]);
    }
    printf("  ");
    slist_print(sorted);
    slist_destroy(sorted);

    /* ── Doubly Linked List ───────────────────────────────────────────── */
    printf("\n--- Doubly Linked List ---\n");

    DList *dlist = dlist_create();

    dlist_push_back(dlist, 10);
    dlist_push_back(dlist, 20);
    dlist_push_back(dlist, 30);
    dlist_push_front(dlist, 5);

    printf("  After push_back(10,20,30) and push_front(5):\n");
    dlist_print_forward(dlist);
    dlist_print_backward(dlist);

    dlist_remove(dlist, 20);
    printf("  After remove(20):\n");
    dlist_print_forward(dlist);
    dlist_print_backward(dlist);

    dlist_remove(dlist, 5);   /* Remove head */
    dlist_remove(dlist, 30);  /* Remove tail */
    printf("  After removing head(5) and tail(30):\n");
    dlist_print_forward(dlist);

    dlist_destroy(dlist);

    printf("\n");
    return EXIT_SUCCESS;
}
