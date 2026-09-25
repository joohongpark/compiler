#ifndef TEST_RUNNER_H
#define TEST_RUNNER_H

#include <stdio.h>

static int test_failures = 0;

#define CHECK(expr)                                                  \
    do {                                                             \
        if (!(expr)) {                                               \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #expr);   \
            test_failures += 1;                                      \
        }                                                            \
    } while (0)

static int test_summary(void) {
    if (test_failures == 0) {
        printf("all tests passed\n");
        return 0;
    }
    printf("%d failure(s)\n", test_failures);
    return 1;
}

#endif
