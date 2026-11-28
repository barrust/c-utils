/*******************************************************************************
***  Small helpers shared by the benchmark programs.
***
***  Each benchmark prints one line: name, problem size, elapsed seconds, and a
***  checksum so the compiler cannot optimise the work away.
***
***  Build and run all of them with `make bench` (compiled with -O2).
*******************************************************************************/
#ifndef BARRUST_BENCH_H__
#define BARRUST_BENCH_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/timing.h"

/* run `code` once, timing it; `size` is just reported */
#define BENCH(name, size, code) do {                                        \
    Timing __t;                                                             \
    timing_start(&__t);                                                     \
    code;                                                                   \
    timing_end(&__t);                                                       \
    printf("  %-42s n=%-10lu %10.4f s\n", (name), (unsigned long)(size),    \
           __t.timing_double);                                              \
} while (0)

/* deterministic pseudo-random numbers so runs are comparable */
static unsigned long long __bench_rng_state = 0x9E3779B97F4A7C15ULL;
static inline unsigned long long bench_rand(void) {
    unsigned long long x = __bench_rng_state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    __bench_rng_state = x;
    return x * 0x2545F4914F6CDD1DULL;
}

/* keep a value "used" */
static volatile unsigned long long bench_sink = 0;

static inline char* bench_random_text(size_t len, const char* alphabet) {
    size_t alen = strlen(alphabet);
    char* s = (char*)malloc(len + 1);
    size_t i;
    for (i = 0; i < len; ++i)
        s[i] = alphabet[bench_rand() % alen];
    s[len] = '\0';
    return s;
}

#endif
