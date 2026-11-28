#include <stdio.h>
#include <stdlib.h>
#include "../src/minunit.h"
#include "../src/stack.h"
#include "alloc_fail.h"

/* Allocation-failure tests for stack; built and run by `make test-alloc` */

static int values[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

static int op_init_free(void* p) {
    (void)p;
    stack_list_t s = stk_init();
    if (s != NULL)
        stk_free(s);
    return 0;
}

/* pushes that fail are simply missing; the rest come out in LIFO order */
static int op_push_pop_order(void* p) {
    (void)p;
    stack_list_t s = stk_init();
    if (s == NULL)
        return 0;
    int* pushed[16];
    size_t n = 0, i;
    for (i = 0; i < 8; ++i) {
        if (stk_push(s, &values[i]) == STACK_SUCCESS)
            pushed[n++] = &values[i];
        if (stk_num_elements(s) != n)
            return 1;
    }
    int bad = 0;
    for (i = n; i > 0; --i)
        bad |= (stk_pop(s) != pushed[i - 1]);
    bad |= (stk_pop(s) != NULL);
    bad |= (stk_first_node(s) != NULL);
    stk_free(s);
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
    printf("\nRunning stack allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
