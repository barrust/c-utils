#include "bench.h"
#include "../src/queue.h"
#include "../src/stack.h"

static int value = 42;

int main(void) {
    size_t i;
    printf("queue / stack\n");
    {
        size_t n = 1000000;
        queue_list_t q = q_init();
        BENCH("q_push", n, for (i = 0; i < n; ++i) q_push(q, &value));
        BENCH("q_pop", n, for (i = 0; i < n; ++i) bench_sink += (q_pop(q) != NULL));
        q_free(q);
    }

    {
        size_t n = 1000000;
        stack_list_t s = stk_init();
        BENCH("stk_push", n, for (i = 0; i < n; ++i) stk_push(s, &value));
        BENCH("stk_pop", n, for (i = 0; i < n; ++i) bench_sink += (stk_pop(s) != NULL));
        stk_free(s);
    }
    return 0;
}
