#include "bench.h"
#include "../src/permutations.h"


int main(void) {
    printf("permutations\n");
    size_t n = 20000000;
    size_t i;
    permutations_t p = perm_init(16, "ACGT");

    BENCH("perm_inc x n", n, for (i = 0; i < n; ++i) perm_inc(p));
    bench_sink += (unsigned long long)perm_to_string(p)[15];

    /* perm_add(p, n) loops n times rather than adding in base alphabet_len */
    BENCH("perm_add(p, n) single call", n, perm_add(p, n));
    bench_sink += (unsigned long long)perm_to_string(p)[15];
    BENCH("perm_sub(p, n) single call", n, perm_sub(p, n));
    bench_sink += (unsigned long long)perm_to_string(p)[15];

    perm_free(p);
    return 0;
}
