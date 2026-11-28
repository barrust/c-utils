#include <stdio.h>
#include <stdlib.h>
#include "../src/minunit.h"
#include "../src/queue.h"
#include "alloc_fail.h"

/* Allocation-failure tests for queue; built and run by `make test-alloc` */

static int values[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

static int op_init_free(void* p) {
    (void)p;
    queue_list_t q = q_init();
    if (q != NULL)
        q_free(q);
    return 0;
}

/* pushes that fail are simply missing; the rest come out in FIFO order */
static int op_push_pop_order(void* p) {
    (void)p;
    queue_list_t q = q_init();
    if (q == NULL)
        return 0;
    int* pushed[16];
    size_t n = 0, i;
    for (i = 0; i < 8; ++i) {
        if (q_push(q, &values[i]) == QUEUE_SUCCESS)
            pushed[n++] = &values[i];
        if (q_num_elements(q) != n)
            return 1;
    }
    int bad = 0;
    for (i = 0; i < n; ++i)
        bad |= (q_pop(q) != pushed[i]);
    bad |= (q_pop(q) != NULL);
    bad |= (q_first_node(q) != NULL || q_last_node(q) != NULL);
    q_free(q);
    return bad;
}


MU_TEST(test_init_free) {
    mu_assert_alloc_sweep(NULL, op_init_free, NULL, NULL);
}

MU_TEST(test_push_pop) {
    mu_assert_alloc_sweep(NULL, op_push_pop_order, NULL, NULL);
}


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_init_free);
    MU_RUN_TEST(test_push_pop);
}

int main(void) {
    printf("\nRunning queue allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
