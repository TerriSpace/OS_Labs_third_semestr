#define _POSIX_C_SOURCE 200809L

#include "allocator.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#define NUM_REQUESTS 10000
#define MAX_SIZE 1024

static double time_diff(struct timespec *start, struct timespec *end) {
    return (end->tv_sec - start->tv_sec) + (end->tv_nsec - start->tv_nsec) / 1e9;
}

static void generate_sizes(size_t *sizes, int n, size_t max_size) {
    for (int i = 0; i < n; i++) {
        sizes[i] = (rand() % max_size) + 1;
    }
}

static void benchmark_ff(size_t *sizes, int n) {
    reset_stats_ff();
    init_allocator_ff();
    void **ptrs = malloc(n * sizeof(void *));
    struct timespec start, end;
    double alloc_time, free_time;
    int allocated = 0;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < n; i++) {
        ptrs[i] = my_malloc_ff(sizes[i]);
        if (ptrs[i] == NULL) {
            printf("First Fit: allocation failed at request %d\n", i);
            break;
        }
        allocated++;
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    alloc_time = time_diff(&start, &end);

    size_t req = get_total_requested_ff();
    size_t alloc = get_total_allocated_ff();

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < allocated; i++) {
        my_free_ff(ptrs[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    free_time = time_diff(&start, &end);

    double util = (alloc > 0) ? (double)req / alloc : 0.0;

    printf("First Fit:\n");
    printf("  Allocated blocks: %d\n", allocated);
    printf("  Alloc time total: %.6f s, per op: %.2f ns\n", alloc_time, alloc_time / allocated * 1e9);
    printf("  Free time total:  %.6f s, per op: %.2f ns\n", free_time, free_time / allocated * 1e9);
    printf("  Requested: %zu bytes, Allocated: %zu bytes, Utilization: %.2f%%\n", req, alloc, util * 100);

    free(ptrs);
}

static void benchmark_mk(size_t *sizes, int n) {
    reset_stats_mk();
    init_allocator_mk();
    void **ptrs = malloc(n * sizeof(void *));
    struct timespec start, end;
    double alloc_time, free_time;
    int allocated = 0;

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < n; i++) {
        ptrs[i] = my_malloc_mk(sizes[i]);
        if (ptrs[i] == NULL) {
            printf("McKusick-Karels: allocation failed at request %d\n", i);
            break;
        }
        allocated++;
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    alloc_time = time_diff(&start, &end);

    size_t req = get_total_requested_mk();
    size_t alloc = get_total_allocated_mk();

    clock_gettime(CLOCK_MONOTONIC, &start);
    for (int i = 0; i < allocated; i++) {
        my_free_mk(ptrs[i]);
    }
    clock_gettime(CLOCK_MONOTONIC, &end);
    free_time = time_diff(&start, &end);

    double util = (alloc > 0) ? (double)req / alloc : 0.0;

    printf("McKusick-Karels:\n");
    printf("  Allocated blocks: %d\n", allocated);
    printf("  Alloc time total: %.6f s, per op: %.2f ns\n", alloc_time, alloc_time / allocated * 1e9);
    printf("  Free time total:  %.6f s, per op: %.2f ns\n", free_time, free_time / allocated * 1e9);
    printf("  Requested: %zu bytes, Allocated: %zu bytes, Utilization: %.2f%%\n", req, alloc, util * 100);

    free(ptrs);
}

int main() {
    srand(42);
    size_t *sizes = malloc(NUM_REQUESTS * sizeof(size_t));
    generate_sizes(sizes, NUM_REQUESTS, MAX_SIZE);

    printf("Testing with %d random requests up to %d bytes\n\n", NUM_REQUESTS, MAX_SIZE);

    benchmark_ff(sizes, NUM_REQUESTS);
    printf("\n");
    benchmark_mk(sizes, NUM_REQUESTS);

    free(sizes);
    return 0;
}