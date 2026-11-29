#include "bench.h"
#include "../src/stringlib.h"

#define TEXT_LEN    (20 * 1024 * 1024)


int main(void) {
    printf("stringlib\n");
    const char* alpha = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 ,.;\t\n";
    char* text = bench_random_text(TEXT_LEN, alpha);
    char* work = (char*)malloc(TEXT_LEN + 1);
    size_t i;

    /* case-insensitive compare: s_cmp_alt duplicates both strings each call */
    {
        size_t n = 2000000;
        char* a = s_duplicate("The Quick Brown Fox Jumps Over The Lazy Dog");
        char* b = s_duplicate("the quick brown fox jumps over the lazy dog");
        BENCH("s_cmp_alt (case-insensitive)", n,
              for (i = 0; i < n; ++i) bench_sink += (unsigned long long)s_cmp_alt(a, b, CASE_INSENSITIVE));
        BENCH("s_cmp (case-sensitive)", n,
              for (i = 0; i < n; ++i) bench_sink += (unsigned long long)s_cmp(a, b));
        free(a);
        free(b);
    }

    /* character filters: O(len * strlen(unwanted)) */
    memcpy(work, text, TEXT_LEN + 1);
    BENCH("s_remove_unwanted_chars (16 chars)", TEXT_LEN,
          s_remove_unwanted_chars(work, "aeiouAEIOU,.;!?-"));
    memcpy(work, text, TEXT_LEN + 1);
    BENCH("s_replace_unwanted_chars (16 chars)", TEXT_LEN,
          s_replace_unwanted_chars(work, "aeiouAEIOU,.;!?-", '_'));

    memcpy(work, text, TEXT_LEN + 1);
    BENCH("s_toupper", TEXT_LEN, s_toupper(work));
    memcpy(work, text, TEXT_LEN + 1);
    BENCH("s_single_space", TEXT_LEN, s_single_space(work));

    /* searching */
    BENCH("s_find_cnt (char)", TEXT_LEN, bench_sink += s_find_cnt(text, ','));
    BENCH("s_find_cnt_str", TEXT_LEN, bench_sink += s_find_cnt_str(text, "ab"));
    BENCH("s_find_cnt_any", TEXT_LEN, bench_sink += s_find_cnt_any(text, ",.;"));

    /* splitting */
    {
        int num = 0;
        char** parts;
        BENCH("s_split_string_c", TEXT_LEN,
              parts = s_split_string_c(text, ',', &num));
        bench_sink += num;
        s_free_array_of_strings(parts, num);
        BENCH("s_split_string_any (whitespace)", TEXT_LEN,
              parts = s_split_string_any(text, NULL, &num));
        bench_sink += num;
        s_free_array_of_strings(parts, num);
    }

    /* repeated appends: each call does strlen(s1) + realloc */
    {
        size_t n = 50000;
        char* s = NULL;
        BENCH("s_append x n (16 bytes each)", n,
              for (i = 0; i < n; ++i) s = s_append(s, "0123456789abcdef"));
        bench_sink += strlen(s);
        free(s);
    }

    free(work);
    free(text);
    return 0;
}
