/*******************************************************************************
***  Allocation-failure injection for tests.
***
***  The library sources are compiled for these tests with
***  `-include tests/alloc_override.h`, which redirects their malloc / calloc /
***  realloc calls to the cu_test_* functions below. Test code itself keeps the
***  real allocator.
***
***  cu_alloc_sweep() runs an operation once per allocation it makes, failing
***  a different allocation each time, so every out-of-memory path is executed.
***  Run under AddressSanitizer / LeakSanitizer (`make test-alloc`), a crash,
***  undefined behavior or leak on any of those paths fails the run, and the
***  operation can also check its own results for consistency.
*******************************************************************************/
#ifndef BARRUST_ALLOC_FAIL_H__
#define BARRUST_ALLOC_FAIL_H__

#include <stdarg.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*  Allocation wrappers used by the library code under test (see
    alloc_override.h). Each one makes exactly one counted allocation. */
void* cu_test_malloc(size_t size);
void* cu_test_calloc(size_t num, size_t size);
void* cu_test_realloc(void* ptr, size_t size);
void* cu_test_reallocarray(void* ptr, size_t num, size_t size);
char* cu_test_strdup(const char* s);
char* cu_test_strndup(const char* s, size_t n);
int   cu_test_asprintf(char** out, const char* fmt, ...);
int   cu_test_vasprintf(char** out, const char* fmt, va_list args);

/* How the armed allocation fails */
#define CU_ALLOC_FAIL_ONCE  0  /* only the Nth allocation fails; later ones succeed */
#define CU_ALLOC_FAIL_FROM  1  /* the Nth and every later allocation fail (real OOM) */

/* Fail allocation number `n` (1 based) counted from now; 0 disarms */
void cu_alloc_fail_at(long n, int mode);
/* Disarm and reset the counters */
void cu_alloc_reset(void);
/* Allocations requested since the last cu_alloc_fail_at / cu_alloc_reset */
long cu_alloc_count(void);
/* Number of injected failures since the last cu_alloc_fail_at / cu_alloc_reset */
long cu_alloc_injected(void);

/*  An operation run by cu_alloc_sweep. Return 0 if everything it observed was
    consistent (e.g. "either NULL was returned, or the result is correct"),
    non-zero otherwise. setup / teardown run with injection disarmed and may be
    NULL. */
typedef int  (*cu_alloc_op)(void* ctx);
typedef void (*cu_alloc_fn)(void* ctx);

typedef struct {
    long allocations;   /* allocations made by `op` when nothing fails */
    long runs;          /* number of times `op` was run (both modes) */
    long bad_run;       /* first run where `op` returned non-zero; 0 if none */
    int  bad_mode;      /* the CU_ALLOC_FAIL_* mode of bad_run */
    long bad_fail_at;   /* the allocation that was failing in bad_run */
} cu_alloc_sweep_result;

/*  For fail_at = 1, 2, 3, ... run setup, op (with allocation `fail_at`
    failing) and teardown, until a run completes without an injected failure.
    Does this once with CU_ALLOC_FAIL_ONCE and once with CU_ALLOC_FAIL_FROM. */
cu_alloc_sweep_result cu_alloc_sweep(cu_alloc_fn setup, cu_alloc_op op, cu_alloc_fn teardown, void* ctx);

/*  minunit helper: sweep `op` and assert that it allocated at least once and
    stayed consistent on every run. Include minunit.h before this header. */
#ifdef mu_assert
#define mu_assert_alloc_sweep(setup, op, teardown, ctx) MU__SAFE_BLOCK(\
    cu_alloc_sweep_result cu__res = cu_alloc_sweep((setup), (op), (teardown), (ctx));\
    char cu__msg[256];\
    snprintf(cu__msg, sizeof(cu__msg), "%s made no allocations", #op);\
    mu_assert(cu__res.allocations > 0, cu__msg);\
    snprintf(cu__msg, sizeof(cu__msg), "%s was inconsistent when allocation %ld failed (%s)",\
             #op, cu__res.bad_fail_at, cu__res.bad_mode == CU_ALLOC_FAIL_ONCE ? "only that one" : "and all later ones");\
    mu_assert(cu__res.bad_run == 0, cu__msg);\
)
#endif

#ifdef __cplusplus
}
#endif

#endif
