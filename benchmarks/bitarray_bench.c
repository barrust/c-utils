#include "bench.h"
#include "../src/bitarray.h"


int main(void) {
    printf("bitarray\n");
    size_t bits = 200000000;  /* 25 MB */
    size_t i;
    bitarray_t ba = ba_init(bits);

    BENCH("ba_set_bit (every 3rd bit)", bits / 3,
          for (i = 0; i < bits; i += 3) ba_set_bit(ba, i));
    BENCH("ba_check_bit (all bits)", bits,
          for (i = 0; i < bits; ++i) bench_sink += (unsigned long long)ba_check_bit(ba, i));

    int reps = 20;
    int r;
    BENCH("ba_number_bits_set x20", bits * (size_t)reps,
          for (r = 0; r < reps; ++r) bench_sink += ba_number_bits_set(ba));

    char* s;
    BENCH("ba_to_string", bits, s = ba_to_string(ba));
    bench_sink += (unsigned long long)s[bits - 1];
    free(s);

    BENCH("ba_reset", bits, ba_reset(ba));
    ba_free(ba);
    return 0;
}
