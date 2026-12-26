#ifndef THREAD_SAFE_QUEUE
#define THREAD_SAFE_QUEUE

#include <stdbool.h>
#include "job.h"
#include <pthread.h>

#define QUEUE_SIZE 100

typedef struct Queue {
    Job *queue_array[QUEUE_SIZE];
    int head;
    int tail;
    pthread_mutex_t write_lock;
} Queue;

Queue *initializeQueue();

void enqueue(Queue *q, Job *j);

Job *dequeue(Queue *q);

bool isEmpty(Queue *q);

Job *peek(Queue *q);

bool isFull(Queue *q);

#endif