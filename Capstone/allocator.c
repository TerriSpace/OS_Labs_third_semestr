#include "allocator.h"
#include <sys/mman.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static block_header_ff_t *heap_start = NULL;
static size_t total_requested_ff = 0;
static size_t total_allocated_ff = 0;

static size_t align_up(size_t size) {
    return (size + ALIGNMENT - 1) & ~(ALIGNMENT - 1);
}

void init_allocator_ff(void) {
    void *arena = mmap(NULL, ARENA_SIZE_FF, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (arena == MAP_FAILED) {
        perror("mmap failed");
        exit(1);
    }
    heap_start = (block_header_ff_t *)arena;
    heap_start->size = ARENA_SIZE_FF;
    heap_start->next = NULL;
    heap_start->prev = NULL;
    heap_start->is_free = true;
}

void *my_malloc_ff(size_t size) {
    if (size == 0) return NULL;
    size_t aligned_size = align_up(size);
    size_t total_needed = aligned_size + sizeof(block_header_ff_t);
    block_header_ff_t *curr = heap_start;
    while (curr != NULL) {
        if (curr->is_free && curr->size >= total_needed) {
            if (curr->size >= total_needed + sizeof(block_header_ff_t) + ALIGNMENT) {
                block_header_ff_t *new_block = (block_header_ff_t *)((char *)curr + total_needed);
                new_block->size = curr->size - total_needed;
                new_block->is_free = true;
                new_block->next = curr->next;
                new_block->prev = curr;
                if (curr->next != NULL) {
                    curr->next->prev = new_block;
                }
                curr->next = new_block;
                curr->size = total_needed;
            }
            curr->is_free = false;
            total_requested_ff += size;
            total_allocated_ff += curr->size;
            return (void *)(curr + 1); 
        }
        curr = curr->next;
    }
    fprintf(stderr, "Out of memory!\n");
    return NULL;
}

void my_free_ff(void *ptr) {
    if (ptr == NULL) return;
    block_header_ff_t *block = (block_header_ff_t *)ptr - 1;
    block->is_free = true;
    total_allocated_ff -= block->size;
    if (block->next != NULL && block->next->is_free) {
        block->size += block->next->size;
        block->next = block->next->next;
        if (block->next != NULL) {
            block->next->prev = block;
        }
    }
    if (block->prev != NULL && block->prev->is_free) {
        block->prev->size += block->size;
        block->prev->next = block->next;
        if (block->next != NULL) {
            block->next->prev = block->prev;
        }
    }
}

size_t get_total_requested_ff(void) { return total_requested_ff; }
size_t get_total_allocated_ff(void) { return total_allocated_ff; }
void reset_stats_ff(void) { total_requested_ff = 0; total_allocated_ff = 0; }

static block_header_mk_t *free_buckets[MAX_BUCKETS] = {NULL};
static void *mk_arena_start = NULL;
static size_t total_requested_mk = 0;
static size_t total_allocated_mk = 0;

static int get_bucket_index(size_t size) {
    int index = 0;
    while ((1ULL << index) < size) {
        index++;
    }
    return index;
}

void init_allocator_mk(void) {
    void *arena = mmap(NULL, ARENA_SIZE_MK, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (arena == MAP_FAILED) {
        perror("mmap failed");
        exit(1);
    }
    mk_arena_start = arena;
    int max_index = get_bucket_index(ARENA_SIZE_MK);
    block_header_mk_t *initial_block = (block_header_mk_t *)arena;
    initial_block->size = ARENA_SIZE_MK;
    initial_block->is_free = true;
    initial_block->next_free = NULL;
    initial_block->prev_free = NULL;
    free_buckets[max_index] = initial_block;
}

void *my_malloc_mk(size_t size) {
    if (size == 0) return NULL;
    size_t total_size = size + sizeof(block_header_mk_t);
    int req_index = get_bucket_index(total_size);
    if (req_index < 5) req_index = 5;
    int curr_index = req_index;
    while (curr_index < MAX_BUCKETS && free_buckets[curr_index] == NULL) {
        curr_index++;
    }
    if (curr_index >= MAX_BUCKETS) {
        fprintf(stderr, "OOM: Out of memory (MK)\n");
        return NULL;
    }
    block_header_mk_t *block = free_buckets[curr_index];
    free_buckets[curr_index] = block->next_free;
    if (free_buckets[curr_index]) {
        free_buckets[curr_index]->prev_free = NULL;
    }
    while (curr_index > req_index) {
        curr_index--;
        size_t half_size = 1ULL << curr_index;
        block_header_mk_t *buddy = (block_header_mk_t *)((char *)block + half_size);
        buddy->size = half_size;
        buddy->is_free = true;
        buddy->next_free = free_buckets[curr_index];
        buddy->prev_free = NULL;
        if (free_buckets[curr_index]) {
            free_buckets[curr_index]->prev_free = buddy;
        }
        free_buckets[curr_index] = buddy;
        block->size = half_size;
    }
    block->is_free = false;
    total_requested_mk += size;
    total_allocated_mk += block->size;
    return (void *)(block + 1);
}

void my_free_mk(void *ptr) {
    if (ptr == NULL) return;
    block_header_mk_t *block = (block_header_mk_t *)ptr - 1;
    block->is_free = true;
    total_allocated_mk -= block->size;
    int curr_index = get_bucket_index(block->size);
    while (curr_index < MAX_BUCKETS - 1) {
        size_t offset = (char *)block - (char *)mk_arena_start;
        size_t buddy_offset = offset ^ block->size;
        block_header_mk_t *buddy = (block_header_mk_t *)((char *)mk_arena_start + buddy_offset);
        if (buddy->is_free && buddy->size == block->size) {
            if (buddy->prev_free) buddy->prev_free->next_free = buddy->next_free;
            else free_buckets[curr_index] = buddy->next_free;
            if (buddy->next_free) buddy->next_free->prev_free = buddy->prev_free;
            if (buddy < block) {
                block = buddy;
            }
            block->size *= 2;
            curr_index++;
        } else {
            break;
        }
    }
    block->next_free = free_buckets[curr_index];
    block->prev_free = NULL;
    if (free_buckets[curr_index]) {
        free_buckets[curr_index]->prev_free = block;
    }
    free_buckets[curr_index] = block;
}

size_t get_total_requested_mk(void) { return total_requested_mk; }
size_t get_total_allocated_mk(void) { return total_allocated_mk; }
void reset_stats_mk(void) { total_requested_mk = 0; total_allocated_mk = 0; }