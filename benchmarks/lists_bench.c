#include "bench.h"
#include "../src/llist.h"
#include "../src/dllist.h"

/* Benchmarks for llist and dllist. (queue.h and dllist.h both define
   `struct __dll_node`, so queue/stack live in queue_stack_bench.c) */

static int value = 42;

static void bench_llist_append(size_t n) {
    llist_t l = ll_init();
    size_t i;
    char name[64];
    snprintf(name, sizeof(name), "ll_append (no tail pointer)");
    BENCH(name, n, for (i = 0; i < n; ++i) ll_append(l, &value));
    bench_sink += ll_num_elements(l);
    ll_free(l);
}

int main(void) {
    size_t i;
    printf("lists\n");

    /* ll_append walks the whole list each time: O(n^2) total */
    bench_llist_append(10000);
    bench_llist_append(20000);
    bench_llist_append(40000);

    {
        size_t n = 1000000;
        llist_t l = ll_init();
        BENCH("ll_insert at head", n, for (i = 0; i < n; ++i) ll_insert(l, &value, 0));
        BENCH("ll_remove at head", n, for (i = 0; i < n; ++i) bench_sink += (ll_remove(l, 0) != NULL));
        ll_free(l);
    }

    {
        size_t n = 1000000;
        dllist_t l = dll_init();
        BENCH("dll_append", n, for (i = 0; i < n; ++i) dll_append(l, &value));
        BENCH("dll_remove at tail (-1)", n, for (i = 0; i < n; ++i) bench_sink += (dll_remove(l, -1) != NULL));
        dll_free(l);
    }

    return 0;
}
