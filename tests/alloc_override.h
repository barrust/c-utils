/*******************************************************************************
***  Force-included into the LIBRARY sources (not the tests) when building the
***  allocation-failure tests:
***
***      $(CC) -include tests/alloc_override.h -c src/llist.c ...
***
***  The standard headers that declare allocating functions are included first,
***  so their declarations are not affected (include guards make the library's
***  own later #includes no-ops). After that, every call in the library to an
***  allocating function either goes through the injectable wrappers in
***  alloc_fail.c, or fails the build:
***
***    intercepted:      malloc calloc realloc reallocarray
***                      strdup strndup _strdup asprintf vasprintf
***    build error:      aligned_alloc posix_memalign memalign valloc pvalloc
***                      (no portable wrapper; add one in alloc_fail.c if the
***                      library ever needs them)
***
***  Not covered: allocations made inside libc itself (realpath, opendir,
***  fopen, ...), since libc is not compiled with this header.
*******************************************************************************/
#ifndef BARRUST_ALLOC_OVERRIDE_H__
#define BARRUST_ALLOC_OVERRIDE_H__

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "alloc_fail.h"

/* some C libraries implement a few of these as macros; replace them */
#undef malloc
#undef calloc
#undef realloc
#undef reallocarray
#undef strdup
#undef strndup
#undef _strdup
#undef asprintf
#undef vasprintf

#define malloc(size)                cu_test_malloc(size)
#define calloc(num, size)           cu_test_calloc(num, size)
#define realloc(ptr, size)          cu_test_realloc(ptr, size)
#define reallocarray(ptr, num, size) cu_test_reallocarray(ptr, num, size)
#define strdup(s)                   cu_test_strdup(s)
#define _strdup(s)                  cu_test_strdup(s)
#define strndup(s, n)               cu_test_strndup(s, n)
#define asprintf(...)               cu_test_asprintf(__VA_ARGS__)
#define vasprintf(out, fmt, args)   cu_test_vasprintf(out, fmt, args)

/*  Allocators with no portable wrapper: using one in the library makes the
    allocation-test build fail (undefined reference to the name below) rather
    than letting its allocations silently escape the injection. */
#define aligned_alloc(align, size)      cu_alloc_not_intercepted__aligned_alloc(align, size)
#define posix_memalign(ptr, align, size) cu_alloc_not_intercepted__posix_memalign(ptr, align, size)
#define memalign(align, size)           cu_alloc_not_intercepted__memalign(align, size)
#define valloc(size)                    cu_alloc_not_intercepted__valloc(size)
#define pvalloc(size)                   cu_alloc_not_intercepted__pvalloc(size)

#endif
