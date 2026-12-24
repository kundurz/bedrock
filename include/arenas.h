#pragma once

#include <pthread.h>
#include "addr_map.h"
#include "slab_quarantine.h"
#include "ring_cache.h"

struct arena {
    pthread_mutex_t mutex;

    struct hash_map_state large_map;
    struct hash_map_state small_map;

    struct quarantine_queue_instance q_queue;
    struct cache_state r_cache;

    struct slab** fast_caches;

    char* metadata_start;
    char* metadata_current;
    char* metadata_end;

    int heap_initialized;
};