#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/minunit.h"
#include "../src/permutations.h"
#include "alloc_fail.h"

/* Allocation-failure tests for permutations; built and run by `make test-alloc` */

/* perm_init returns NULL, or a fully usable permutation */
static int op_init(void* p) {
    (void)p;
    permutations_t perm = perm_init(4, "ACGT");
    if (perm == NULL)
        return 0;
    int bad = strcmp(perm_to_string(perm), "AAAA") != 0 || strcmp(perm_alphabet(perm), "ACGT") != 0;
    perm_add(perm, 5);
    bad |= strcmp(perm_to_string(perm), "AACC") != 0;
    perm_free(perm);
    return bad;
}


MU_TEST(test_init) {
    mu_assert_alloc_sweep(NULL, op_init, NULL, NULL);
}


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_init);
}

int main(void) {
    printf("\nRunning permutations allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
