# C-Utils

## Future Release

***Header versions:***
* bitarray 0.1.4, dllist 0.1.2, fileutils 0.2.0, graph 0.2.1, llist 0.1.2, minunit 1.0.0 (first versioned release), permutations 0.1.1, queue 0.1.1, stack 0.1.1, stringlib 0.1.2, timing 1.0.5

***Updates:***

*All Libraries*
* Every public header includes what it uses (`size_t`, `mode_t`) and compiles on its own (`make check-headers`)
* `*_free()` functions are no-ops for `NULL`, like `free(NULL)`
* Out-of-memory paths are checked: functions fail cleanly instead of crashing, leaking or returning partial results
* `x_init()` declarations are now prototypes: `x_init(void)`
* Tooling: `make sanitize` (ASan + UBSan), `make test-alloc` (allocation-failure tests), `make test-tsan` (graph under ThreadSanitizer), `make bench`, `make docker-windows`; the tests run on Windows in CI

*bitarray*
* Remove unnecessary if statements and input checks from `ba_check_and_set_bit()`

*dllist*
* `dll_remove()` removed the element before `idx` (and crashed for `idx == 1`); out-of-range indexes now return `NULL` (**behavior change**)

*fileutils*
* Fix `NULL` dereferences in `fs_resolve_path()` and recursive `fs_mkdir()`, freed-pointer reuse after `f_parse_lines()`, and reads before the start of the string in `fs_combine_filepath()`
* `fs_list_dir()` and `d_init()` return `NULL` for a directory that can't be read instead of an empty listing (**behavior change**)
* Recursive `fs_rmdir_alt()` reports failure when the tree wasn't removed
* Windows: `/` is accepted as a separator, drive roots keep their separator, `fs_resolve_path()` uses `_fullpath()`, and file details follow symlinks
* Faster `f_parse_lines()` and directory listings

*graph*
* Fix out-of-bounds reads and writes when the vertex or edge arrays are full or grow
* Fix a data race when modifying a graph from multiple threads (OpenMP); each graph has its own lock
* A failed `g_vertex_add()` or `g_edge_add()` no longer consumes an id
* `g_vertex_remove()` only touches the vertex's own edges (much faster; `g_edge_add()` is slightly slower)
* `g_depth_first_traverse()` is iterative and no longer overflows the stack on long paths

*llist*
* `ll_append()` is constant time (tail pointer)

*minunit*
* Larger failure messages (4096 bytes) and lowercase `<windows.h>` for MinGW cross-compiles

*permutations*
* Fix writes before the start of the array in `perm_add()`, and `perm_sub()` leaving the string out of sync at zero
* `perm_add()` / `perm_sub()` no longer step one at a time

*queue / stack*
* Their own struct names, so `queue.h` / `dllist.h` and `stack.h` / `llist.h` can be included together; the public typedefs are unchanged

*stringlib*
* An empty substring made the `*_str` find/count/split functions loop forever; it now never matches
* Fix split functions returning freed pointers, `NULL` tokens on allocation failure, and overflow in `s_extract_substring()` with huge lengths
* Characters are passed to `isspace()` / `toupper()` / `tolower()` as `unsigned char` (bytes >= 0x80 were undefined behavior)
* Searching for `'\0'` no longer reads past the end: `s_find_cnt()` returns 0, `s_split_string_c()` returns the whole string (**behavior change**)
* `s_snprintf()` returns `NULL` on a formatting error
* Splitting is linear instead of quadratic; faster character filters and case-insensitive `s_cmp_alt()`

*timing*
* Lowercase `<windows.h>` and a simpler Windows check


## Version 0.2.5

***Updates:***

*bitarray*
* Add check and set function to return value of bit prior to setting

*fileutils*
* Add `fs_is_symlink()` function to check if a file or directory is actually a symlink

*strlib*
* Better memory check for `s_append_alt()`

*graph*
* Cleaned-up a re-used variable name to ensure no confusion for the user


## Version 0.2.4
***New Libraries:***
* permutations

***Updates:***

*All Libraries*
* cpp guards
* Ensure cast of `malloc`, `calloc`, and `realloc` calls
* Added Defensive freeing of memory

*strlib*
* Fix trim of string that only contains spaces
* `str_append_alt` - handle if s2 is not NULL while s1 is NULL

*fileutils*
* Combined filepath handles `NULL` input
* Simplify input checks

*minunit.h*
* Fix output for `between` checks on failed assertion


## Version 0.2.3
***Updates:***

*strlib*
* Add input sanitation checks

*bitarray*
* Remove unused `math.h` library header
* Minor optimizations for resetting the bitarray and calculating number of bits set

*minunit*
* Additional assert types
* Test suite using minunit to ensure minunit works as desired


## Version 0.2.2
***New Libraries:***
* queue
* stack
* minunit.h

***Updates:***

*All Libraries*
* Micro optimizations


## Version 0.2.1
***Updates:***

*graph*
* Traversal of the graph from a particular vertex
* Breadth First
* Depth First
* OpenMP support

*stringlib:*
* Micro optimizations for `s_trim` and `s_standardize_whitespace`


## Version 0.2.0
***New Libraries:***
* Graph
* Linked List
* Doubly Linked List

***Updates:***
* added `dir_t` and supporting functionality to `fileutils`


## Version 0.1.0
***New Libraries:***
* stringlib
* fileutils
    * filesystem functions
    * file_t functions
* timing
* bitarray
