#include <sys/mman.h>
#include <stdlib.h>
#include <unistd.h>
#include "ring_cache.h"
#include "addr_map.h"
#include "secure_utils.h"
#include "heap_stats.h"
#include "arenas.h"

_Thread_local struct cache_state* r_cache;

static struct cache_entry _construct_cache_entry(struct guarded_region region) {
    struct cache_entry entry;
    entry.region = region;
    entry.valid  = 1;

    return entry;
}

static int _search_for_non_occupied_entry() {
    for (int i = 0; i < NUM_CACHE_BLOCKS;  i++) {
        if (!r_cache->cache_base[i].valid)
            return i;
    }

    return -1;
}

void initialize_cache_thread(struct arena* thread_arena) {
    r_cache = &thread_arena->r_cache;
}

int initialize_ring_cache(struct arena* thread_arena) {
    r_cache = &thread_arena->r_cache;
    struct guarded_region region = create_guarded_region(NUM_CACHE_BLOCKS * sizeof(struct cache_entry), false);
    heap_stats_add_metadata_mapping(region.total_size);

    if (region.mmap_base == MAP_FAILED)
        return -1;

    r_cache->cache_base = region.usable_ptr;
    r_cache->next_entry_index = 0;

    return 0;
}

void insert_cache_entry(struct guarded_region region) {
    // Construct cache entry
    struct cache_entry entry = _construct_cache_entry(region);
    struct cache_entry* next_entry_start = r_cache->cache_base + r_cache->next_entry_index;

    if (!next_entry_start->valid) {
        *next_entry_start = entry;
        next_entry_start->valid = 1;
    } else {
        int index = _search_for_non_occupied_entry();
        if (index == -1) {
            heap_stats_remove_large_mapping(next_entry_start->region.total_size);
            destroy_guarded_region(&(next_entry_start->region));
            *next_entry_start = entry;
            next_entry_start->valid = 1;
        } else {
            *(r_cache->cache_base + index) = entry;
            (*(r_cache->cache_base + index)).valid = 1;
        }
    }

    r_cache->next_entry_index = (r_cache->next_entry_index + 1) % NUM_CACHE_BLOCKS;
}

/*
    get_best_fit_entry() searches the ring cache and returns
    the smallest region capable of satisfying the payload_size 
    request.
*/
struct guarded_region get_best_fit_entry(size_t payload_size) {
    struct cache_entry* best_fit_entry = NULL;

    size_t best_fit_size = SIZE_MAX;
    for (int i = 0; i < NUM_CACHE_BLOCKS; i++) {
        if (!r_cache->cache_base[i].valid) 
            continue;
        size_t usable_size = r_cache->cache_base[i].region.total_size - 2 * sysconf(_SC_PAGESIZE) - r_cache->cache_base[i].region.offset; 
        if (usable_size >= payload_size) {
            if (usable_size < best_fit_size) {
                best_fit_size = usable_size;
                best_fit_entry = &r_cache->cache_base[i];
            } 
        }
    }

    if (best_fit_entry == NULL) 
        return (struct guarded_region){.mmap_base = NULL, .usable_ptr = NULL, .total_size = 0};
    
    best_fit_entry->valid = 0;

    return best_fit_entry->region; 
}
