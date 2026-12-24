#include "slab_quarantine.h"
#include "secure_utils.h"
#include "heap_stats.h"
#include "arenas.h"

_Thread_local struct quarantine_queue_instance* q_queue;

static struct quarantine_entry* _metadata_alloc() {
    static struct quarantine_entry* entry_ptr;
    entry_ptr = q_queue->metadata.curr;

    q_queue->metadata.curr += 1;
    if (q_queue->metadata.curr >= q_queue->metadata.usable_end) {
        q_queue->metadata.curr = q_queue->metadata.usable_start;
    }

    return entry_ptr;
}

void initialize_quarantine_queue(struct arena *thread_arena) {
    q_queue = &thread_arena->q_queue;

    q_queue->metadata.region = create_guarded_region(QUEUE_CAPACITY * sizeof(struct quarantine_entry), false);
    heap_stats_add_metadata_mapping(q_queue->metadata.region.total_size); 
    q_queue->metadata.usable_start = q_queue->metadata.region.usable_ptr;
    q_queue->metadata.usable_end = q_queue->metadata.usable_start + QUEUE_CAPACITY;
    q_queue->metadata.curr = q_queue->metadata.usable_start;

    q_queue->queue.head = NULL; 
    q_queue->queue.tail = NULL;
    q_queue->queue.length = 0;
}

void initialize_queue_thread(struct arena* thread_arena) {
    q_queue = &thread_arena->q_queue;
}

/* 
    quarantine_enqueue() adds a slot to the quarantine.
    When a slot is inside the quarantine it is no longer usable.
*/
void quarantine_enqueue(void* slot_base) {
    if (q_queue->queue.length >= QUEUE_CAPACITY)
        return;

    struct quarantine_entry* entry = _metadata_alloc(); 
    entry->slot_base = slot_base; 

    q_queue->queue.length += 1;
    entry->next = q_queue->queue.head;
    entry->prev = NULL;


    if (q_queue->queue.head != NULL) {
        q_queue->queue.head->prev = entry;    
    } 
    
    q_queue->queue.head = entry;
    if (q_queue->queue.length == 1) 
        q_queue->queue.tail = q_queue->queue.head;

}

/*
    quarantine_dequeue() removes a slot from the quarantine.

    This only begins at a length of 30. Each time a slot is freed, 
    it is enqueued into the quarantine. A slot is only released from
    the quarantine after heap_free() has been called 30 times. 

    Therefore, the quarantine must be completely full before any 
    slot is ready to be freed. 
*/
void* quarantine_dequeue() {
    if (q_queue->queue.length < 30)
        return NULL;

    struct quarantine_entry* entry = q_queue->queue.tail; 

    if (entry->prev != NULL) 
        entry->prev->next = NULL;
    q_queue->queue.tail = entry->prev;
    entry->prev = NULL;

    q_queue->queue.length -= 1;

    if (q_queue->queue.length == 0)
        q_queue->queue.head = NULL;

    return entry->slot_base;
}
