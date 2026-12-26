#ifndef QUEUE_H
#define QUEUE_H

#include "process.h"

typedef struct {
    int items[MAX_PROCESSES];
    int front;
    int rear;
    int size;
} ReadyQueue;

void queue_init(ReadyQueue *queue);

bool queue_empty(const ReadyQueue *queue);

bool enqueue(ReadyQueue *queue, int process_index);

int dequeue(ReadyQueue *queue);

#endif
