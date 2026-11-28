#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "../src/minunit.h"
#include "../src/fileutils.h"
#include "alloc_fail.h"

/*  Allocation-failure tests for fileutils; built and run by `make test-alloc`
    from the tests directory, using the fixtures in tests/tmp */

#define SEP_STR(a, b) a FS_SEP b
#if defined(__WIN32__) || defined(_WIN32) || defined(__WIN64__) || defined(_WIN64)
    #define FS_SEP "\\"
#else
    #define FS_SEP "/"
#endif

static const char* fixture_dir = "tmp";
static const char* fixture_file = SEP_STR("tmp", "test.txt");

typedef struct {
    char* expected;     /* computed in setup with the real allocator */
    char* expected2;
    char* scratch;      /* a scratch path to create / remove */
} fs_ctx;

static void teardown_ctx(void* p) {
    fs_ctx* c = (fs_ctx*)p;
    free(c->expected);
    free(c->expected2);
    if (c->scratch != NULL) {
        fs_rmdir_alt(c->scratch, true);
        free(c->scratch);
    }
    c->expected = c->expected2 = c->scratch = NULL;
}

/* `res` is NULL or equal to `expected`; frees res */
static int __null_or_eq(char* res, const char* expected) {
    if (res == NULL)
        return 0;
    int bad = expected == NULL || strcmp(res, expected) != 0;
    free(res);
    return bad;
}


/*******************************************************************************
*   paths
*******************************************************************************/
static void setup_cwd(void* p) {
    ((fs_ctx*)p)->expected = fs_cwd();
}

static int op_cwd(void* p) {
    return __null_or_eq(fs_cwd(), ((fs_ctx*)p)->expected);
}

static void setup_resolve(void* p) {
    fs_ctx* c = (fs_ctx*)p;
    c->expected = fs_resolve_path(fixture_file);
    c->expected2 = fs_resolve_path(SEP_STR("does_not_exist", "a.txt"));
}

static int op_resolve(void* p) {
    fs_ctx* c = (fs_ctx*)p;
    int bad = __null_or_eq(fs_resolve_path(fixture_file), c->expected);
    bad |= __null_or_eq(fs_resolve_path(SEP_STR("does_not_exist", "a.txt")), c->expected2);
    return bad;
}

static int op_combine_and_mode(void* p) {
    (void)p;
    int bad = __null_or_eq(fs_combine_filepath("dir", "file.txt"), SEP_STR("dir", "file.txt"));
    bad |= __null_or_eq(fs_combine_filepath(NULL, "file.txt"), "file.txt");
    bad |= __null_or_eq(fs_mode_to_string(0755), "-rwxr-xr-x");
    return bad;
}

static int op_identify(void* p) {
    (void)p;
    /* identifying a path can't report "out of memory", so it must not need
       to allocate for an ordinary path */
    int bad = fs_identify_path(fixture_file) != FS_FILE;
    bad |= fs_identify_path(fixture_dir) != FS_DIRECTORY;
    return bad;
}


/*******************************************************************************
*   listing / file_t / dir_t
*******************************************************************************/
static int op_list_dir(void* p) {
    (void)p;
    int items = -1;
    char** res = fs_list_dir(fixture_dir, &items);
    if (res == NULL)
        return items != 0;
    /* a listing is all or nothing */
    int bad = items != 3, i;
    bad |= items >= 3 && (strcmp(res[0], ".gitkeep") != 0 || strcmp(res[1], "lvl2") != 0 || strcmp(res[2], "test.txt") != 0);
    for (i = 0; i < items; ++i)
        free(res[i]);
    free(res);
    return bad;
}

static int op_file(void* p) {
    (void)p;
    file_t f = f_init(fixture_file);
    if (f == NULL)
        return 0;
    int bad = f_filename(f) == NULL || strcmp(f_filename(f), "test.txt") != 0 || strcmp(f_extension(f), "txt") != 0;
    const char* buf = f_read_file(f);
    if (buf != NULL)
        bad |= strlen(buf) != f_filesize(f) || strncmp(buf, "Lorem ipsum dolor", 17) != 0;
    char** lines = f_parse_lines(f);
    if (lines != NULL)
        bad |= f_number_lines(f) != 5 || strlen(lines[4]) != 452;
    else
        bad |= f_number_lines(f) != 0 || f_lines(f) != NULL;
    f_free(f);
    return bad;
}

/* a directory with more entries than __fs_list_dir's initial capacity (10),
   so listing it has to grow the array */
#define MANY_ENTRIES 25

static void setup_many(void* p) {
    fs_ctx* c = (fs_ctx*)p;
    c->scratch = fs_resolve_path(SEP_STR("tmp", "alloc-many"));
    fs_rmdir_alt(c->scratch, true);
    fs_mkdir(c->scratch, false);
    char name[32];
    int i;
    for (i = 0; i < MANY_ENTRIES; ++i) {
        snprintf(name, sizeof(name), "f%02d.txt", i);
        char* file = fs_combine_filepath(c->scratch, name);
        fs_touch(file);
        free(file);
    }
}

static int __many_listing_ok(char** items, int num) {
    if (num != MANY_ENTRIES)
        return 0;
    char name[32];
    int i;
    for (i = 0; i < MANY_ENTRIES; ++i) {
        snprintf(name, sizeof(name), "f%02d.txt", i);
        if (strcmp(items[i], name) != 0)
            return 0;
    }
    return 1;
}

static int op_list_many(void* p) {
    fs_ctx* c = (fs_ctx*)p;
    int items = -1, bad = 0, i;
    char** res = fs_list_dir(c->scratch, &items);
    if (res == NULL) {
        bad |= items != 0;
    } else {
        bad |= !__many_listing_ok(res, items);
        for (i = 0; i < items; ++i)
            free(res[i]);
        free(res);
    }

    dir_t d = d_init(c->scratch);
    if (d != NULL) {
        bad |= d_num_items(d) != 0 && !(__many_listing_ok(d_list_dir(d), d_num_items(d)) && d_num_files(d) == MANY_ENTRIES);
        d_free(d);
    }
    return bad;
}

static int __dir_listing_ok(dir_t d) {
    return d_num_items(d) == 3 && d_num_dirs(d) == 1 && d_num_files(d) == 2 &&
           strcmp(d_dirs(d)[0], "lvl2") == 0 && strcmp(d_files(d)[1], "test.txt") == 0;
}

static int op_dir(void* p) {
    (void)p;
    dir_t d = d_init(fixture_dir);
    if (d == NULL)
        return 0;
    /* d_init may fail to list (an empty listing); a listing must be complete */
    int bad = d_num_items(d) != 0 && !__dir_listing_ok(d);
    int before = d_num_items(d);
    if (d_update_list(d) == FS_SUCCESS)
        bad |= !__dir_listing_ok(d);
    else
        bad |= d_num_items(d) != before;  /* a failed update leaves the old listing */
    d_free(d);
    return bad;
}


/*******************************************************************************
*   creating / removing trees
*******************************************************************************/
static void setup_mkdir(void* p) {
    fs_ctx* c = (fs_ctx*)p;
    c->scratch = fs_resolve_path(SEP_STR("tmp", "alloc-scratch"));
    fs_rmdir_alt(c->scratch, true);
    c->expected = fs_combine_filepath(c->scratch, SEP_STR("a", "b"));
}

static int op_mkdir_recursive(void* p) {
    fs_ctx* c = (fs_ctx*)p;
    int res = fs_mkdir(c->expected, true);
    /* claiming success means the directory exists */
    return res == FS_SUCCESS && fs_identify_path(c->expected) != FS_DIRECTORY;
}

static void setup_tree(void* p) {
    fs_ctx* c = (fs_ctx*)p;
    setup_mkdir(p);
    fs_mkdir(c->expected, true);
    char* file = fs_combine_filepath(c->expected, "file.txt");
    fs_touch(file);
    free(file);
}

static int op_rmdir_recursive(void* p) {
    fs_ctx* c = (fs_ctx*)p;
    int res = fs_rmdir_alt(c->scratch, true);
    /* claiming success means the tree is gone */
    return res == FS_SUCCESS && fs_identify_path(c->scratch) != FS_NO_EXISTS;
}


MU_TEST(test_cwd) {
    fs_ctx c = {NULL, NULL, NULL};
    mu_assert_alloc_sweep(setup_cwd, op_cwd, teardown_ctx, &c);
}

MU_TEST(test_resolve) {
    fs_ctx c = {NULL, NULL, NULL};
    mu_assert_alloc_sweep(setup_resolve, op_resolve, teardown_ctx, &c);
}

MU_TEST(test_combine_and_mode) {
    mu_assert_alloc_sweep(NULL, op_combine_and_mode, NULL, NULL);
}

MU_TEST(test_identify) {
    cu_alloc_sweep_result res = cu_alloc_sweep(NULL, op_identify, NULL, NULL);
    mu_assert(res.bad_run == 0, "fs_identify_path gave a wrong answer when an allocation failed");
}

MU_TEST(test_list_dir) {
    mu_assert_alloc_sweep(NULL, op_list_dir, NULL, NULL);
}

MU_TEST(test_file) {
    mu_assert_alloc_sweep(NULL, op_file, NULL, NULL);
}

MU_TEST(test_dir) {
    mu_assert_alloc_sweep(NULL, op_dir, NULL, NULL);
}

MU_TEST(test_list_many) {
    fs_ctx c = {NULL, NULL, NULL};
    mu_assert_alloc_sweep(setup_many, op_list_many, teardown_ctx, &c);
}

MU_TEST(test_mkdir_recursive) {
    fs_ctx c = {NULL, NULL, NULL};
    mu_assert_alloc_sweep(setup_mkdir, op_mkdir_recursive, teardown_ctx, &c);
}

MU_TEST(test_rmdir_recursive) {
    fs_ctx c = {NULL, NULL, NULL};
    mu_assert_alloc_sweep(setup_tree, op_rmdir_recursive, teardown_ctx, &c);
}


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_cwd);
    MU_RUN_TEST(test_resolve);
    MU_RUN_TEST(test_combine_and_mode);
    MU_RUN_TEST(test_identify);
    MU_RUN_TEST(test_list_dir);
    MU_RUN_TEST(test_file);
    MU_RUN_TEST(test_dir);
    MU_RUN_TEST(test_list_many);
    MU_RUN_TEST(test_mkdir_recursive);
    MU_RUN_TEST(test_rmdir_recursive);
}

int main(void) {
    printf("\nRunning fileutils allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
