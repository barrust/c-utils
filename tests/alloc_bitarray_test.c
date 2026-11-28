#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/minunit.h"
#include "../src/bitarray.h"
#include "alloc_fail.h"

/* Allocation-failure tests for bitarray; built and run by `make test-alloc` */

/* ba_init returns NULL, or a fully usable, cleared bit array */
static int op_init(void* p) {
    (void)p;
    bitarray_t ba = ba_init(100);
    if (ba == NULL)
        return 0;
    int bad = ba_number_bits(ba) != 100 || ba_number_bits_set(ba) != 0 || ba_get_bitarray(ba) == NULL;
    bad |= ba_set_bit(ba, 99) != BIT_SET;
    ba_free(ba);
    return bad;
}

typedef struct {
    bitarray_t ba;
} ba_ctx;

static void setup_ba(void* p) {
    ba_ctx* c = (ba_ctx*)p;
    c->ba = ba_init(10);
    if (c->ba != NULL) {
        ba_set_bit(c->ba, 0);
        ba_set_bit(c->ba, 9);
    }
}

static void teardown_ba(void* p) {
    ba_ctx* c = (ba_ctx*)p;
    if (c->ba != NULL)
        ba_free(c->ba);
    c->ba = NULL;
}

/* ba_to_string returns NULL or the correct string */
static int op_to_string(void* p) {
    ba_ctx* c = (ba_ctx*)p;
    if (c->ba == NULL)
        return 0;
    char* s = ba_to_string(c->ba);
    if (s == NULL)
        return 0;
    int bad = strcmp(s, "1000000001") != 0;
    free(s);
    return bad;
}


MU_TEST(test_init) {
    mu_assert_alloc_sweep(NULL, op_init, NULL, NULL);
}

MU_TEST(test_to_string) {
    ba_ctx c = {NULL};
    mu_assert_alloc_sweep(setup_ba, op_to_string, teardown_ba, &c);
}


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_init);
    MU_RUN_TEST(test_to_string);
}

int main(void) {
    printf("\nRunning bitarray allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
