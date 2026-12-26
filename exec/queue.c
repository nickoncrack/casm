#include <micro_ops.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_MICRO_OPS 32


typedef struct {
    MicroOperation *items[MAX_MICRO_OPS];
    
    int head;
    int tail;
} MicroOperationQueue;

MicroOperationQueue *queue;


bool queue_empty() {
    return queue->head == queue->tail;
}

int queue_full() {
    return (queue->tail + 1) % MAX_MICRO_OPS == queue->head;
}

void queue_clear() {
    memset(queue, 0, sizeof(MicroOperationQueue));
}

void queue_init() {
    queue = calloc(1, sizeof(MicroOperationQueue));
    
    queue->head = 0;
    queue->tail = 0;
}

void queue_destroy() {
    free(queue);
}

MicroOperation *dequeue() {
    if (queue_empty()) {
        printf("dequeue on an empty queue\n");
        abort();
        return NULL;
    }

    MicroOperation *ret = queue->items[queue->head];
    queue->head = (queue->head + 1) % MAX_MICRO_OPS;
    // printf("dequeuing: %d\n", ret->opcode);

    return ret;
}

/*
    Any micro operation that is enqueued should be allocated to the stack for
    faster allocation (than malloc). static must be used to make the lifetime permanent.
*/
void enqueue(MicroOperation *op) {
    if (queue_full()) {
        printf("queue overflow\n");
        abort();
    }
    // printf("enqueuing: %d\n", op->opcode);

    queue->items[queue->tail] = op;
    queue->tail = (queue->tail + 1) % MAX_MICRO_OPS;
}