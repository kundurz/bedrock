/*
 * Public Bedrock allocator interface.
 *
 * 
 * This translation unit separates stable public API from the allocator's
 * internal implementation. Internal heap functions and data structures
 * are intentionally not exposed through bedrock.h
 */

#include <stddef.h>
#include <pthread.h>
#include "heap_internal.h"
#include "bedrock.h"

pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

void* bedrock_alloc(size_t bytes) {
    pthread_mutex_lock(&mutex);
    void* ptr = heap_alloc(bytes);
    pthread_mutex_unlock(&mutex);

    return ptr; 
}

void bedrock_free(void* pointer) {
    pthread_mutex_lock(&mutex);
    heap_free(pointer);
    pthread_mutex_unlock(&mutex);
}