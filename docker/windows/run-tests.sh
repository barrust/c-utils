#!/bin/bash
# Build the Windows test binaries with MinGW-w64 and run each one under Wine.
# Expects the repository mounted at /src; works on a copy so the mount can be
# read-only and host build artifacts (e.g. macOS .dSYM dirs) don't interfere.
#
# Usage: run-tests.sh [test ...]   (default: all tests)
#        e.g. run-tests.sh fileutils graph
set -u

SRC=${SRC:-/src}
WORK=/tmp/c-utils
CC=x86_64-w64-mingw32-gcc

if [ ! -f "$SRC/Makefile" ]; then
    echo "error: mount the c-utils repository at $SRC (-v \"\$PWD\":$SRC:ro)" >&2
    exit 2
fi

rm -rf "$WORK"
cp -r "$SRC" "$WORK"
cd "$WORK" || exit 2
rm -rf dist libs
mkdir -p dist libs

echo "==> Building Windows tests with $($CC --version | head -1)"
if ! make windows-test CC="$CC" > build.log 2>&1; then
    cat build.log
    echo "==> BUILD FAILED"
    exit 1
fi
# surface compiler warnings, if any
grep -E "warning:" build.log | sort -u

if [ $# -gt 0 ]; then
    TESTS=("$@")
else
    TESTS=(strlib bitarray linkedlist doublelinkedlist queue stack graph permutations timing minunit fileutils)
fi

# the fileutils tests expect to run from (or next to) the tests directory
cd tests || exit 2
failed=()
for t in "${TESTS[@]}"; do
    exe="../dist/$t.exe"
    if [ ! -f "$exe" ]; then
        echo "==> $t: no such test binary ($exe)"
        failed+=("$t")
        continue
    fi
    "$WINE" "$exe" > "/tmp/$t.log" 2>&1
    rc=$?
    summary=$(grep -E "[0-9]+ tests, [0-9]+ assertions" "/tmp/$t.log" | tail -1)
    if [ $rc -eq 0 ]; then
        echo "==> $t: ok ($summary)"
    else
        echo "==> $t: FAILED exit=$rc ($summary)"
        grep -A1 " failed:" "/tmp/$t.log" | grep -v "^--$" | sed 's/^/    /'
        failed+=("$t")
    fi
done

if [ ${#failed[@]} -gt 0 ]; then
    echo "==> failed: ${failed[*]}"
    exit 1
fi
echo "==> all Windows tests passed under Wine"
