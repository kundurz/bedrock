#pragma once

#include <stdbool.h>
#include "secure_utils.h"

#define NUM_CACHE_BLOCKS 32

struct arena;

/* STRUCTS */
struct cache_entry {
    struct guarded_region region;
    bool valid;
};

struct cache_state {
    struct cache_entry* cache_base;
    size_t next_entry_index; 
};

/* FUNCTIONS */
int initialize_ring_cache(); 
void insert_cache_entry(struct guarded_region region); 
struct guarded_region get_best_fit_entry(size_t payload_size); 
int initialize_ring_cache(struct arena* thread_arena); 
void initialize_cache_thread(struct arena* thread_arena); 

