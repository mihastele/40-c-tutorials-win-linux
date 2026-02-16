/*
 * 19_sorting_searching.c - Sorting and Searching Algorithms
 *
 * Topics covered:
 *   - Bubble sort, insertion sort (simple O(n²) sorts)
 *   - Merge sort (stable O(n log n))
 *   - Quicksort (in-place O(n log n) average)
 *   - Binary search (iterative and recursive)
 *   - Performance comparison
 *
 * Compile: gcc -Wall -Wextra -o 19_sorting_searching 19_sorting_searching.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

/* ─── Utility Functions ───────────────────────────────────────────────────── */

void swap(int *a, int *b)
{
    int tmp = *a;
    *a = *b;
    *b = tmp;
}

void print_array(const int *arr, int n, const char *label)
{
    printf("  %s: ", label);
    for (int i = 0; i < n && i < 20; i++) printf("%d ", arr[i]);
    if (n > 20) printf("... (%d total)", n);
    printf("\n");
}

bool is_sorted(const int *arr, int n)
{
    for (int i = 1; i < n; i++) {
        if (arr[i] < arr[i - 1]) return false;
    }
    return true;
}

/* ─── Bubble Sort: O(n²) ─────────────────────────────────────────────────── */

/*
 * Repeatedly steps through the list, compares adjacent elements,
 * and swaps them if they're in the wrong order.
 * Simple but inefficient for large datasets.
 */
void bubble_sort(int *arr, int n)
{
    for (int i = 0; i < n - 1; i++) {
        bool swapped = false;
        for (int j = 0; j < n - 1 - i; j++) {
            if (arr[j] > arr[j + 1]) {
                swap(&arr[j], &arr[j + 1]);
                swapped = true;
            }
        }
        /* Optimization: if no swaps occurred, array is already sorted */
        if (!swapped) break;
    }
}

/* ─── Insertion Sort: O(n²) ───────────────────────────────────────────────── */

/*
 * Builds the sorted array one element at a time by inserting each
 * element into its correct position. Efficient for small or nearly-sorted data.
 */
void insertion_sort(int *arr, int n)
{
    for (int i = 1; i < n; i++) {
        int key = arr[i];
        int j = i - 1;
        /* Shift elements that are greater than key to the right */
        while (j >= 0 && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

/* ─── Merge Sort: O(n log n), stable ──────────────────────────────────────── */

/*
 * Divide-and-conquer: split array in half, sort each half recursively,
 * then merge the sorted halves. Requires O(n) extra space.
 */
static void merge(int *arr, int *temp, int left, int mid, int right)
{
    int i = left, j = mid + 1, k = left;

    while (i <= mid && j <= right) {
        if (arr[i] <= arr[j]) {  /* <= makes it stable */
            temp[k++] = arr[i++];
        } else {
            temp[k++] = arr[j++];
        }
    }

    while (i <= mid)   temp[k++] = arr[i++];
    while (j <= right)  temp[k++] = arr[j++];

    memcpy(&arr[left], &temp[left], (right - left + 1) * sizeof(int));
}

static void merge_sort_helper(int *arr, int *temp, int left, int right)
{
    if (left >= right) return;

    int mid = left + (right - left) / 2;  /* Avoids overflow vs (left+right)/2 */
    merge_sort_helper(arr, temp, left, mid);
    merge_sort_helper(arr, temp, mid + 1, right);
    merge(arr, temp, left, mid, right);
}

void merge_sort(int *arr, int n)
{
    int *temp = malloc(n * sizeof(int));
    if (!temp) return;
    merge_sort_helper(arr, temp, 0, n - 1);
    free(temp);
}

/* ─── Quicksort: O(n log n) average, in-place ────────────────────────────── */

/*
 * Divide-and-conquer: pick a pivot, partition the array so elements
 * less than pivot are on the left and greater on the right, then
 * recursively sort each partition.
 *
 * Uses median-of-three pivot selection to avoid worst-case O(n²) on
 * already-sorted input.
 */
static int median_of_three(int *arr, int lo, int hi)
{
    int mid = lo + (hi - lo) / 2;
    if (arr[lo] > arr[mid]) swap(&arr[lo], &arr[mid]);
    if (arr[lo] > arr[hi])  swap(&arr[lo], &arr[hi]);
    if (arr[mid] > arr[hi]) swap(&arr[mid], &arr[hi]);
    /* Place pivot at hi-1 */
    swap(&arr[mid], &arr[hi - 1]);
    return arr[hi - 1];
}

static int partition(int *arr, int lo, int hi)
{
    if (hi - lo < 3) {
        /* For very small subarrays, just use the last element as pivot */
        int pivot = arr[hi];
        int i = lo - 1;
        for (int j = lo; j < hi; j++) {
            if (arr[j] <= pivot) {
                swap(&arr[++i], &arr[j]);
            }
        }
        swap(&arr[i + 1], &arr[hi]);
        return i + 1;
    }

    int pivot = median_of_three(arr, lo, hi);
    int i = lo, j = hi - 1;

    while (1) {
        while (arr[++i] < pivot) {}
        while (arr[--j] > pivot) {}
        if (i >= j) break;
        swap(&arr[i], &arr[j]);
    }
    swap(&arr[i], &arr[hi - 1]);  /* Restore pivot */
    return i;
}

void quicksort(int *arr, int lo, int hi)
{
    if (lo >= hi) return;

    /* For small subarrays, insertion sort is faster due to lower overhead */
    if (hi - lo < 10) {
        insertion_sort(&arr[lo], hi - lo + 1);
        return;
    }

    int pivot_idx = partition(arr, lo, hi);
    quicksort(arr, lo, pivot_idx - 1);
    quicksort(arr, pivot_idx + 1, hi);
}

/* ─── Binary Search ───────────────────────────────────────────────────────── */

/* Iterative binary search: O(log n). Array must be sorted. */
int binary_search(const int *arr, int n, int target)
{
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;  /* Overflow-safe midpoint */
        if (arr[mid] == target)      return mid;
        else if (arr[mid] < target)  lo = mid + 1;
        else                         hi = mid - 1;
    }
    return -1;  /* Not found */
}

/* Recursive binary search */
int binary_search_recursive(const int *arr, int lo, int hi, int target)
{
    if (lo > hi) return -1;

    int mid = lo + (hi - lo) / 2;
    if (arr[mid] == target)      return mid;
    else if (arr[mid] < target)  return binary_search_recursive(arr, mid + 1, hi, target);
    else                         return binary_search_recursive(arr, lo, mid - 1, target);
}

/* Lower bound: first element >= target (like C++ std::lower_bound) */
int lower_bound(const int *arr, int n, int target)
{
    int lo = 0, hi = n;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (arr[mid] < target) lo = mid + 1;
        else                   hi = mid;
    }
    return lo;
}

/* ─── main ────────────────────────────────────────────────────────────────── */

int main(void)
{
    printf("=== 19: Sorting & Searching ===\n\n");

    /* ── Small array demonstrations ───────────────────────────────────── */
    int data[] = {64, 34, 25, 12, 22, 11, 90, 45, 78, 33};
    int n = sizeof(data) / sizeof(data[0]);
    int copy[10];

    printf("--- Bubble Sort ---\n");
    memcpy(copy, data, sizeof(data));
    print_array(copy, n, "Before");
    bubble_sort(copy, n);
    print_array(copy, n, "After ");
    printf("  Sorted: %s\n", is_sorted(copy, n) ? "YES" : "NO");

    printf("\n--- Insertion Sort ---\n");
    memcpy(copy, data, sizeof(data));
    insertion_sort(copy, n);
    print_array(copy, n, "Result");

    printf("\n--- Merge Sort ---\n");
    memcpy(copy, data, sizeof(data));
    merge_sort(copy, n);
    print_array(copy, n, "Result");

    printf("\n--- Quicksort ---\n");
    memcpy(copy, data, sizeof(data));
    quicksort(copy, 0, n - 1);
    print_array(copy, n, "Result");

    /* ── Binary Search ────────────────────────────────────────────────── */
    printf("\n--- Binary Search ---\n");
    /* copy is now sorted from quicksort above */
    print_array(copy, n, "Sorted");

    int targets[] = {25, 90, 50, 11};
    for (int i = 0; i < 4; i++) {
        int idx = binary_search(copy, n, targets[i]);
        printf("  search(%d): %s", targets[i],
               idx >= 0 ? "found" : "not found");
        if (idx >= 0) printf(" at index %d", idx);
        printf("\n");
    }

    /* Lower bound */
    printf("\n  Lower bounds:\n");
    int lb_targets[] = {0, 25, 50, 100};
    for (int i = 0; i < 4; i++) {
        int pos = lower_bound(copy, n, lb_targets[i]);
        printf("    lower_bound(%d) = index %d", lb_targets[i], pos);
        if (pos < n) printf(" (value %d)", copy[pos]);
        printf("\n");
    }

    /* ── Performance Comparison ───────────────────────────────────────── */
    printf("\n--- Performance Comparison ---\n");

    const int SIZES[] = {1000, 10000, 50000};
    const int NUM_SIZES = 3;

    for (int s = 0; s < NUM_SIZES; s++) {
        int size = SIZES[s];
        int *arr = malloc(size * sizeof(int));
        int *work = malloc(size * sizeof(int));
        if (!arr || !work) { free(arr); free(work); continue; }

        /* Generate random data */
        srand(42);
        for (int i = 0; i < size; i++) arr[i] = rand() % (size * 10);

        printf("\n  n = %d:\n", size);

        /* Only run O(n²) sorts on smaller arrays */
        if (size <= 10000) {
            memcpy(work, arr, size * sizeof(int));
            clock_t start = clock();
            bubble_sort(work, size);
            clock_t end = clock();
            printf("    Bubble sort:    %.3f ms\n",
                   (double)(end - start) / CLOCKS_PER_SEC * 1000);

            memcpy(work, arr, size * sizeof(int));
            start = clock();
            insertion_sort(work, size);
            end = clock();
            printf("    Insertion sort: %.3f ms\n",
                   (double)(end - start) / CLOCKS_PER_SEC * 1000);
        }

        memcpy(work, arr, size * sizeof(int));
        clock_t start = clock();
        merge_sort(work, size);
        clock_t end = clock();
        printf("    Merge sort:     %.3f ms\n",
               (double)(end - start) / CLOCKS_PER_SEC * 1000);

        memcpy(work, arr, size * sizeof(int));
        start = clock();
        quicksort(work, 0, size - 1);
        end = clock();
        printf("    Quicksort:      %.3f ms\n",
               (double)(end - start) / CLOCKS_PER_SEC * 1000);

        free(arr);
        free(work);
    }

    printf("\n");
    return EXIT_SUCCESS;
}
