#include <stdint.h>


#include "../src/minunit.h"
#include "../src/permutations.h"


permutations_t p;

void test_setup(void) {
    p = perm_init(8, "ATCG");
}

void test_teardown(void) {
    perm_free(p);
}


MU_TEST(test_default_setup) {
    mu_assert_not_null(p);
    mu_assert_int_eq(8, perm_input_size(p));\
    mu_assert_string_eq("ATCG", perm_alphabet(p));
    mu_assert_int_eq(4, perm_alphabet_length(p));
    const unsigned short* perm = perm_current_permutation(p);
    int i, res = 0;
    for (i = 0; i < 8; i++) {
        if (perm[i] != 0)
            ++res;
    }
    mu_assert_int_eq(0, res);
    mu_assert_string_eq("AAAAAAAA", perm_to_string(p));
}

MU_TEST(test_inc) {
    perm_inc(p);
    mu_assert_string_eq("AAAAAAAT", perm_to_string(p));
    perm_inc(p);
    mu_assert_string_eq("AAAAAAAC", perm_to_string(p));
    perm_inc(p);
    mu_assert_string_eq("AAAAAAAG", perm_to_string(p));
    perm_inc(p);
    mu_assert_string_eq("AAAAAATA", perm_to_string(p));
}

MU_TEST(test_add) {
    perm_add(p, 10);
    mu_assert_string_eq("AAAAAACC", perm_to_string(p));
    perm_add(p, 100);
    mu_assert_string_eq("AAAATCGC", perm_to_string(p));
    perm_add(p, 1000);
    mu_assert_string_eq("AATATTTC", perm_to_string(p));
}

MU_TEST(test_add_overflow) {
    perm_add(p, 65535); // this should be everything!
    mu_assert_string_eq("GGGGGGGG", perm_to_string(p));
    /* wrap around! */
    perm_inc(p);
    mu_assert_string_eq("AAAAAAAA", perm_to_string(p));
    perm_add(p, 100);
    mu_assert_string_eq("AAAATCTA", perm_to_string(p));
}

MU_TEST(test_dec) {
    perm_add(p, 65535); // setup something to test
    mu_assert_string_eq("GGGGGGGG", perm_to_string(p));

    perm_dec(p);
    mu_assert_string_eq("GGGGGGGC", perm_to_string(p));
    perm_dec(p);
    mu_assert_string_eq("GGGGGGGT", perm_to_string(p));
    perm_dec(p);
    mu_assert_string_eq("GGGGGGGA", perm_to_string(p));
    perm_dec(p);
    mu_assert_string_eq("GGGGGGCG", perm_to_string(p));
}

MU_TEST(test_sub) {
    perm_add(p, 65535);

    perm_sub(p, 10);
    mu_assert_string_eq("GGGGGGTT", perm_to_string(p));
    perm_sub(p, 100);
    mu_assert_string_eq("GGGGCTAT", perm_to_string(p));
    perm_sub(p, 1000);
    mu_assert_string_eq("GGCGCCCT", perm_to_string(p));
}

MU_TEST(test_sub_overflow) {
    perm_add(p, 10);
    mu_assert_string_eq("AAAAAACC", perm_to_string(p));

    perm_sub(p, 10); // show we went down to the 0 position
    mu_assert_string_eq("AAAAAAAA", perm_to_string(p));
    perm_dec(p);
    mu_assert_string_eq("AAAAAAAA", perm_to_string(p));
    perm_dec(p);
    mu_assert_string_eq("AAAAAAAA", perm_to_string(p));
    perm_dec(p);
    mu_assert_string_eq("AAAAAAAA", perm_to_string(p));
    perm_sub(p, 100);
    mu_assert_string_eq("AAAAAAAA", perm_to_string(p));
}

MU_TEST(test_sub_past_zero_updates_string) {
    perm_add(p, 2);
    mu_assert_string_eq("AAAAAAAC", perm_to_string(p));
    perm_sub(p, 5);
    mu_assert_string_eq("AAAAAAAA", perm_to_string(p));
    const unsigned short* perm = perm_current_permutation(p);
    int i;
    for (i = 0; i < 8; i++)
        mu_assert_int_eq(0, perm[i]);
}

MU_TEST(test_single_position_wraps) {
    permutations_t q = perm_init(1, "ab");
    mu_assert_string_eq("a", perm_to_string(q));
    perm_inc(q);
    mu_assert_string_eq("b", perm_to_string(q));
    perm_inc(q);
    mu_assert_string_eq("a", perm_to_string(q));
    perm_add(q, 3);
    mu_assert_string_eq("b", perm_to_string(q));
    perm_sub(q, 5);
    mu_assert_string_eq("a", perm_to_string(q));
    perm_free(q);
}

MU_TEST(test_zero_length_input) {
    permutations_t q = perm_init(0, "ab");
    mu_assert_not_null(q);
    perm_inc(q);
    perm_add(q, 10);
    perm_dec(q);
    mu_assert_string_eq("", perm_to_string(q));
    perm_free(q);
}

MU_TEST(test_empty_alphabet) {
    permutations_t q = perm_init(3, "");
    mu_assert_not_null(q);
    perm_inc(q);
    perm_dec(q);
    mu_assert_int_eq(0, perm_alphabet_length(q));
    perm_free(q);
}

MU_TEST(test_null_alphabet) {
    mu_assert_null(perm_init(3, NULL));
}

MU_TEST(test_add_sub_match_repeated_inc_dec) {
    /* perm_add / perm_sub do the arithmetic directly now; they must land
       exactly where repeated perm_inc / perm_dec would, including wrapping
       (perm_add) and stopping at the first permutation (perm_sub) */
    size_t steps[] = {0, 1, 2, 26, 27, 728, 729, 730, 1000, 2500};
    size_t k, i;
    for (k = 0; k < sizeof(steps) / sizeof(steps[0]); k++) {
        permutations_t a = perm_init(6, "ACG");   /* 3^6 = 729 permutations */
        permutations_t b = perm_init(6, "ACG");
        perm_add(a, steps[k]);
        for (i = 0; i < steps[k]; i++)
            perm_inc(b);
        mu_assert_string_eq(perm_to_string(b), perm_to_string(a));

        perm_add(a, 500);  /* somewhere in the middle */
        perm_add(b, 500);
        perm_sub(a, steps[k]);
        for (i = 0; i < steps[k]; i++)
            perm_dec(b);
        mu_assert_string_eq(perm_to_string(b), perm_to_string(a));
        perm_free(a);
        perm_free(b);
    }
}

MU_TEST(test_add_sub_huge) {
    permutations_t q = perm_init(4, "AT");   /* 2^4 = 16 permutations */
    perm_add(q, SIZE_MAX);                   /* SIZE_MAX mod 16 == 15 */
    mu_assert_string_eq("TTTT", perm_to_string(q));
    perm_sub(q, SIZE_MAX);                   /* far past the first: stops there */
    mu_assert_string_eq("AAAA", perm_to_string(q));
    perm_free(q);

    /* would take ages one step at a time */
    q = perm_init(32, "ACGT");
    perm_add(q, (size_t)1000000000000ULL);
    perm_sub(q, (size_t)999999999999ULL);
    mu_assert_string_eq("AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAC", perm_to_string(q));
    perm_free(q);
}

/*******************************************************************************
*    Test Suite Setup
*******************************************************************************/
MU_TEST_SUITE(test_suite) {
    MU_SUITE_CONFIGURE(&test_setup, &test_teardown);

    /* setup */
    MU_RUN_TEST(test_default_setup);

    /* increment & add */
    MU_RUN_TEST(test_inc);
    MU_RUN_TEST(test_add);
    MU_RUN_TEST(test_add_overflow);

    /* decrement & subtract */
    MU_RUN_TEST(test_dec);
    MU_RUN_TEST(test_sub);
    MU_RUN_TEST(test_sub_overflow);
    MU_RUN_TEST(test_sub_past_zero_updates_string);

    /* edge cases */
    MU_RUN_TEST(test_single_position_wraps);
    MU_RUN_TEST(test_zero_length_input);
    MU_RUN_TEST(test_empty_alphabet);
    MU_RUN_TEST(test_null_alphabet);
    MU_RUN_TEST(test_add_sub_match_repeated_inc_dec);
    MU_RUN_TEST(test_add_sub_huge);
}


int main(void) {
    printf("\nRunning permutations tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
