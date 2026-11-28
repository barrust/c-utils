#include <stdio.h>
#include <stdlib.h>
#include "../src/minunit.h"
#include "../src/llist.h"
#include "alloc_fail.h"

/* Allocation-failure tests for llist; built and run by `make test-alloc` */

static int values[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

typedef struct {
    llist_t l;
} list_ctx;

static void setup_list(void* p) {
    list_ctx* c = (list_ctx*)p;
    c->l = ll_init();
}

static void teardown_list(void* p) {
    list_ctx* c = (list_ctx*)p;
    if (c->l != NULL)
        ll_free(c->l);
    c->l = NULL;
}

/* the list matches `expected[0..n)` exactly */
static int __list_is(llist_t l, int* const* expected, size_t n) {
    if (ll_num_elements(l) != n)
        return 1;
    ll_node* node = ll_first_node(l);
    size_t i;
    for (i = 0; i < n; ++i) {
        if (node == NULL || node->data != expected[i])
            return 1;
        node = node->next;
    }
    return node != NULL;
}


/*******************************************************************************
*   operations
*******************************************************************************/
static int op_init_free(void* p) {
    (void)p;
    llist_t l = ll_init();
    if (l != NULL)
        ll_free(l);
    return 0;
}

static int op_init_and_append(void* p) {
    (void)p;
    llist_t l = ll_init();
    if (l == NULL)
        return 0;
    int i;
    for (i = 0; i < 3; ++i)
        ll_append(l, &values[i]);
    ll_free(l);
    return 0;
}

/* a failed insert must leave the list exactly as it was */
static int op_insert_keeps_list_consistent(void* p) {
    list_ctx* c = (list_ctx*)p;
    if (c->l == NULL)
        return 0;
    int* model[16];
    size_t n = 0;
    size_t positions[8] = {0, 0, 1, 99, 2, 0, 3, 1};  /* head, middle and past-the-end */
    int i;
    for (i = 0; i < 8; ++i) {
        size_t pos = positions[i];
        if (ll_insert(c->l, &values[i], pos) == LL_SUCCESS) {
            /* mirror ll_insert's semantics: idx past the end appends */
            size_t at = pos > n ? n : pos;
            size_t j;
            for (j = n; j > at; --j)
                model[j] = model[j - 1];
            model[at] = &values[i];
            ++n;
        }
        if (__list_is(c->l, model, n) != 0)
            return 1;
    }
    return 0;
}


/*******************************************************************************
*   tests
*******************************************************************************/
MU_TEST(test_harness_counts_allocations) {
    /* sanity check of the harness itself: ll_init + 3 appends = 4 allocations */
    cu_alloc_sweep_result res = cu_alloc_sweep(NULL, op_init_and_append, NULL, NULL);
    mu_assert_int_eq(4, res.allocations);
    mu_assert_int_eq(0, res.bad_run);
    /* 4 failing runs + 1 clean run, in each of the two modes */
    mu_assert_int_eq(10, res.runs);
}

MU_TEST(test_init_free) {
    mu_assert_alloc_sweep(NULL, op_init_free, NULL, NULL);
}

MU_TEST(test_insert) {
    list_ctx c = {NULL};
    mu_assert_alloc_sweep(setup_list, op_insert_keeps_list_consistent, teardown_list, &c);
}


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_harness_counts_allocations);
    MU_RUN_TEST(test_init_free);
    MU_RUN_TEST(test_insert);
}

int main(void) {
    printf("\nRunning llist allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
