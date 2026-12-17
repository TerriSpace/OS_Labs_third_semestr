#ifndef ALLOCATOR_H
#define ALLOCATOR_H

#include <stddef.h>
#include <stdbool.h>

#define ARENA_SIZE_FF (1024 * 1024 * 100)
#define ARENA_SIZE_MK (1024 * 1024 * 128)

#define ALIGNMENT 8
#define MIN_BLOCK_SIZE 32
#define MAX_BUCKETS 32

typedef struct block_header_ff {
    size_t size;
    struct block_header_ff *next;
    struct block_header_ff *prev;
    bool is_free;
} block_header_ff_t;

typedef struct block_header_mk {
    size_t size;
    bool is_free;
    struct block_header_mk *next_free;
    struct block_header_mk *prev_free;
} block_header_mk_t;

void init_allocator_ff(void);
void *my_malloc_ff(size_t size);
void my_free_ff(void *ptr);

void init_allocator_mk(void);
void *my_malloc_mk(size_t size);
void my_free_mk(void *ptr);

size_t get_total_requested_ff(void);
size_t get_total_allocated_ff(void);
void reset_stats_ff(void);

size_t get_total_requested_mk(void);
size_t get_total_allocated_mk(void);
void reset_stats_mk(void);

#endif