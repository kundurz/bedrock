#include <pthread.h>
#include "bedrock.h"

void* run1(void* a) {
    void* my_ptrs[10];
    
    for (int i = 0; i < 10; i++) {
        my_ptrs[i] = bedrock_alloc(128);
    }

    for (int i = 0; i < 10; i++) {
        bedrock_free(my_ptrs[i]);
    }

    return NULL;
}

void* run2(void* b) {
    void* my_ptrs[5];

    for (int i = 0; i < 5; i++) {
        my_ptrs[i] = bedrock_alloc(128);
    }

    for (int i = 0; i < 5; i++) {
        bedrock_free(my_ptrs[i]);
    }

    return NULL;
}

int main() {
    pthread_t threads[8];

    for (int i = 0; i < 8; i++) {
        if (i >= 0 && i <= 3) {
            pthread_create(&threads[i], NULL, run1, NULL);
        }

        if (i >= 4 && i <= 7)  {
            pthread_create(&threads[i], NULL, run2, NULL);
        }
    }

    for (int i = 0; i < 8; i++) {
        pthread_join(threads[i], NULL);
    }

    return 0;
}