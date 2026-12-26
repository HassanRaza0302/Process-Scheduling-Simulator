#include "queue.h"
#include <stddef.h>

void queue_init(ReadyQueue *queue)
{
    if (queue != NULL)
        *queue = (ReadyQueue){0};
}

bool queue_empty(const ReadyQueue *queue)
{
    return queue == NULL || queue->size == 0;
}

bool enqueue(ReadyQueue *queue, int process_index)
{
    if (queue == NULL ||
        queue->size >= MAX_PROCESSES ||
        process_index < 0 ||
        process_index >= MAX_PROCESSES)
        return false;

    queue->items[queue->rear] = process_index;

    // Wrap around when the end of the array is reached.
    queue->rear = (queue->rear + 1) % MAX_PROCESSES;
    queue->size++;

    return true;
}

int dequeue(ReadyQueue *queue)
{
    if (queue_empty(queue))
        return -1;

    int process_index = queue->items[queue->front];

    queue->front = (queue->front + 1) % MAX_PROCESSES;
    queue->size--;

    return process_index;
}
