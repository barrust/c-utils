#include <stdio.h>
#include <stdlib.h>
#include "../src/minunit.h"
#include "../src/dllist.h"
#include "alloc_fail.h"

/* Allocation-failure tests for dllist; built and run by `make test-alloc` */

static int values[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};

typedef struct {
    dllist_t l;
} list_ctx;

static void setup_list(void* p) {
    ((list_ctx*)p)->l = dll_init();
}

static void teardown_list(void* p) {
    list_ctx* c = (list_ctx*)p;
    if (c->l != NULL)
        dll_free(c->l);
    c->l = NULL;
}

/* forward and backward traversal both match `expected[0..n)` */
static int __list_is(dllist_t l, int* const* expected, size_t n) {
    if (dll_num_elements(l) != n)
        return 1;
    dll_node* node = dll_first_node(l);
    size_t i;
    for (i = 0; i < n; ++i) {
        if (node == NULL || node->data != expected[i])
            return 1;
        node = node->next;
    }
    if (node != NULL)
        return 1;
    node = dll_last_node(l);
    for (i = n; i > 0; --i) {
        if (node == NULL || node->data != expected[i - 1])
            return 1;
        node = node->prev;
    }
    return node != NULL;
}


static int op_init_free(void* p) {
    (void)p;
    dllist_t l = dll_init();
    if (l != NULL)
        dll_free(l);
    return 0;
}

/* a failed insert must leave the list exactly as it was */
static int op_insert_keeps_list_consistent(void* p) {
    list_ctx* c = (list_ctx*)p;
    if (c->l == NULL)
        return 0;
    int* model[16];
    size_t n = 0;
    /* append, head, middle (from both ends) and negative indexes */
    int positions[10] = {-1, -1, 0, 1, -1, 2, 4, -2, 0, 3};
    int i;
    for (i = 0; i < 10; ++i) {
        int pos = positions[i];
        if (dll_insert(c->l, &values[i], pos) == DLL_SUCCESS) {
            size_t at = pos < 0 ? (size_t)((int)n + pos + 1) : (size_t)pos;
            if (at > n)
                at = n;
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


MU_TEST(test_init_free) {
    mu_assert_alloc_sweep(NULL, op_init_free, NULL, NULL);
}

MU_TEST(test_insert) {
    list_ctx c = {NULL};
    mu_assert_alloc_sweep(setup_list, op_insert_keeps_list_consistent, teardown_list, &c);
}


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_init_free);
    MU_RUN_TEST(test_insert);
}

int main(void) {
    printf("\nRunning dllist allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
