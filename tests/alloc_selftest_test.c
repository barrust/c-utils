#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/minunit.h"
#include "alloc_fail.h"

/*  Harness self-test, run first by `make test-alloc`: every allocating
    function that tests/alloc_override.h redirects is really intercepted
    (counted as exactly one allocation, and can be made to fail). */

/* implemented in alloc_selftest_lib.c, which is compiled with the override */
char* st_strdup(const char* s);
char* st_win_strdup(const char* s);
char* st_strndup(const char* s, size_t n);
int*  st_reallocarray(size_t num);
char* st_asprintf(int value);
char* st_vasprintf(const char* fmt, ...);

static int __null_or_eq(char* res, const char* expected) {
    if (res == NULL)
        return 0;
    int bad = strcmp(res, expected) != 0;
    free(res);
    return bad;
}

static int op_strdup(void* p)     { (void)p; return __null_or_eq(st_strdup("hello"), "hello"); }
static int op_win_strdup(void* p) { (void)p; return __null_or_eq(st_win_strdup("hello"), "hello"); }
static int op_strndup(void* p)    { (void)p; return __null_or_eq(st_strndup("hello world", 5), "hello"); }
static int op_asprintf(void* p)   { (void)p; return __null_or_eq(st_asprintf(42), "value=42"); }
static int op_vasprintf(void* p)  { (void)p; return __null_or_eq(st_vasprintf("%s-%d", "abc", 7), "abc-7"); }

static int op_reallocarray(void* p) {
    (void)p;
    int* arr = st_reallocarray(8);
    if (arr == NULL)
        return 0;
    arr[7] = 7;  /* the whole array is usable (ASan would flag a short one) */
    free(arr);
    return 0;
}

/* intercepted means: exactly one counted allocation, and failing it is handled */
#define assert_intercepted(op) MU__SAFE_BLOCK(\
    cu_alloc_sweep_result r = cu_alloc_sweep(NULL, (op), NULL, NULL);\
    mu_assert(r.allocations == 1, #op " was not intercepted as exactly one allocation");\
    mu_assert(r.bad_run == 0, #op " gave a wrong result");\
)

MU_TEST(test_strdup)       { assert_intercepted(op_strdup); }
MU_TEST(test_win_strdup)   { assert_intercepted(op_win_strdup); }
MU_TEST(test_strndup)      { assert_intercepted(op_strndup); }
MU_TEST(test_reallocarray) { assert_intercepted(op_reallocarray); }
MU_TEST(test_asprintf)     { assert_intercepted(op_asprintf); }
MU_TEST(test_vasprintf)    { assert_intercepted(op_vasprintf); }


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_strdup);
    MU_RUN_TEST(test_win_strdup);
    MU_RUN_TEST(test_strndup);
    MU_RUN_TEST(test_reallocarray);
    MU_RUN_TEST(test_asprintf);
    MU_RUN_TEST(test_vasprintf);
}

int main(void) {
    printf("\nRunning allocation-failure harness self-test...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
