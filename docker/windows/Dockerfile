# Cross-compile the library and tests for Windows with MinGW-w64 and run the
# test binaries under Wine. Not a substitute for real Windows (Wine does not
# support symlinks or POSIX permission bits the same way), but it catches
# Windows compile errors and most behavioural differences.
#
#   make docker-windows
#
# or by hand:
#
#   docker build --platform linux/amd64 -t c-utils-windows docker/windows
#   docker run --rm --platform linux/amd64 -v "$PWD":/src:ro c-utils-windows
#
# The image is amd64 only (Wine needs x86-64), so on Apple Silicon it runs
# under emulation.
FROM debian:bookworm-slim

ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update \
    && apt-get install -y --no-install-recommends \
        gcc-mingw-w64-x86-64 \
        make \
        wine64 \
    && rm -rf /var/lib/apt/lists/*

# minunit.h includes <Windows.h>; MinGW ships it lowercase, which only matters
# on a case-sensitive filesystem.
RUN ln -s windows.h /usr/x86_64-w64-mingw32/include/Windows.h

# Create the Wine prefix once at build time instead of on every run.
# Call the 64-bit loader directly: the /usr/bin/wine wrapper wants the 32-bit
# loader, which is not installed (and cannot run under amd64-only emulation).
ENV WINE=/usr/lib/wine/wine64 \
    WINEPREFIX=/opt/wineprefix \
    WINEDEBUG=-all
RUN $WINE wineboot --init && sleep 5

COPY run-tests.sh /usr/local/bin/run-tests.sh
RUN chmod +x /usr/local/bin/run-tests.sh

# The repository is expected to be mounted (read-only is fine) at /src.
ENTRYPOINT ["/usr/local/bin/run-tests.sh"]
