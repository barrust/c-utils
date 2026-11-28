#include "bench.h"
#include <stdbool.h>
#include "../src/fileutils.h"

/* Creates a scratch directory next to the current directory, fills it, times
   the listing / directory / file functions, then removes it. */

#define NUM_FILES   20000
#define BIG_FILE_MB 64


int main(void) {
    printf("fileutils\n");
    char* root = fs_resolve_path("c_utils_bench_tmp");
    fs_rmdir_alt(root, true);  /* leftovers from an interrupted run */
    if (fs_mkdir(root, false) != FS_SUCCESS) {
        printf("  could not create %s\n", root);
        return 1;
    }

    char path[4096];
    int i;
    BENCH("fs_touch (create files)", NUM_FILES,
          for (i = 0; i < NUM_FILES; ++i) {
              snprintf(path, sizeof(path), "%s%cfile_%06d.txt", root, FS_PATH_SEPARATOR, i);
              fs_touch(path);
          });

    int items = 0;
    char** listing;
    BENCH("fs_list_dir", NUM_FILES, listing = fs_list_dir(root, &items));
    bench_sink += (unsigned long long)items;
    for (i = 0; i < items; ++i)
        free(listing[i]);
    free(listing);

    BENCH("fs_identify_path (each file)", NUM_FILES,
          for (i = 0; i < NUM_FILES; ++i) {
              snprintf(path, sizeof(path), "%s%cfile_%06d.txt", root, FS_PATH_SEPARATOR, i);
              bench_sink += (unsigned long long)(fs_identify_path(path) == FS_FILE);
          });

    dir_t d;
    BENCH("d_init (list + stat each entry)", NUM_FILES, d = d_init(root));
    bench_sink += (unsigned long long)d_num_files(d);
    d_free(d);

    /* one large text file with ~80 character lines */
    snprintf(path, sizeof(path), "%s%cbig.txt", root, FS_PATH_SEPARATOR);
    {
        FILE* fobj = fopen(path, "wb");
        char* line = bench_random_text(79, "abcdefghijklmnopqrstuvwxyz ");
        size_t lines = (size_t)BIG_FILE_MB * 1024 * 1024 / 80;
        size_t j;
        for (j = 0; j < lines; ++j) {
            fputs(line, fobj);
            fputc('\n', fobj);
        }
        fclose(fobj);
        free(line);
    }
    file_t f = f_init(path);
    BENCH("f_read_file (64 MB)", f_filesize(f), f_read_file(f));
    BENCH("f_parse_lines (64 MB)", f_filesize(f), f_parse_lines(f));
    bench_sink += f_number_lines(f);
    f_free(f);

    BENCH("fs_rmdir_alt (recursive)", NUM_FILES, fs_rmdir_alt(root, true));
    free(root);
    return 0;
}
