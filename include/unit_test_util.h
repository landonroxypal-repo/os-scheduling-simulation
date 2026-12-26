#ifndef MIN_TEST_H
#define MIN_TEST_H

#include <stdio.h>

static int tests_run = 0;
static int tests_failed = 0;

#define ASSERT_EQ(expected, actual) do { \
    if ((expected) != (actual)) { \
        printf("  [FAIL] %s:%d: Expected %d, got %d\n", __FILE__, __LINE__, (expected), (actual)); \
        return 1; \
    } \
} while (0)

#define RUN_TEST(test_func) do { \
    tests_run++; \
    if (test_func() != 0) { \
        tests_failed++; \
    } else { \
        printf("  [PASS] %s\n", #test_func); \
    } \
} while (0)

#endif
