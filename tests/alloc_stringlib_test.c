#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/minunit.h"
#include "../src/stringlib.h"
#include "alloc_fail.h"

/* Allocation-failure tests for stringlib; built and run by `make test-alloc` */

/* `res` is NULL or equal to `expected`; frees res */
static int __null_or_eq(char* res, const char* expected) {
    if (res == NULL)
        return 0;
    int bad = strcmp(res, expected) != 0;
    free(res);
    return bad;
}

static int op_duplicate(void* p) {
    (void)p;
    return __null_or_eq(s_duplicate("hello world"), "hello world");
}

static int op_snprintf(void* p) {
    (void)p;
    return __null_or_eq(s_snprintf("%s-%d", "abc", 42), "abc-42");
}

static int op_concat(void* p) {
    (void)p;
    return __null_or_eq(s_concat("foo", "bar"), "foobar");
}

static int op_extract_substring(void* p) {
    (void)p;
    int bad = __null_or_eq(s_extract_substring("hello world", 6, 3), "wor");
    bad |= __null_or_eq(s_extract_substring_c("hello world", 'w', 100), "world");
    bad |= __null_or_eq(s_extract_substring_str("hello world", "lo", 4), "lo w");
    return bad;
}

typedef struct {
    char* s;
} str_ctx;

static void setup_foo(void* p) {
    ((str_ctx*)p)->s = s_duplicate("foo");
}

static void teardown_str(void* p) {
    str_ctx* c = (str_ctx*)p;
    free(c->s);
    c->s = NULL;
}

/* s_append returns the joined string, or NULL leaving the original intact */
static int op_append(void* p) {
    str_ctx* c = (str_ctx*)p;
    if (c->s == NULL)
        return 0;
    char* res = s_append(c->s, "bar");
    if (res == NULL)
        return strcmp(c->s, "foo") != 0;
    c->s = res;
    return strcmp(c->s, "foobar") != 0;
}

/* s_append_alt updates *s1 on success, leaves it intact on failure */
static int op_append_alt(void* p) {
    str_ctx* c = (str_ctx*)p;
    if (c->s == NULL)
        return 0;
    char* res = s_append_alt(&c->s, "bar");
    if (res == NULL)
        return strcmp(c->s, "foo") != 0;
    return res != c->s || strcmp(c->s, "foobar") != 0;
}

/* appending to a NULL string allocates a new one (s_append_alt's calloc path) */
static int op_append_to_null(void* p) {
    (void)p;
    char* s = NULL;
    char* res = s_append_alt(&s, "bar");
    if (res == NULL)
        return s != NULL;  /* nothing was allocated */
    int bad = res != s || strcmp(s, "bar") != 0;
    free(s);
    bad |= __null_or_eq(s_append(NULL, "baz"), "baz");
    return bad;
}

/* comparing cannot report an error, so it must always give the right answer */
static int op_cmp_case_insensitive(void* p) {
    (void)p;
    int bad = s_cmp_alt("Hello World", "hello world", CASE_INSENSITIVE) != 0;
    bad |= s_cmp_alt("abc", "ABD", CASE_INSENSITIVE) >= 0;
    bad |= s_cmp_alt("b", "A", CASE_INSENSITIVE) <= 0;
    return bad;
}

/* split results are NULL (with *num == 0), or complete and correct */
static int __split_is(char** res, int num, const char* const* expected, int n) {
    if (res == NULL)
        return num != 0;
    int bad = num != n, i;
    for (i = 0; i < num; ++i)
        bad |= res[i] == NULL || (i < n && strcmp(res[i], expected[i]) != 0);
    if (!bad)
        s_free_array_of_strings(res, num);
    return bad;  /* on a bad result, leak rather than free garbage */
}

static int op_split(void* p) {
    (void)p;
    const char* tokens[] = {"a", "bb", "ccc", "d"};
    const char* lines[] = {"line one", "line two", "line three"};
    int num = -1, bad = 0;
    char** res = s_split_string_c("a,bb,,ccc,d", ',', &num);
    bad |= __split_is(res, num, tokens, 4);
    num = -1;
    res = s_split_string_str("a::bb::::ccc::d", "::", &num);
    bad |= __split_is(res, num, tokens, 4);
    num = -1;
    res = s_split_string_any("a bb\t\tccc\nd", NULL, &num);
    bad |= __split_is(res, num, tokens, 4);
    num = -1;
    res = s_split_lines("line one\nline two\r\n\nline three\n", &num);
    bad |= __split_is(res, num, lines, 3);
    return bad;
}


MU_TEST(test_duplicate) {
    mu_assert_alloc_sweep(NULL, op_duplicate, NULL, NULL);
}

MU_TEST(test_snprintf) {
    mu_assert_alloc_sweep(NULL, op_snprintf, NULL, NULL);
}

MU_TEST(test_concat) {
    mu_assert_alloc_sweep(NULL, op_concat, NULL, NULL);
}

MU_TEST(test_extract_substring) {
    mu_assert_alloc_sweep(NULL, op_extract_substring, NULL, NULL);
}

MU_TEST(test_append) {
    str_ctx c = {NULL};
    mu_assert_alloc_sweep(setup_foo, op_append, teardown_str, &c);
}

MU_TEST(test_append_alt) {
    str_ctx c = {NULL};
    mu_assert_alloc_sweep(setup_foo, op_append_alt, teardown_str, &c);
}

MU_TEST(test_append_to_null) {
    mu_assert_alloc_sweep(NULL, op_append_to_null, NULL, NULL);
}

MU_TEST(test_cmp_case_insensitive) {
    /* it is fine for the compare not to allocate at all, so don't use
       mu_assert_alloc_sweep (which requires at least one allocation) */
    cu_alloc_sweep_result res = cu_alloc_sweep(NULL, op_cmp_case_insensitive, NULL, NULL);
    mu_assert(res.bad_run == 0, "s_cmp_alt gave a wrong result when an allocation failed");
}

MU_TEST(test_split) {
    mu_assert_alloc_sweep(NULL, op_split, NULL, NULL);
}


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_duplicate);
    MU_RUN_TEST(test_snprintf);
    MU_RUN_TEST(test_concat);
    MU_RUN_TEST(test_extract_substring);
    MU_RUN_TEST(test_append);
    MU_RUN_TEST(test_append_alt);
    MU_RUN_TEST(test_append_to_null);
    MU_RUN_TEST(test_cmp_case_insensitive);
    MU_RUN_TEST(test_split);
}

int main(void) {
    printf("\nRunning stringlib allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
