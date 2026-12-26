#include "../include/job_queue.h"
#include <stdio.h>
#include <stdlib.h>

Queue *initializeQueue() {
    Queue *q = malloc(sizeof(Queue));

    if (q == NULL) {
        printf("Memory allocation failed!\n");
        return NULL;
    }

    q->head = 0;
    q->tail = 0;
    pthread_mutex_init(&q->write_lock, NULL);

    return q;
}

void enqueue(Queue *q, Job *j) {
    pthread_mutex_lock(&q->write_lock);

    if (!isFull(q)) {
        q->queue_array[q->tail] = j;
        q->tail = (q->tail + 1) % QUEUE_SIZE;
    }

    pthread_mutex_unlock(&q->write_lock);
}

Job *dequeue(Queue *q) {
    pthread_mutex_lock(&q->write_lock);

    Job *dequeued_job = NULL;

    if (!isEmpty(q)) {
        dequeued_job = q->queue_array[q->head];

        q->queue_array[q->head] = NULL;
        q->head = (q->head + 1) % QUEUE_SIZE;
    } 

    pthread_mutex_unlock(&q->write_lock);

    return dequeued_job;
}

bool isFull(Queue *q) {
    return (q->tail + 1) % QUEUE_SIZE == q->head;
}

bool isEmpty(Queue *q) {
    return (q->head - q->tail) == 0;
}

Job *peek(Queue *q)
{
    Job *peeked = NULL;

    pthread_mutex_lock(&q->write_lock);

    if (!isEmpty(q)) {
        peeked = q->queue_array[q->head];
    }

    pthread_mutex_unlock(&q->write_lock);

    return peeked;
}
