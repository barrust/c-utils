/*******************************************************************************
***  Force-included into the LIBRARY sources (not the tests) when building the
***  allocation-failure tests:
***
***      $(CC) -include tests/alloc_override.h -c src/llist.c ...
***
***  The standard headers are included first so their own declarations are not
***  affected; after that, every malloc( / calloc( / realloc( call in the
***  library goes through the injectable wrappers in alloc_fail.c.
*******************************************************************************/
#ifndef BARRUST_ALLOC_OVERRIDE_H__
#define BARRUST_ALLOC_OVERRIDE_H__

#include <stdlib.h>
#include <string.h>
#include "alloc_fail.h"

#define malloc(size)        cu_test_malloc(size)
#define calloc(num, size)   cu_test_calloc(num, size)
#define realloc(ptr, size)  cu_test_realloc(ptr, size)

#endif
