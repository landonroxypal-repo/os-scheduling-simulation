#include <assert.h>
#include <stdio.h>
#include "../include/unit_test_util.h"
#include "../include/job_queue.h"

/*
 * Note: queues are intentionally not freed in these tests. If a bug in the
 * queue writes outside queue_array, it can corrupt the heap, and a later
 * free() would crash the whole test binary instead of reporting a failure.
 * The OS reclaims everything when the test process exits.
 */

#define ASSERT_PTR_EQ(expected, actual) do { \
    const void *e_ = (const void *)(expected); \
    const void *a_ = (const void *)(actual); \
    if (e_ != a_) { \
        printf("  [FAIL] %s:%d: Expected pointer %p, got %p\n", __FILE__, __LINE__, e_, a_); \
        return 1; \
    } \
} while (0)

#define ASSERT_NOT_NULL(ptr) do { \
    if ((ptr) == NULL) { \
        printf("  [FAIL] %s:%d: Expected non-NULL pointer\n", __FILE__, __LINE__); \
        return 1; \
    } \
} while (0)

/* Pool of jobs with distinct ids so tests can check identity and order. */
#define JOB_POOL_SIZE (QUEUE_SIZE * 3)
static Job job_pool[JOB_POOL_SIZE];

static void init_job_pool(void) {
    for (int i = 0; i < JOB_POOL_SIZE; i++) {
        job_pool[i].id = i;
        job_pool[i].current_phase = 0;
        job_pool[i].is_completed = 0;
    }
}

/* ---------- initializeQueue / isEmpty / isFull ---------- */

int test_initial_state(void) {
    Queue *q = initializeQueue();

    if (q == NULL) {
        printf("Memory allocation failed!\n");
        return 1;
    }

    ASSERT_EQ(true, isEmpty(q));
    ASSERT_EQ(false, isFull(q));

    return 0;
}

int test_initialize_returns_distinct_queues(void) {
    Queue *a = initializeQueue();
    Queue *b = initializeQueue();
    ASSERT_NOT_NULL(a);
    ASSERT_NOT_NULL(b);

    if (a == b) {
        printf("  [FAIL] %s:%d: Two initializeQueue() calls returned the same pointer\n", __FILE__, __LINE__);
        return 1;
    }

    /* Enqueuing into one queue must not affect the other. */
    enqueue(a, &job_pool[0]);
    ASSERT_EQ(false, isEmpty(a));
    ASSERT_EQ(true, isEmpty(b));

    return 0;
}

/* ---------- operations on an empty queue ---------- */

int test_dequeue_empty_returns_null(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    Job *j = dequeue(q);
    ASSERT_PTR_EQ(NULL, j);

    /* The failed dequeue must leave the queue in a valid empty state. */
    ASSERT_EQ(true, isEmpty(q));
    ASSERT_EQ(false, isFull(q));

    return 0;
}

int test_peek_empty_returns_null(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    ASSERT_PTR_EQ(NULL, peek(q));
    ASSERT_EQ(true, isEmpty(q));

    return 0;
}

/* ---------- enqueue / peek / dequeue basics ---------- */

int test_enqueue_makes_queue_non_empty(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    enqueue(q, &job_pool[0]);

    ASSERT_EQ(false, isEmpty(q));
    ASSERT_EQ(false, isFull(q));

    return 0;
}

int test_peek_returns_front_without_removing(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    enqueue(q, &job_pool[0]);
    enqueue(q, &job_pool[1]);

    ASSERT_PTR_EQ(&job_pool[0], peek(q));
    /* Peeking twice must return the same job and not consume it. */
    ASSERT_PTR_EQ(&job_pool[0], peek(q));
    ASSERT_EQ(false, isEmpty(q));

    Job *j = dequeue(q);
    ASSERT_PTR_EQ(&job_pool[0], j);

    return 0;
}

int test_dequeue_returns_enqueued_job(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    enqueue(q, &job_pool[7]);
    Job *j = dequeue(q);

    ASSERT_PTR_EQ(&job_pool[7], j);
    ASSERT_NOT_NULL(j);
    ASSERT_EQ(7, j->id);

    return 0;
}

int test_empty_after_draining(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    enqueue(q, &job_pool[0]);
    enqueue(q, &job_pool[1]);
    enqueue(q, &job_pool[2]);

    (void)dequeue(q);
    (void)dequeue(q);
    ASSERT_EQ(false, isEmpty(q));
    (void)dequeue(q);

    ASSERT_EQ(true, isEmpty(q));
    ASSERT_EQ(false, isFull(q));
    ASSERT_PTR_EQ(NULL, dequeue(q));

    return 0;
}

/* ---------- ordering ---------- */

int test_fifo_order(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    for (int i = 0; i < 10; i++) {
        enqueue(q, &job_pool[i]);
    }

    for (int i = 0; i < 10; i++) {
        Job *front = peek(q);
        ASSERT_PTR_EQ(&job_pool[i], front);

        Job *j = dequeue(q);
        ASSERT_PTR_EQ(&job_pool[i], j);
    }

    ASSERT_EQ(true, isEmpty(q));

    return 0;
}

int test_interleaved_enqueue_dequeue(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);
    Job *j;

    enqueue(q, &job_pool[0]);
    enqueue(q, &job_pool[1]);
    j = dequeue(q);
    ASSERT_PTR_EQ(&job_pool[0], j);

    enqueue(q, &job_pool[2]);
    ASSERT_PTR_EQ(&job_pool[1], peek(q));
    j = dequeue(q);
    ASSERT_PTR_EQ(&job_pool[1], j);
    j = dequeue(q);
    ASSERT_PTR_EQ(&job_pool[2], j);

    ASSERT_EQ(true, isEmpty(q));

    enqueue(q, &job_pool[3]);
    ASSERT_PTR_EQ(&job_pool[3], peek(q));
    j = dequeue(q);
    ASSERT_PTR_EQ(&job_pool[3], j);
    ASSERT_EQ(true, isEmpty(q));

    return 0;
}

/* ---------- capacity ---------- */

/*
 * Fills the queue until isFull() reports true. Returns the number of jobs
 * enqueued, or -1 if the queue never reported full within QUEUE_SIZE inserts.
 * A head/tail ring buffer may hold either QUEUE_SIZE or QUEUE_SIZE - 1 items
 * depending on design, so both are accepted.
 */
static int fill_queue(Queue *q) {
    for (int i = 0; i < QUEUE_SIZE; i++) {
        if (isFull(q)) {
            return i;
        }
        enqueue(q, &job_pool[i]);
    }
    return isFull(q) ? QUEUE_SIZE : -1;
}

/* Prints a clear failure message for a bad fill_queue() result. */
static void report_bad_fill(const char *file, int line, int count) {
    if (count < 0) {
        printf("  [FAIL] %s:%d: isFull() never returned true after %d enqueues\n",
               file, line, QUEUE_SIZE);
    } else {
        printf("  [FAIL] %s:%d: isFull() returned true after only %d enqueues (expected %d or %d)\n",
               file, line, count, QUEUE_SIZE - 1, QUEUE_SIZE);
    }
}

int test_fill_to_capacity(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    int count = fill_queue(q);
    if (count < QUEUE_SIZE - 1) {
        report_bad_fill(__FILE__, __LINE__, count);
        return 1;
    }

    ASSERT_EQ(true, isFull(q));
    ASSERT_EQ(false, isEmpty(q));

    return 0;
}

int test_enqueue_when_full_is_rejected(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    int count = fill_queue(q);
    if (count < QUEUE_SIZE - 1) {
        report_bad_fill(__FILE__, __LINE__, count);
        return 1;
    }

    /* This extra job must not overwrite anything already in the queue. */
    Job *extra = &job_pool[JOB_POOL_SIZE - 1];
    enqueue(q, extra);
    ASSERT_EQ(true, isFull(q));
    ASSERT_PTR_EQ(&job_pool[0], peek(q));

    /* Every original job must come out in order, and the extra must not. */
    for (int i = 0; i < count; i++) {
        Job *j = dequeue(q);
        ASSERT_PTR_EQ(&job_pool[i], j);
    }
    ASSERT_EQ(true, isEmpty(q));
    ASSERT_PTR_EQ(NULL, dequeue(q));

    return 0;
}

int test_not_full_after_dequeue_from_full(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    int count = fill_queue(q);
    if (count < QUEUE_SIZE - 1) {
        report_bad_fill(__FILE__, __LINE__, count);
        return 1;
    }

    Job *j = dequeue(q);
    ASSERT_PTR_EQ(&job_pool[0], j);
    ASSERT_EQ(false, isFull(q));
    ASSERT_EQ(false, isEmpty(q));

    /* There is room again, so one more enqueue must succeed and refill it. */
    Job *extra = &job_pool[JOB_POOL_SIZE - 1];
    enqueue(q, extra);
    ASSERT_EQ(true, isFull(q));

    return 0;
}

/* ---------- wrap-around ---------- */

int test_wraparound_preserves_fifo(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    /*
     * Keep a few items in flight while pushing well past QUEUE_SIZE total
     * inserts, forcing head and tail to wrap around the array several times.
     */
    const int in_flight = 5;
    int next_in = 0;
    int next_out = 0;

    for (; next_in < in_flight; next_in++) {
        enqueue(q, &job_pool[next_in]);
    }

    while (next_in < JOB_POOL_SIZE) {
        Job *j = dequeue(q);
        ASSERT_PTR_EQ(&job_pool[next_out], j);
        next_out++;

        enqueue(q, &job_pool[next_in]);
        next_in++;

        ASSERT_PTR_EQ(&job_pool[next_out], peek(q));
    }

    while (next_out < JOB_POOL_SIZE) {
        Job *j = dequeue(q);
        ASSERT_PTR_EQ(&job_pool[next_out], j);
        next_out++;
    }

    ASSERT_EQ(true, isEmpty(q));
    ASSERT_EQ(false, isFull(q));

    return 0;
}

int test_fill_drain_repeatedly(void) {
    Queue *q = initializeQueue();
    ASSERT_NOT_NULL(q);

    /* Fill and fully drain three times; state must reset correctly each round. */
    for (int round = 0; round < 3; round++) {
        int count = fill_queue(q);
        if (count < QUEUE_SIZE - 1) {
            report_bad_fill(__FILE__, __LINE__, count);
            return 1;
        }

        for (int i = 0; i < count; i++) {
            Job *j = dequeue(q);
            ASSERT_PTR_EQ(&job_pool[i], j);
        }

        ASSERT_EQ(true, isEmpty(q));
        ASSERT_EQ(false, isFull(q));
    }

    return 0;
}

int main(void) {
    init_job_pool();

    printf("Running tests...\n");
    RUN_TEST(test_initial_state);
    RUN_TEST(test_initialize_returns_distinct_queues);
    RUN_TEST(test_dequeue_empty_returns_null);
    RUN_TEST(test_peek_empty_returns_null);
    RUN_TEST(test_enqueue_makes_queue_non_empty);
    RUN_TEST(test_peek_returns_front_without_removing);
    RUN_TEST(test_dequeue_returns_enqueued_job);
    RUN_TEST(test_empty_after_draining);
    RUN_TEST(test_fifo_order);
    RUN_TEST(test_interleaved_enqueue_dequeue);
    RUN_TEST(test_fill_to_capacity);
    RUN_TEST(test_enqueue_when_full_is_rejected);
    RUN_TEST(test_not_full_after_dequeue_from_full);
    RUN_TEST(test_wraparound_preserves_fifo);
    RUN_TEST(test_fill_drain_repeatedly);

    printf("\nSummary: %d run, %d failed\n", tests_run, tests_failed);
    return tests_failed > 0 ? 1 : 0; // Non-zero exit code fails CI pipelines
}
