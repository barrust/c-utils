/*******************************************************************************
***  Allocation-failure injection for tests; see alloc_fail.h.
***  NOTE: this file must NOT be compiled with alloc_override.h, it calls the
***        real allocator.
*******************************************************************************/
#include <stdlib.h>
#include "alloc_fail.h"

/* atomics so the OpenMP builds of the library can be tested too */
#if defined(__GNUC__) || defined(__clang__)
    #define CU_ATOMIC_INC(x)    __atomic_add_fetch(&(x), 1, __ATOMIC_SEQ_CST)
    #define CU_ATOMIC_LOAD(x)   __atomic_load_n(&(x), __ATOMIC_SEQ_CST)
#else
    #define CU_ATOMIC_INC(x)    (++(x))
    #define CU_ATOMIC_LOAD(x)   (x)
#endif

#define CU_ALLOC_MAX_RUNS 100000  /* guard against an operation that never finishes */

static long cu_count = 0;
static long cu_injected = 0;
static long cu_fail_at_n = 0;
static int  cu_mode = CU_ALLOC_FAIL_ONCE;


static int __should_fail(void) {
    long n = CU_ATOMIC_INC(cu_count);
    long at = CU_ATOMIC_LOAD(cu_fail_at_n);
    if (at <= 0)
        return 0;
    int fail = (cu_mode == CU_ALLOC_FAIL_ONCE) ? (n == at) : (n >= at);
    if (fail)
        CU_ATOMIC_INC(cu_injected);
    return fail;
}

void* cu_test_malloc(size_t size) {
    return __should_fail() ? NULL : malloc(size);
}

void* cu_test_calloc(size_t num, size_t size) {
    return __should_fail() ? NULL : calloc(num, size);
}

void* cu_test_realloc(void* ptr, size_t size) {
    /* on failure realloc leaves `ptr` untouched, which is what we model */
    return __should_fail() ? NULL : realloc(ptr, size);
}

void cu_alloc_fail_at(long n, int mode) {
    cu_count = 0;
    cu_injected = 0;
    cu_mode = mode;
    cu_fail_at_n = n;
}

void cu_alloc_reset(void) {
    cu_alloc_fail_at(0, CU_ALLOC_FAIL_ONCE);
}

long cu_alloc_count(void) {
    return CU_ATOMIC_LOAD(cu_count);
}

long cu_alloc_injected(void) {
    return CU_ATOMIC_LOAD(cu_injected);
}

cu_alloc_sweep_result cu_alloc_sweep(cu_alloc_fn setup, cu_alloc_op op, cu_alloc_fn teardown, void* ctx) {
    cu_alloc_sweep_result res = {0, 0, 0, 0, 0};
    int modes[2] = {CU_ALLOC_FAIL_ONCE, CU_ALLOC_FAIL_FROM};
    int m;
    for (m = 0; m < 2; ++m) {
        long at;
        for (at = 1; at <= CU_ALLOC_MAX_RUNS; ++at) {
            if (setup != NULL)
                setup(ctx);
            cu_alloc_fail_at(at, modes[m]);
            int bad = op(ctx);
            long injected = cu_alloc_injected();
            long count = cu_alloc_count();
            cu_alloc_reset();
            if (teardown != NULL)
                teardown(ctx);

            ++res.runs;
            if (bad != 0 && res.bad_run == 0) {
                res.bad_run = res.runs;
                res.bad_mode = modes[m];
                res.bad_fail_at = at;
            }
            if (injected == 0) {  /* the operation finished before allocation `at` */
                res.allocations = count;
                break;
            }
        }
    }
    return res;
}
