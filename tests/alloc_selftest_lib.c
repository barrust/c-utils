/*******************************************************************************
***  Stand-in "library" for the harness self-test (tests/alloc_selftest_test.c).
***  Built like the real library sources, with tests/alloc_override.h
***  force-included, so each allocating call below should go through the
***  injectable wrappers. The library itself doesn't use most of these
***  functions today; this checks that they would be intercepted if it did.
*******************************************************************************/
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char* st_strdup(const char* s) {
    return strdup(s);
}

char* st_win_strdup(const char* s) {
    return _strdup(s);
}

char* st_strndup(const char* s, size_t n) {
    return strndup(s, n);
}

int* st_reallocarray(size_t num) {
    return (int*)reallocarray(NULL, num, sizeof(int));
}

char* st_asprintf(int value) {
    char* out = NULL;
    if (asprintf(&out, "value=%d", value) < 0)
        return NULL;
    return out;
}

char* st_vasprintf(const char* fmt, ...) {
    char* out = NULL;
    va_list args;
    va_start(args, fmt);
    int res = vasprintf(&out, fmt, args);
    va_end(args);
    return res < 0 ? NULL : out;
}
