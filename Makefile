TESTDIR=tests
LIBDIR=libs
DISTDIR=dist
SRCDIR=src
EXAMPLEDIR=examples
COMPFLAGS=-Wall -Wpedantic -Winline -Wextra -Wno-unknown-pragmas -Wno-long-long


all: libraries examples test

libraries: string bitarray fileutils linkedlist doublylinkedlist graph queue stack permutations

string:
	$(CC) $(STD) -c $(SRCDIR)/stringlib.c -o $(LIBDIR)/string-lib.o $(CCFLAGS) $(COMPFLAGS)

bitarray:
	$(CC) $(STD) -c $(SRCDIR)/bitarray.c -o $(LIBDIR)/bitarray-lib.o $(CCFLAGS) $(COMPFLAGS)

fileutils:
	$(CC) $(STD) -c $(SRCDIR)/fileutils.c -o $(LIBDIR)/fileutils-lib.o $(CCFLAGS) $(COMPFLAGS)

linkedlist:
	$(CC) $(STD) -c $(SRCDIR)/llist.c -o $(LIBDIR)/llist-lib.o $(CCFLAGS) $(COMPFLAGS)

doublylinkedlist:
	$(CC) $(STD) -c $(SRCDIR)/dllist.c -o $(LIBDIR)/dllist-lib.o $(CCFLAGS) $(COMPFLAGS)

stack:
	$(CC) $(STD) -c $(SRCDIR)/stack.c -o $(LIBDIR)/stack-lib.o $(CCFLAGS) $(COMPFLAGS)

queue:
	$(CC) $(STD) -c $(SRCDIR)/queue.c -o $(LIBDIR)/queue-lib.o $(CCFLAGS) $(COMPFLAGS)

graph:
	$(CC) $(STD) -c $(SRCDIR)/graph.c -o $(LIBDIR)/graph-lib.o $(CCFLAGS) $(COMPFLAGS)

permutations:
	$(CC) $(STD) -c $(SRCDIR)/permutations.c -o $(LIBDIR)/permutations-lib.o $(CCFLAGS) $(COMPFLAGS)

debug: CCFLAGS += -g
debug: all

openmp: CCFLAGS += -fopenmp
openmp: all

# build the tests with AddressSanitizer + UndefinedBehaviorSanitizer; any
# sanitizer report makes the test binary exit non-zero (use `make runtests`)
sanitize: CCFLAGS += -g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=undefined
sanitize: test

# graph's OpenMP tests under ThreadSanitizer: needs clang and the LLVM OpenMP
# runtime (libomp-dev), whose archer tool lets TSan understand OpenMP. Any data
# race, at 2, 4 or 8 threads, fails the run. (graph is the only library that
# uses OpenMP.)
TSANFLAGS=-g -O1 -fsanitize=thread -fopenmp
test-tsan:
	@ mkdir -p $(CURDIR)/$(DISTDIR)
	$(CC) $(STD) $(TSANFLAGS) $(SRCDIR)/graph.c $(TESTDIR)/graph_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/graph_tsan
	for t in 2 4 8; do \
		echo "OMP_NUM_THREADS=$$t"; \
		OMP_NUM_THREADS=$$t OMP_TOOL_LIBRARIES=$$($(CC) -print-file-name=libarcher.so) \
		TSAN_OPTIONS="halt_on_error=1 ignore_noninstrumented_modules=1 suppressions=$(TESTDIR)/tsan.supp" \
		$(CURDIR)/$(DISTDIR)/graph_tsan || exit 1; \
	done

# Allocation-failure tests: each library is compiled with
# tests/alloc_override.h force-included, so its malloc/calloc/realloc calls can
# be made to fail on demand, then tests/alloc_<lib>_test.c sweeps its
# operations under ASan/UBSan/LeakSanitizer. Builds and runs; any report or
# failed check fails the target. (LeakSanitizer needs Linux.)
ALLOC_LIBS=bitarray llist dllist queue stack permutations graph stringlib fileutils
ALLOCFLAGS=-g -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=undefined
test-alloc:
	@ echo "==> harness self-test"
	@ $(CC) $(STD) $(ALLOCFLAGS) $(CCFLAGS) $(COMPFLAGS) -include $(TESTDIR)/alloc_override.h -c $(TESTDIR)/alloc_selftest_lib.c -o $(LIBDIR)/alloc-selftest.o
	@ $(CC) $(STD) $(ALLOCFLAGS) $(CCFLAGS) $(COMPFLAGS) $(LIBDIR)/alloc-selftest.o $(TESTDIR)/alloc_fail.c $(TESTDIR)/alloc_selftest_test.c -lm -o $(CURDIR)/$(DISTDIR)/alloc_selftest
	@ $(CURDIR)/$(DISTDIR)/alloc_selftest
	@ for lib in $(ALLOC_LIBS); do \
		echo "==> $$lib"; \
		$(CC) $(STD) $(ALLOCFLAGS) $(CCFLAGS) $(COMPFLAGS) -include $(TESTDIR)/alloc_override.h -c $(SRCDIR)/$$lib.c -o $(LIBDIR)/alloc-$$lib.o || exit 1; \
		$(CC) $(STD) $(ALLOCFLAGS) $(CCFLAGS) $(COMPFLAGS) $(LIBDIR)/alloc-$$lib.o $(TESTDIR)/alloc_fail.c $(TESTDIR)/alloc_$${lib}_test.c -lm -o $(CURDIR)/$(DISTDIR)/alloc_$$lib || exit 1; \
		(cd $(TESTDIR) && $(CURDIR)/$(DISTDIR)/alloc_$$lib) || exit 1; \
	done

test: CCFLAGS += -coverage
test: libraries
	$(CC) $(STD) $(LIBDIR)/string-lib.o $(TESTDIR)/stringlib_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/strlib
	$(CC) $(STD) $(TESTDIR)/timing_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/timing
	$(CC) $(STD) $(TESTDIR)/minunit_test.c $(CCFLAGS) $(COMPFLAGS) -lm -o $(CURDIR)/$(DISTDIR)/minunit
	$(CC) $(STD) $(LIBDIR)/bitarray-lib.o $(TESTDIR)/bitarray_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/bitarray
	$(CC) $(STD) $(LIBDIR)/fileutils-lib.o $(TESTDIR)/fileutils_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/fileutils
	$(CC) $(STD) $(LIBDIR)/llist-lib.o $(TESTDIR)/linked_list_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/linkedlist
	$(CC) $(STD) $(LIBDIR)/dllist-lib.o $(TESTDIR)/doubly_linked_list_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/doublelinkedlist
	$(CC) $(STD) $(LIBDIR)/queue-lib.o $(TESTDIR)/queue_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/queue
	$(CC) $(STD) $(LIBDIR)/stack-lib.o $(TESTDIR)/stack_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/stack
	$(CC) $(STD) $(LIBDIR)/graph-lib.o $(TESTDIR)/graph_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/graph
	$(CC) $(STD) $(LIBDIR)/permutations-lib.o $(TESTDIR)/permutations_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/permutations

examples: libraries
	$(CC) $(STD) $(EXAMPLEDIR)/timing_example.c $(CCFLAGS) $(COMPFLAGS) -lm -o $(CURDIR)/$(DISTDIR)/ex_timing
	$(CC) $(STD) $(LIBDIR)/bitarray-lib.o $(EXAMPLEDIR)/bitarray_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_bitarray
	$(CC) $(STD) $(LIBDIR)/fileutils-lib.o $(EXAMPLEDIR)/fileutils_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_fileutils
	$(CC) $(STD) $(LIBDIR)/string-lib.o $(EXAMPLEDIR)/stringlib_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_stringlib
	$(CC) $(STD) $(LIBDIR)/llist-lib.o $(EXAMPLEDIR)/linkedlist_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_linkedlist
	$(CC) $(STD) $(LIBDIR)/dllist-lib.o $(EXAMPLEDIR)/doublylinkedlist_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_doublylinkedlist
	$(CC) $(STD) $(LIBDIR)/queue-lib.o $(EXAMPLEDIR)/queue_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_queue
	$(CC) $(STD) $(LIBDIR)/stack-lib.o $(EXAMPLEDIR)/stack_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_stack
	$(CC) $(STD) $(LIBDIR)/graph-lib.o $(EXAMPLEDIR)/graph_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_graph
	$(CC) $(STD) $(LIBDIR)/permutations-lib.o $(EXAMPLEDIR)/permutations_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_permutations

# Build (with optimizations) and run the benchmarks in ./benchmarks
BENCHDIR=benchmarks
BENCHFLAGS=-O2
bench:
	$(CC) $(STD) $(BENCHFLAGS) $(BENCHDIR)/stringlib_bench.c $(SRCDIR)/stringlib.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/bench_stringlib
	$(CC) $(STD) $(BENCHFLAGS) $(BENCHDIR)/lists_bench.c $(SRCDIR)/llist.c $(SRCDIR)/dllist.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/bench_lists
	$(CC) $(STD) $(BENCHFLAGS) $(BENCHDIR)/queue_stack_bench.c $(SRCDIR)/queue.c $(SRCDIR)/stack.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/bench_queue_stack
	$(CC) $(STD) $(BENCHFLAGS) $(BENCHDIR)/bitarray_bench.c $(SRCDIR)/bitarray.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/bench_bitarray
	$(CC) $(STD) $(BENCHFLAGS) $(BENCHDIR)/graph_bench.c $(SRCDIR)/graph.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/bench_graph
	$(CC) $(STD) $(BENCHFLAGS) $(BENCHDIR)/permutations_bench.c $(SRCDIR)/permutations.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/bench_permutations
	$(CC) $(STD) $(BENCHFLAGS) $(BENCHDIR)/fileutils_bench.c $(SRCDIR)/fileutils.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/bench_fileutils
	@ for b in stringlib lists queue_stack bitarray graph permutations fileutils; do $(CURDIR)/$(DISTDIR)/bench_$$b || exit 1; done

# Every public header must compile on its own (include what it uses)
check-headers:
	@ for h in $(SRCDIR)/*.h; do \
		$(CC) $(STD) $(CCFLAGS) $(COMPFLAGS) -Wno-unused-function -Wno-unused-variable -fsyntax-only -x c $$h || exit 1; \
	done; echo "all headers compile on their own"

runtests:
	@ if [ -f "$(CURDIR)/$(DISTDIR)/fileutils" ]; then $(CURDIR)/$(DISTDIR)/fileutils; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/bitarray" ]; then $(CURDIR)/$(DISTDIR)/bitarray; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/strlib" ]; then $(CURDIR)/$(DISTDIR)/strlib; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/timing" ]; then $(CURDIR)/$(DISTDIR)/timing; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/linkedlist" ]; then $(CURDIR)/$(DISTDIR)/linkedlist; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/doublelinkedlist" ]; then $(CURDIR)/$(DISTDIR)/doublelinkedlist; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/queue" ]; then $(CURDIR)/$(DISTDIR)/queue; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/stack" ]; then $(CURDIR)/$(DISTDIR)/stack; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/graph" ]; then $(CURDIR)/$(DISTDIR)/graph; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/permutations" ]; then $(CURDIR)/$(DISTDIR)/permutations; fi

# Windows-specific targets
windows: CCFLAGS += -D_WIN32
windows: LIBEXT = .exe
windows: windows-libraries windows-test windows-examples

windows-libraries:
	$(CC) $(STD) -D_WIN32 -c $(SRCDIR)/stringlib.c -o $(LIBDIR)/string-lib.o $(CCFLAGS) $(COMPFLAGS)
	$(CC) $(STD) -D_WIN32 -c $(SRCDIR)/bitarray.c -o $(LIBDIR)/bitarray-lib.o $(CCFLAGS) $(COMPFLAGS)
	$(CC) $(STD) -D_WIN32 -c $(SRCDIR)/fileutils.c -o $(LIBDIR)/fileutils-lib.o $(CCFLAGS) $(COMPFLAGS)
	$(CC) $(STD) -D_WIN32 -c $(SRCDIR)/llist.c -o $(LIBDIR)/llist-lib.o $(CCFLAGS) $(COMPFLAGS)
	$(CC) $(STD) -D_WIN32 -c $(SRCDIR)/dllist.c -o $(LIBDIR)/dllist-lib.o $(CCFLAGS) $(COMPFLAGS)
	$(CC) $(STD) -D_WIN32 -c $(SRCDIR)/graph.c -o $(LIBDIR)/graph-lib.o $(CCFLAGS) $(COMPFLAGS)
	$(CC) $(STD) -D_WIN32 -c $(SRCDIR)/queue.c -o $(LIBDIR)/queue-lib.o $(CCFLAGS) $(COMPFLAGS)
	$(CC) $(STD) -D_WIN32 -c $(SRCDIR)/stack.c -o $(LIBDIR)/stack-lib.o $(CCFLAGS) $(COMPFLAGS)
	$(CC) $(STD) -D_WIN32 -c $(SRCDIR)/permutations.c -o $(LIBDIR)/permutations-lib.o $(CCFLAGS) $(COMPFLAGS)

windows-test: windows-libraries
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/string-lib.o $(TESTDIR)/stringlib_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/strlib.exe
	$(CC) $(STD) -D_WIN32 $(TESTDIR)/timing_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/timing.exe
	$(CC) $(STD) -D_WIN32 $(TESTDIR)/minunit_test.c $(CCFLAGS) $(COMPFLAGS) -lm -o $(CURDIR)/$(DISTDIR)/minunit.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/bitarray-lib.o $(TESTDIR)/bitarray_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/bitarray.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/fileutils-lib.o $(TESTDIR)/fileutils_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/fileutils.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/llist-lib.o $(TESTDIR)/linked_list_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/linkedlist.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/dllist-lib.o $(TESTDIR)/doubly_linked_list_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/doublelinkedlist.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/queue-lib.o $(TESTDIR)/queue_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/queue.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/stack-lib.o $(TESTDIR)/stack_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/stack.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/graph-lib.o $(TESTDIR)/graph_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/graph.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/permutations-lib.o $(TESTDIR)/permutations_test.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/permutations.exe

windows-examples: windows-libraries
	$(CC) $(STD) -D_WIN32 $(EXAMPLEDIR)/timing_example.c $(CCFLAGS) $(COMPFLAGS) -lm -o $(CURDIR)/$(DISTDIR)/ex_timing.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/bitarray-lib.o $(EXAMPLEDIR)/bitarray_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_bitarray.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/fileutils-lib.o $(EXAMPLEDIR)/fileutils_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_fileutils.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/string-lib.o $(EXAMPLEDIR)/stringlib_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_stringlib.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/llist-lib.o $(EXAMPLEDIR)/linkedlist_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_linkedlist.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/dllist-lib.o $(EXAMPLEDIR)/doublylinkedlist_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_doublylinkedlist.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/queue-lib.o $(EXAMPLEDIR)/queue_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_queue.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/stack-lib.o $(EXAMPLEDIR)/stack_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_stack.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/graph-lib.o $(EXAMPLEDIR)/graph_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_graph.exe
	$(CC) $(STD) -D_WIN32 $(LIBDIR)/permutations-lib.o $(EXAMPLEDIR)/permutations_example.c $(CCFLAGS) $(COMPFLAGS) -o $(CURDIR)/$(DISTDIR)/ex_permutations.exe

# Build and run the Windows tests under Wine in Docker (works from macOS/Linux).
# Pass TESTS="fileutils graph" to run a subset.
DOCKER_WINDOWS_IMAGE=c-utils-windows
docker-windows:
	docker build --platform linux/amd64 -t $(DOCKER_WINDOWS_IMAGE) docker/windows
	docker run --rm --platform linux/amd64 -v "$(CURDIR)":/src:ro $(DOCKER_WINDOWS_IMAGE) $(TESTS)

windows-runtests:
	@ if [ -f "$(CURDIR)/$(DISTDIR)/fileutils.exe" ]; then $(CURDIR)/$(DISTDIR)/fileutils.exe; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/bitarray.exe" ]; then $(CURDIR)/$(DISTDIR)/bitarray.exe; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/strlib.exe" ]; then $(CURDIR)/$(DISTDIR)/strlib.exe; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/timing.exe" ]; then $(CURDIR)/$(DISTDIR)/timing.exe; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/linkedlist.exe" ]; then $(CURDIR)/$(DISTDIR)/linkedlist.exe; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/doublelinkedlist.exe" ]; then $(CURDIR)/$(DISTDIR)/doublelinkedlist.exe; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/queue.exe" ]; then $(CURDIR)/$(DISTDIR)/queue.exe; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/stack.exe" ]; then $(CURDIR)/$(DISTDIR)/stack.exe; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/graph.exe" ]; then $(CURDIR)/$(DISTDIR)/graph.exe; fi
	@ if [ -f "$(CURDIR)/$(DISTDIR)/permutations.exe" ]; then $(CURDIR)/$(DISTDIR)/permutations.exe; fi

clean:
	if [ -d "$(CURDIR)/$(DISTDIR)/" ]; then rm $(CURDIR)/$(DISTDIR)/*; fi
	if [ -d "$(CURDIR)/$(LIBDIR)/" ]; then rm $(CURDIR)/$(LIBDIR)/*; fi
	rm -f $(CURDIR)/*.gcno
	rm -f $(CURDIR)/*.gcda
	rm -f $(CURDIR)/*.gcov
