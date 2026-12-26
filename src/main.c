#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include "../include/job_queue.h"
#include "job.h"
#include <time.h>
#include <errno.h>
#include <stdlib.h>

#define THREAD_JOB_COUNT 10
#define JOB_PHASE_TIME_MAX_MS 1000

#define SUBMITTER_THREAD_COUNT 4
#define IO_THREAD_COUNT 4
#define CPU_THREAD_COUNT 8

void sleep_ms(long milliseconds) {
    struct timespec req, rem;
    req.tv_sec = milliseconds / 1000;
    req.tv_nsec = (milliseconds % 1000) * 1000000L;

    // Loop to resume sleeping if interrupted by a signal
    while (nanosleep(&req, &rem) == -1 && errno == EINTR) {
        req = rem;
    }
}

// void *IOThread(void *args) {
    
// }

static Queue *readyRunQueue;
static Queue *IOQueue;
static Queue *finishedQueue;

static atomic_bool jobs_active = true;
static int job_counter = 0;
static pthread_mutex_t job_counter_mutex = PTHREAD_MUTEX_INITIALIZER;

void *SubmissionThread(void *args) {
    int submitter_id = *(int *)args;

    srand(time(NULL) ^ (submitter_id * 7919));
    printf("I really love multithreading, it is my favorite thing Matt :)\n");

    int active_jobs = 0;

    Job *myjobs[THREAD_JOB_COUNT];

    // Create 10 jobs over time, track jobs
    for (int i = 0; i < THREAD_JOB_COUNT; i++) {
        sleep_ms(2000 + rand() % 1000);

        Job *j = malloc(sizeof(Job));

        if (j == NULL) {
            printf("Memory allocation failed!\n");
            return NULL;
        }

        j->current_phase = 0;
        j->is_completed = 0;

        // Set phase types
        for (int k = 0; k < NUM_PHASES; k++) {
            if (k == 0) {
                j->phase_and_duration[0][k] = 0; 
            } else {
                j->phase_and_duration[0][k] = rand() % 2; 
            }
        }

        // Set phase durations
        for (int k = 0; k < NUM_PHASES; k++) {
            j->phase_and_duration[1][k] = rand() % JOB_PHASE_TIME_MAX_MS + 1; 
        }
        
        myjobs[i] = j;

        active_jobs++;

        pthread_mutex_lock(&job_counter_mutex);

        j->id = job_counter;
        job_counter++;

        pthread_mutex_unlock(&job_counter_mutex);

        printf("Submitter %d is adding job %d to readyRunQueue!\n", submitter_id, j->id);
        enqueue(readyRunQueue, j);
    }

    // Once all jobs are created, start reaping!
    while (active_jobs > 0) {
        sleep_ms(10);

        if (!isEmpty(finishedQueue)) {
            Job *peekedJob = peek(finishedQueue);
            if (peekedJob==NULL) {
                continue;
            }

            for (int i = 0; i < THREAD_JOB_COUNT; i++) {
                if (myjobs[i] == peekedJob) {
                    dequeue(finishedQueue);

                    active_jobs--;
                    printf("Freeing job %d as completed! %d Jobs remain from submitter %d. \n", peekedJob->id, active_jobs, submitter_id);

                    free(peekedJob);

                    peekedJob = NULL;
                    myjobs[i] = NULL;
                    break;
                }
            }
        }
    }

    return NULL;
}

void *CPUThread(void *args) {
    while (jobs_active) {
        Job *dequeuedJob = dequeue(readyRunQueue);
        if (dequeuedJob == NULL) {
            sleep_ms(10);
            continue;;
        }

        printf("Dequeued Job %d from ReadyRunQueue.\n", dequeuedJob->id);

        sleep_ms(dequeuedJob->phase_and_duration[1][dequeuedJob->current_phase]);

        printf("Job %d is exiting a CPU thread.\n", dequeuedJob->id);
        dequeuedJob->current_phase++;

        if (dequeuedJob->current_phase < NUM_PHASES) {
            if (dequeuedJob->phase_and_duration[0][dequeuedJob->current_phase] == 0) {
                printf("Job %d is entering the readyRunQueue.\n", dequeuedJob->id);
                enqueue(readyRunQueue, dequeuedJob);
            } else {
                printf("Job %d is entering the IOQueue.\n", dequeuedJob->id);
                enqueue(IOQueue, dequeuedJob);
            }
        } else {
            printf("Job %d is entering the finishedQueue.\n", dequeuedJob->id);
            enqueue(finishedQueue, dequeuedJob);
        }
    }

    return NULL;
}

void *IOThread(void *args) {
    while (jobs_active) {
        Job *dequeuedJob = dequeue(IOQueue);
        if (dequeuedJob == NULL) {
            sleep_ms(10);
            continue;;
        }

        printf("Dequeued Job %d from IOQueue.\n", dequeuedJob->id);

        sleep_ms(dequeuedJob->phase_and_duration[1][dequeuedJob->current_phase]);

        printf("Job %d is exiting an IO thread.\n", dequeuedJob->id);
        dequeuedJob->current_phase++;

        if (dequeuedJob->current_phase < NUM_PHASES) {
            if (dequeuedJob->phase_and_duration[0][dequeuedJob->current_phase] == 0) {
                printf("Job %d is entering the readyRunQueue.\n", dequeuedJob->id);
                enqueue(readyRunQueue, dequeuedJob);
            } else {
                printf("Job %d is entering the IOQueue.\n", dequeuedJob->id);
                enqueue(IOQueue, dequeuedJob);
            }
        } else {
            printf("Job %d is entering the finishedQueue.\n", dequeuedJob->id);
            enqueue(finishedQueue, dequeuedJob);
        }
    }

    return NULL;
}


int ids[SUBMITTER_THREAD_COUNT];

int main(void) {
    srand(time(NULL));

    readyRunQueue = initializeQueue();
    IOQueue = initializeQueue();
    finishedQueue = initializeQueue();

    pthread_t submitter_threads[SUBMITTER_THREAD_COUNT];
    pthread_t io_threads[IO_THREAD_COUNT];
    pthread_t cpu_threads[CPU_THREAD_COUNT];

    for (int i = 0; i < SUBMITTER_THREAD_COUNT; i++) {
        ids[i] = i;
        pthread_create(&submitter_threads[i], NULL, SubmissionThread, &ids[i]);
    }

    for (int i = 0; i < IO_THREAD_COUNT; i++) {
        pthread_create(&io_threads[i], NULL, IOThread, NULL);
    }

    for (int i = 0; i < CPU_THREAD_COUNT; i++) {
        pthread_create(&cpu_threads[i], NULL, CPUThread, NULL);
    }

    // Wait for all submitter threads to finish
    for (int i = 0; i < SUBMITTER_THREAD_COUNT; i++) {
        pthread_join(submitter_threads[i], NULL);
    }

    printf("Sending signal to end other threads...\n");
    // end all other threads
    jobs_active = false;

    // Wait for all io threads to finish
    for (int i = 0; i < IO_THREAD_COUNT; i++) {
        pthread_join(io_threads[i], NULL);
    }

    printf("All IO threads finished.\n");

    // Wait for all cpu threads to finish
    for (int i = 0; i < CPU_THREAD_COUNT; i++) {
        pthread_join(cpu_threads[i], NULL);
    }

    printf("All IO cpu finished.\n");
    printf("DONE!");
}