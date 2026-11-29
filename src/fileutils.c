/*******************************************************************************
***  Author: Tyler Barrus
***  email:  barrust@gmail.com
***  License: MIT 2019
*******************************************************************************/
#include <string.h>         /* strlen, strcmp, strchr, strncpy, strpbrk */
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <fcntl.h>          /* O_CREAT */
#include <errno.h>
#include "fileutils.h"

/*  Platform specifics live in the "platform layer" at the end of this file
    (__fs_* functions); everything else is written against those. */
#if FS_WINDOWS
    #include <windows.h>
    #include <io.h>
    #include <direct.h>     /* _mkdir, _rmdir, _getcwd */

    /* Define constants if not available on older Windows versions */
    #ifndef IO_REPARSE_TAG_SYMLINK
    #define IO_REPARSE_TAG_SYMLINK 0xA000000C
    #endif
#else
    #include <unistd.h>     /* getcwd */
    #include <dirent.h>
#endif

/*  Path separators: Windows accepts both '\\' and '/', other platforms '/'.
    FS_PATH_SEPARATOR is still what this library writes. */
#if FS_WINDOWS
    #define __IS_SEP(c)     ((c) == '\\' || (c) == '/')
    #define __SEPS          "\\/"
#else
    #define __IS_SEP(c)     ((c) == '/')
    #define __SEPS          "/"
#endif


typedef struct __file_struct {
    size_t filesize;
    mode_t mode;
    size_t num_lines;
    bool is_symlink;     /* 0 for false, 1 for true */
    char* basepath;
    char* filename;
    char* extension;
    char* absolute_path;
    char* buffer;       /* this will hold the whole file and lines will index into it */
    char** lines;
} __file_struct;


typedef struct __dir_struct {
    int num_subitems;
    int num_subdirs;
    int num_subfiles;
    char* full_path;
    char** subitems;
    char** subdirs;
    char** subfiles;
    char** subitems_fullpath;
    char** subdirs_fullpath;
    char** subfiles_fullpath;
} __dir_struct;


/* private functions */
static char*   __str_duplicate(const char* s);
static char*   __str_extract_substring(const char* s, size_t start, size_t length);
static int     __str_find_reverse(const char* s, const char c);
static char**  __str_split_string_any(char* s, const char* s2, size_t* num);
static int     __str_find_any(const char* s, const char* s2);
static size_t  __str_find_cnt_any(const char* s, const char* s2);
static void    __parse_file_info(const char* full_filepath, char** filepath, char** filename);
static void    __free_double_array(char** arr, size_t num_elms);
static int     __cmp_str(const void* a, const void* b);
static char*   __clean_path(const char* path);
static int     __find_last_sep(const char* s);
/* platform layer: wrapper functions for windows and posix systems support */
static char*   __fs_realpath(const char* path);
static char*   __fs_absolute_path(const char* path);
static size_t  __fs_root_length(const char* path);
static char*   __fs_getcwd(char* buf, size_t size);
static int     __fs_stat(const char* path, struct stat* stats);
static int     __fs_is_symlink(const char* path);
static int     __fs_mkdir(const char* path, mode_t mode);
static int     __fs_rmdir(const char* path);
static char**  __fs_list_dir(const char* path, int* elms);



int fs_identify_path(const char* path) {
    if (path == NULL)
        return FS_NOT_VALID;

    /* Handle trailing path separators by stat'ing a copy without them. Use a
       stack buffer so this can't fail for lack of memory; only paths longer
       than it need a heap copy. */
    char buf[4096];
    char* heap_path = NULL;
    const char* check = path;
    size_t len = strlen(path);
    size_t root = __fs_root_length(path);
    if (len > root && len > 1 && __IS_SEP(path[len - 1])) {
        if (len < sizeof(buf)) {
            memcpy(buf, path, len + 1);
            while (len > root && len > 1 && __IS_SEP(buf[len - 1]))
                buf[--len] = '\0';
            check = buf;
        } else {
            heap_path = __clean_path(path);
            if (heap_path == NULL)
                return FS_NOT_VALID;
            check = heap_path;
        }
    }

    errno = 0;
    struct stat stats;
    int res = __fs_stat(check, &stats);
    free(heap_path);
    if (res == -1) {
        if (errno == ENOENT)
            return FS_NO_EXISTS;
        return FS_NOT_VALID;
    }

    if (S_ISDIR(stats.st_mode) != 0)
        return FS_DIRECTORY;
    if (S_ISREG(stats.st_mode) != 0)
        return FS_FILE;
    return FS_NOT_VALID;
}

int fs_is_symlink(const char* path) {
    if (path == NULL)
        return FS_FAILURE;

    return __fs_is_symlink(path);
}

char* fs_resolve_path(const char* path) {
    if (path == NULL)
        return NULL;
    if (path[0] == '\0' || (path[0] == '.' && path[1] == '\0'))
        return fs_cwd();
    return __fs_absolute_path(path);
}

char* fs_combine_filepath(const char* path, const char* filename) {
    return fs_combine_filepath_alt(path, filename, NULL);
}

char* fs_combine_filepath_alt(const char* path, const char* filename, char* res) {
    if (path == NULL && filename == NULL)
        return NULL;  /* error case */
    if (path == NULL) {
        if (res == NULL)
            return __str_duplicate(filename);
        return strcpy(res, filename);
    }
    if (filename == NULL) {
        if (res == NULL)
            return __str_duplicate(path);
        return strcpy(res, path);
    }

    int p_len = strlen(path);
    if (p_len == 0) {  /* nothing to join; avoid reading path[-1] */
        if (res == NULL)
            return __str_duplicate(filename);
        return strcpy(res, filename);
    }

    if (res == NULL) {
        res = (char*)calloc(p_len + strlen(filename) + 2, sizeof(char)); /* 2 for FS_PATH_SEPARATOR and NULL */
        if (res == NULL)
            return NULL;
    }

    strcpy(res, path);
    if (__IS_SEP(res[p_len - 1])) {
        --p_len;
    }
    res[p_len] = FS_PATH_SEPARATOR;
    strcpy(res + 1 + p_len, filename);

    return res;
}

char* fs_cwd(void) {
    size_t malsize = 16; /* some defult power of 2... */
    char* buf = (char*)malloc(malsize);
    if (buf == NULL)
        return NULL;
    errno = 0;
    while (__fs_getcwd(buf, malsize) == NULL) {
        if (errno != ERANGE) {  /* a real error, not just a small buffer */
            free(buf);
            return NULL;
        }
        malsize *= 2;
        char* tmp = (char*)realloc(buf, malsize * sizeof(char));
        if (tmp == NULL) {
            free(buf);
            return NULL;
        }
        buf = tmp;
        errno = 0;
    }
    return buf;
}

int fs_rename(const char* path, const char* new_path) {
    if (path == NULL || new_path == NULL)
        return FS_NOT_VALID;

    errno = 0;
    int res = rename(path, new_path);
    if (res == 0)
        return FS_SUCCESS;
    if (errno == ENOENT)
        return FS_NO_EXISTS;
    return FS_FAILURE;
}

int fs_move(const char* path, const char* new_path) {
    return fs_rename(path, new_path);
}

int fs_touch(const char* path) {
    return fs_touch_alt(path, S_IRWXU | S_IRGRP | S_IWGRP);
}

int fs_touch_alt(const char* path, mode_t mode) {
    if (path == NULL)
        return FS_NOT_VALID;

    int pfd;
    if ((pfd = open(path, O_CREAT, mode)) == -1)
        return FS_FAILURE;
    close(pfd);

    if (fs_identify_path(path) == FS_FILE) {
        fs_set_permissions(path, mode);
        return FS_SUCCESS;
    }
    return FS_FAILURE;
}

int fs_remove_file(const char* path) {
    int res = fs_identify_path(path);
    if (res != FS_FILE)
        return FS_NOT_VALID;

    res = remove(path);  /* should supports windows and posix OSes */
    if (res == 0)
        return FS_SUCCESS;
    return FS_FAILURE;
}

int fs_mkdir(const char* path, bool recursive) {
    return fs_mkdir_alt(path, recursive, S_IRWXU | S_IRGRP | S_IWGRP | S_IROTH);  /* drwxrw-r-- */
}

int fs_mkdir_alt(const char* path, bool recursive, mode_t mode) {
    if (path == NULL)
        return FS_NOT_VALID;
    size_t len = strlen(path);
    if (len == 0)
        return FS_NOT_VALID;

    errno = 0;
    struct stat stats;
    if (__fs_stat(path, &stats) != -1) {
        return FS_EXISTS;
    }

    if (!recursive) {
        return __fs_mkdir(path, mode);
    }

    /* need to start by finding a way to resolve the relative paths! */
    char* new_path = fs_resolve_path(path);
    if (new_path == NULL)
        return FS_NOT_VALID;

    /* add a trailing FS_PATH_SEPARATOR for the loop to work! */
    len = strlen(new_path);
    char* tmp = (char*)realloc(new_path, len + 2);
    if (tmp == NULL) {
        free(new_path);
        return FS_FAILURE;
    }
    tmp[len] = FS_PATH_SEPARATOR;
    tmp[len + 1] = '\0';
    new_path = tmp;
    tmp = NULL;

    /* create each prefix in turn, starting after the root ("/" or "C:\\") */
    size_t root = __fs_root_length(new_path);
    char* p;
    for (p = strpbrk(new_path + (root > 0 ? root : 1), __SEPS); p != NULL; p = strpbrk(p + 1, __SEPS)) {
        char sep = *p;
        *p = '\0';
        int res = __fs_mkdir(new_path, mode);
        *p = sep;
        if (res == FS_FAILURE) {
            free(new_path);
            return FS_FAILURE;
        }
    }
    free(new_path);
    return FS_SUCCESS;
}

int fs_rmdir(const char* path) {
    return fs_rmdir_alt(path, false);  /* do not default to recursive! */
}

int fs_rmdir_alt(const char* path, bool recursive) {
    int res = fs_identify_path(path);
    if (res == FS_NO_EXISTS)
        return FS_NO_EXISTS;
    if (res != FS_DIRECTORY)
        return FS_NOT_VALID;

    if (recursive == false)
        return __fs_rmdir(path);

    /* recursively go through and clean everything up... */
    res = __fs_rmdir(path);
    if (res != FS_NOT_EMPTY)
        return res;  /* removed, or failed for a reason other than being non-empty */

    int num_elms = 0;
    char** paths = __fs_list_dir(path, &num_elms);
    if (paths == NULL)
        return FS_FAILURE;

    int i, status = FS_SUCCESS;
    for (i = 0; i < num_elms && status == FS_SUCCESS; ++i) {
        char* tmp = fs_combine_filepath(path, paths[i]);
        if (tmp == NULL) {
            status = FS_FAILURE;
            break;
        }

        int type = fs_identify_path(tmp);
        if (type == FS_FILE)
            status = fs_remove_file(tmp) == FS_SUCCESS ? FS_SUCCESS : FS_FAILURE;
        else if (type == FS_DIRECTORY)
            status = fs_rmdir_alt(tmp, recursive) == FS_SUCCESS ? FS_SUCCESS : FS_FAILURE;
        else
            status = FS_FAILURE;  /* something went wrong; a symlink or something else was encountered... */
        free(tmp);
    }
    __free_double_array(paths, num_elms);

    if (status != FS_SUCCESS)
        return FS_FAILURE;
    /* only report success if the directory itself is gone */
    return __fs_rmdir(path) == FS_SUCCESS ? FS_SUCCESS : FS_FAILURE;
}

char** fs_list_dir(const char* path, int* items) {
    *items = 0; /* set the easy default */
    if (fs_identify_path(path) != FS_DIRECTORY)
        return NULL;
    return __fs_list_dir(path, items);
}

int fs_get_raw_mode(const char* path) {
    if (path == NULL)
        return FS_NOT_VALID;
    struct stat stats;
    if (__fs_stat(path, &stats) == -1) {
        if (errno == ENOENT)
            return FS_NO_EXISTS;
        return FS_FAILURE;
    }
    return stats.st_mode;
}

int fs_get_permissions(const char* path) {
    int t_mode = fs_get_raw_mode(path);
    if (t_mode == FS_NOT_VALID || t_mode == FS_FAILURE || t_mode == FS_NO_EXISTS)
        return t_mode;
    return t_mode & (S_IRWXU | S_IRWXG | S_IRWXO);
}

int fs_set_permissions(const char* path, mode_t mode) {
    int res = fs_identify_path(path);
    if (res != FS_FILE && res != FS_DIRECTORY)
        return FS_NOT_VALID;

    res = chmod(path, mode);
    if (res == 0)
        return FS_SUCCESS;
    return FS_FAILURE;
}

char* fs_mode_to_string(mode_t mode) {
    return fs_mode_to_string_alt(mode, NULL);
}

char* fs_mode_to_string_alt(mode_t mode, char* res) {
    char* tmp;
    if (res == NULL)
        tmp = (char*)calloc(11, sizeof(char));
    else
        tmp = res;
    if (tmp == NULL)
        return NULL;

    tmp[0] = S_ISDIR(mode) == 0 ? '-' : 'd';
    tmp[1] = (mode & S_IRUSR) ? 'r' : '-';
    tmp[2] = (mode & S_IWUSR) ? 'w' : '-';
    tmp[3] = (mode & S_IXUSR) ? 'x' : '-';
    tmp[4] = (mode & S_IRGRP) ? 'r' : '-';
    tmp[5] = (mode & S_IWGRP) ? 'w' : '-';
    tmp[6] = (mode & S_IXGRP) ? 'x' : '-';
    tmp[7] = (mode & S_IROTH) ? 'r' : '-';
    tmp[8] = (mode & S_IWOTH) ? 'w' : '-';
    tmp[9] = (mode & S_IXOTH) ? 'x' : '-';
    tmp[10] = '\0';
    res = tmp;
    tmp = NULL;
    return res;
}

unsigned short fs_string_to_mode(const char* s) {
    unsigned short res = 0;
    if (s == NULL || strlen(s) != 10)
        return FS_INVALID_MODE;
    /* skip the directory char */
    res |= s[1] == 'r' ? S_IRUSR : 0;
    res |= s[2] == 'w' ? S_IWUSR : 0;
    res |= s[3] == 'x' ? S_IXUSR : 0;
    res |= s[4] == 'r' ? S_IRGRP : 0;
    res |= s[5] == 'w' ? S_IWGRP : 0;
    res |= s[6] == 'x' ? S_IXGRP : 0;
    res |= s[7] == 'r' ? S_IROTH : 0;
    res |= s[8] == 'w' ? S_IWOTH : 0;
    res |= s[9] == 'x' ? S_IXOTH : 0;
    return res;
}

/*******************************************************************************
*   file Objects
*******************************************************************************/

file_t f_init(const char* filepath) {
    if (filepath == NULL)
        return NULL;
    errno = 0;
    struct stat stats;
    if (__fs_stat(filepath, &stats) == -1) {
        /*__print_out_stat_errno(errno); */
        return NULL;
    }

    mode_t mode = stats.st_mode;
    if (S_ISREG(mode) == 0)
        return NULL; /* it isn't a file or symlink */

    file_t f = (file_t)calloc(1, sizeof(file_struct));
    if (f == NULL)
        return NULL;
    /* set the defaults */
    f->filename = NULL;
    f->extension = NULL;
    f->absolute_path = NULL;
    f->filesize = 0;
    f->num_lines = 0;
    f->lines = NULL;
    f->mode = mode;
    f->filesize = stats.st_size;
    f->is_symlink = fs_is_symlink(filepath) == FS_SUCCESS ? true : false;

    char* path = NULL;
    __parse_file_info(filepath, &path, &f->filename);
    f->basepath = path == NULL ? NULL : __fs_realpath(path);
    free(path);
    if (f->basepath == NULL || f->filename == NULL) {
        f_free(f);
        return NULL;
    }
    f->absolute_path = fs_combine_filepath(f->basepath, f->filename);
    if (f->absolute_path == NULL) {
        f_free(f);
        return NULL;
    }
    int ex_pos = __str_find_reverse(f->filename, '.');
    if (ex_pos != -1 && (size_t)ex_pos + 1 < strlen(f->filename)) {  /* "file." has no extension */
        f->extension = __str_extract_substring(f->filename, ex_pos + 1, strlen(f->filename));
        if (f->extension == NULL) {
            f_free(f);
            return NULL;
        }
    }

    return f;
}


void f_free(file_t f) {
    if (f == NULL)
        return;
    free(f->basepath);
    free(f->filename);
    free(f->extension);
    free(f->absolute_path);
    size_t i;
    for (i = 0; i < f->num_lines; ++i)
        f->lines[i] = NULL;
    free(f->lines);
    free(f->buffer);

    /* Set everything to a default value */
    f->filesize = 0;
    f->mode = 0;
    f->num_lines = 0;
    f->is_symlink = false;
    f->basepath = NULL;
    f->filename = NULL;
    f->extension = NULL;
    f->absolute_path = NULL;
    f->buffer = NULL;
    f->lines = NULL;

    free(f);
}

bool f_is_symlink(file_t f) {
    return f->is_symlink;
}

const char* f_absolute_path(file_t f) {
    return f->absolute_path;
}

const char* f_basedir(file_t f) {
    return f->basepath;
}

const char* f_filename(file_t f) {
    return f->filename;
}

const char* f_extension(file_t f) {
    return f->extension;
}

size_t f_filesize(file_t f) {
    return f->filesize;
}

unsigned short f_permissions(file_t f) {
    return f->mode & (S_IRWXU | S_IRWXG | S_IRWXO);
}

size_t f_number_lines(file_t f) {
    return f->num_lines;
}

char** f_lines(file_t f) {
    return f->lines;
}

char* f_buffer(file_t f) {
    return f->buffer;
}

const char* f_read_file(file_t f) {
    /* any previously parsed lines point into the old buffer */
    free(f->lines);
    f->lines = NULL;
    f->num_lines = 0;
    free(f->buffer);
    f->buffer = NULL;

    FILE* fobj = fopen(f->absolute_path, "rb");
    if (fobj == NULL)
        return NULL;

    /* the file may have changed size since f_init */
    struct stat stats;
    if (__fs_stat(f->absolute_path, &stats) == 0)
        f->filesize = stats.st_size;

    f->buffer = (char*)calloc(f->filesize + 1, sizeof(char));
    if (f->buffer == NULL) {
        fclose(fobj);
        return NULL;
    }
    size_t read = fread(f->buffer, sizeof(char), f->filesize, fobj);
    fclose(fobj);
    if (read != f->filesize) {
        free(f->buffer);
        f->buffer = NULL;
        return NULL;
    }
    return f->buffer;
}

char** f_parse_lines(file_t f) {
    /* the buffer is split in place, so it can only be parsed once per read */
    if (f->lines != NULL)
        return f->lines;

    if (f->buffer == NULL) {
        const char* buf = f_read_file(f);
        if (buf == NULL)
            return NULL;
    }

    size_t num = 0;
    char** res = __str_split_string_any(f->buffer, "\n\r\f", &num);
    if (res == NULL)
        return NULL;
    f->num_lines = num;
    f->lines = res;
    return res;
}

/*******************************************************************************
*   Directory Objects
*******************************************************************************/
dir_t d_init(const char* path) {
    if (fs_identify_path(path) != FS_DIRECTORY) {
        return NULL;  /* error state */
    }

    dir_t d = (dir_t)calloc(1, sizeof(dir_struct));
    if (d == NULL)
        return NULL;
    d->full_path = fs_resolve_path(path);
    if (d->full_path == NULL) {
        free(d);
        return NULL;
    }
    d->num_subitems = 0;
    d->num_subfiles = 0;
    d->num_subdirs = 0;
    d->subitems = NULL;
    d->subitems_fullpath = NULL;
    d->subdirs = NULL;
    d->subdirs_fullpath = NULL;
    d->subfiles = NULL;
    d->subfiles_fullpath = NULL;

    if (d_update_list(d) != FS_SUCCESS) {  /* can't be read, or out of memory */
        d_free(d);
        return NULL;
    }
    return d;
}

void d_free(dir_t d) {
    if (d == NULL)
        return;

    int i;

    for (i = 0; i < d->num_subdirs; ++i)
        d->subdirs[i] = NULL;
    free(d->subdirs);

    for (i = 0; i < d->num_subdirs; ++i)
        d->subdirs_fullpath[i] = NULL;
    free(d->subdirs_fullpath);

    for (i = 0; i < d->num_subfiles; ++i)
        d->subfiles[i] = NULL;
    free(d->subfiles);

    for (i = 0; i < d->num_subfiles; ++i)
        d->subfiles_fullpath[i] = NULL;
    free(d->subfiles_fullpath);

    __free_double_array(d->subitems, d->num_subitems);
    __free_double_array(d->subitems_fullpath, d->num_subitems);

    free(d->full_path);

    /* Set everything to a default value */
    d->num_subitems = 0;
    d->num_subdirs = 0;
    d->num_subfiles = 0;
    d->full_path = NULL;
    d->subitems = NULL;
    d->subdirs = NULL;
    d->subfiles = NULL;
    d->subitems_fullpath = NULL;
    d->subdirs_fullpath = NULL;
    d->subfiles_fullpath = NULL;

    free(d);
}

const char* d_fullpath(dir_t d) {
    return d->full_path;
}

char** d_list_dir(dir_t d) {
    return d->subitems;
}

int d_update_list(dir_t d) {
    int tmp = 0;
    char** new_ls = fs_list_dir(d->full_path, &tmp);
    if (new_ls == NULL)
        return FS_FAILURE;

    /* allocate one extra slot so a NULL result always means out of memory
       (calloc(0, ...) is allowed to return NULL) */
    size_t slots = (size_t)tmp + 1;
    char** items_fullpath = (char**)calloc(slots, sizeof(char*));
    char** files = (char**)calloc(slots, sizeof(char*));
    char** files_fullpath = (char**)calloc(slots, sizeof(char*));
    char** dirs = (char**)calloc(slots, sizeof(char*));
    char** dirs_fullpath = (char**)calloc(slots, sizeof(char*));
    int i;
    bool ok = items_fullpath != NULL && files != NULL && files_fullpath != NULL && dirs != NULL && dirs_fullpath != NULL;
    for (i = 0; ok && i < tmp; ++i) {
        items_fullpath[i] = fs_combine_filepath(d->full_path, new_ls[i]);
        ok = items_fullpath[i] != NULL;
    }
    if (!ok) {  /* leave the previous listing in place */
        __free_double_array(new_ls, tmp);
        if (items_fullpath != NULL)
            __free_double_array(items_fullpath, tmp);
        free(files);
        free(files_fullpath);
        free(dirs);
        free(dirs_fullpath);
        return FS_FAILURE;
    }

    /* make sure previously pulled information is free */
    __free_double_array(d->subitems, d->num_subitems);
    __free_double_array(d->subitems_fullpath, d->num_subitems);
    free(d->subdirs);
    free(d->subdirs_fullpath);
    free(d->subfiles);
    free(d->subfiles_fullpath);

    /* now pull everything */
    d->num_subitems = tmp;
    d->subitems = new_ls;
    d->subitems_fullpath = items_fullpath;
    d->subfiles = files;
    d->subfiles_fullpath = files_fullpath;
    d->subdirs = dirs;
    d->subdirs_fullpath = dirs_fullpath;

    /* now parse into different types */
    d->num_subdirs = 0;
    d->num_subfiles = 0;
    for (i = 0; i < d->num_subitems; ++i) {
        if (fs_identify_path(d->subitems_fullpath[i]) == FS_DIRECTORY) {
            /* place it into the directory list */
            d->subdirs[d->num_subdirs] = d->subitems[i];
            d->subdirs_fullpath[d->num_subdirs] = d->subitems_fullpath[i];
            ++d->num_subdirs;
        } else {
            /* place it into the files list */
            d->subfiles[d->num_subfiles] = d->subitems[i];
            d->subfiles_fullpath[d->num_subfiles] = d->subitems_fullpath[i];
            ++d->num_subfiles;
        }
    }

    /* reduce the memory needed for subfiles and subdirs; keep the original
       allocation if shrinking fails (or would be a 0-byte realloc) */
    if (d->num_subdirs > 0) {
        char** t = (char**)realloc(d->subdirs, sizeof(char*) * d->num_subdirs);
        if (t != NULL)
            d->subdirs = t;
        t = (char**)realloc(d->subdirs_fullpath, sizeof(char*) * d->num_subdirs);
        if (t != NULL)
            d->subdirs_fullpath = t;
    }
    if (d->num_subfiles > 0) {
        char** t = (char**)realloc(d->subfiles, sizeof(char*) * d->num_subfiles);
        if (t != NULL)
            d->subfiles = t;
        t = (char**)realloc(d->subfiles_fullpath, sizeof(char*) * d->num_subfiles);
        if (t != NULL)
            d->subfiles_fullpath = t;
    }

    return FS_SUCCESS;
}

int d_num_items(dir_t d) {
    return d->num_subitems;
}

char** d_dirs(dir_t d) {
    return d->subdirs;
}

int d_num_dirs(dir_t d) {
    return d->num_subdirs;
}

char** d_files(dir_t d) {
    return d->subfiles;
}

int d_num_files(dir_t d) {
    return d->num_subfiles;
}

char** d_items_full_path(dir_t d) {
    return d->subitems_fullpath;
}

char** d_files_full_path(dir_t d) {
    return d->subfiles_fullpath;
}

char** d_dirs_full_path(dir_t d) {
    return d->subdirs_fullpath;
}

/*******************************************************************************
*   PRIVATE FUNCTIONS
*******************************************************************************/
static char* __str_duplicate(const char* s) {
    size_t len = strlen(s);
    char* buf = (char*)malloc((len + 1) * sizeof(char));
    if (buf == NULL)
        return NULL;
    strcpy(buf, s);
    buf[len] = '\0';
    return buf;
}

static int __str_find_reverse(const char* s, const char c) {
    const char* loc = strrchr((char*)s, c);
    if (loc == NULL)
        return -1;
    return loc - s;
}

/* index of the last path separator ('/' or, on Windows, '\\' too); -1 if none */
static int __find_last_sep(const char* s) {
    int i, res = -1;
    for (i = 0; s[i] != '\0'; ++i) {
        if (__IS_SEP(s[i]))
            res = i;
    }
    return res;
}

static char* __str_extract_substring(const char* s, size_t start, size_t length) {
    unsigned int len = strlen(s);
    if (start >= len)
        return NULL;
    if (start + length > len)
        return __str_duplicate(s + start);

    char* ret = (char*)calloc(length + 1, sizeof(char));
    if (ret == NULL)
        return NULL;
    strncpy(ret, s + start, length);
    return ret;
}

static char** __str_split_string_any(char* s, const char* s2, size_t* num) {
    const char* find;
    if (s2 == NULL)
        find = " \n\r\f\v\t";
    else
        find = s2;

    size_t max_size = __str_find_cnt_any(s, find);
    char** results = (char**)calloc(max_size + 1,  sizeof(char*));
    if (results == NULL)
        return NULL;
    char* loc = s;
    int cnt = 0;
    int len = __str_find_any(loc, find);

    while (len != -1) {
        if (len == 0) {
            loc[0] = '\0';
            len = __str_find_any(++loc, find);
            continue;
        }
        results[cnt++] = loc;
        loc += len;
        loc[0] = '\0';
        len = __str_find_any(++loc, find);
    }
    if (loc[0] != '\0')
        results[cnt++] = loc;
    *num = cnt;

    /* realloc to 0 bytes may free `results` and return NULL */
    if (cnt == 0)
        return results;
    char** v = (char**)realloc(results, cnt * sizeof(char*));
    if (v == NULL)
        return results;
    return v;
}

static int __str_find_any(const char* s, const char* s2) {
    const char* loc = strpbrk((char*)s, s2);
    if (loc == NULL)
        return -1;
    return loc - s;
}

static size_t __str_find_cnt_any(const char* s, const char* s2) {
    size_t res = 0;
    const char* loc = strpbrk((char*)s, s2);
    while (loc != NULL) {
        ++res;
        loc = strpbrk(loc + 1, s2);
    }
    return res;
}

static void __free_double_array(char** arr, size_t num_elms) {
    size_t i;
    for (i = 0; i < num_elms; ++i) {
        free(arr[i]);
    }
    free(arr);
}

static void __parse_file_info(const char* full_filepath, char** filepath, char** filename) {
    /* ensure path and filename are not leaking memory */
    free(*filepath);
    free(*filename);

    if (full_filepath == NULL || strlen(full_filepath) == 0) {
        (*filepath) = NULL;
        (*filename) = NULL;
        return;
    }

    int pathlen = strlen(full_filepath);

    int slash_loc = __find_last_sep(full_filepath);
    if (slash_loc == -1) {
        (*filepath) = __str_duplicate(".");
        (*filename) = __str_duplicate(full_filepath);
        return;
    }

    if ((size_t)slash_loc < __fs_root_length(full_filepath)) {
        /* file directly under the root ("/" or "C:\\"): keep the root's separator */
        *filepath = __str_extract_substring(full_filepath, 0, slash_loc + 1);
    } else {
        *filepath = __str_extract_substring(full_filepath, 0, slash_loc);
    }
    *filename = __str_extract_substring(full_filepath, slash_loc + 1, pathlen);
    return;
}

static int __cmp_str(const void* a, const void* b) {
    return strcmp(*(const char**)a, *(const char**)b);
}

static char* __clean_path(const char* path) {
    if (path == NULL)
        return NULL;

    char* clean_path = __str_duplicate(path);
    if (clean_path == NULL)
        return NULL;

    int len = strlen(clean_path);
    // Remove trailing separators, but keep at least one character (for root "/" case)
    int root = (int)__fs_root_length(clean_path);
    while (len > 1 && len > root && __IS_SEP(clean_path[len - 1])) {
        clean_path[len - 1] = '\0';
        len--;
    }

    return clean_path;
}

/*******************************************************************************
*   PLATFORM LAYER: every Windows / POSIX difference is handled here
*******************************************************************************/
/* absolute path of `path`, allocated; NULL on failure */
static char* __fs_realpath(const char* path) {
#if FS_WINDOWS
    /*  NOTE: unlike POSIX realpath, _fullpath doesn't resolve symlinks and
        doesn't fail for paths that don't exist */
    char* result = _fullpath(NULL, path, _MAX_PATH);
    if (result != NULL) {
        /* Remove a trailing path separator to match POSIX behavior, but keep
           the root's ("C:\\" must not become "C:", the cwd on drive C) */
        size_t len = strlen(result);
        if (len > __fs_root_length(result) && __IS_SEP(result[len - 1]))
            result[len - 1] = '\0';
    }
    return result;
#else
    return realpath(path, NULL);
#endif
}

/*  absolute version of `path` (which may not exist yet), allocated; NULL on
    failure. "." and ".." are resolved, and on POSIX so are symlinks in the
    part of the path that exists. */
static char* __fs_absolute_path(const char* path) {
#if FS_WINDOWS
    /* _fullpath handles paths that don't exist, resolves "." and "..", and
       normalizes '/' to '\\' */
    return __fs_realpath(path);
#else
    char* new_path = NULL;
    char* tmp = __str_duplicate(path);
    if (tmp == NULL)
        return NULL;

    /* walk back from the last separator until a prefix resolves, then append
       the (possibly not yet existing) remainder to it */
    int pos = __find_last_sep(tmp);
    while (pos != -1) {
        char sep = tmp[pos];
        tmp[pos] = '\0';
        char* p;
        if (pos == 0) {
            /* the prefix is the root itself; realpath("") fails */
            const char root[2] = {FS_PATH_SEPARATOR, '\0'};
            p = __fs_realpath(root);
        } else {
            p = __fs_realpath(tmp);
        }
        if (p != NULL) {
            new_path = fs_combine_filepath(p, tmp + pos + 1);
            free(p);
            break;
        }
        int tmp_pos = __find_last_sep(tmp);
        tmp[pos] = sep;
        pos = tmp_pos;
    }
    free(tmp);

    /* nothing resolved: a relative path whose first component does not exist
       (or has no separator at all), so it is relative to the cwd */
    if (new_path == NULL) {
        if (__IS_SEP(path[0]))
            return NULL;  /* could not even resolve the root */
        char* cwd = fs_cwd();
        if (cwd == NULL)
            return NULL;
        new_path = fs_combine_filepath(cwd, path);
        free(cwd);
        if (new_path == NULL)
            return NULL;
    }

    /* ensure no trailing separator (but keep the root) */
    size_t len = strlen(new_path);
    if (len > 1 && len > __fs_root_length(new_path) && __IS_SEP(new_path[len - 1]))
        new_path[len - 1] = '\0';

    return new_path;
#endif
}

/*  length of the root of an absolute path: "/" -> 1, and on Windows "C:\\" -> 3,
    "C:" -> 2 (drive-relative), "\\" -> 1; 0 for a relative path */
static size_t __fs_root_length(const char* path) {
#if FS_WINDOWS
    if (((path[0] >= 'A' && path[0] <= 'Z') || (path[0] >= 'a' && path[0] <= 'z')) && path[1] == ':')
        return __IS_SEP(path[2]) ? 3 : 2;
#endif
    return __IS_SEP(path[0]) ? 1 : 0;
}

/*  stat() that follows symlinks on every platform. Windows' CRT stat reports
    a symlink's own size (0) rather than its target's, so for a symlink to a
    file, get the details from the target by opening it (which follows the
    link). */
static int __fs_stat(const char* path, struct stat* stats) {
#if FS_WINDOWS
    int res = stat(path, stats);
    if (res != 0)
        return res;
    DWORD attrs = GetFileAttributesA(path);
    if (attrs != INVALID_FILE_ATTRIBUTES && (attrs & FILE_ATTRIBUTE_REPARSE_POINT) && !(attrs & FILE_ATTRIBUTE_DIRECTORY)) {
        int fd = _open(path, _O_RDONLY | _O_BINARY);
        if (fd != -1) {
            struct stat target;
            if (fstat(fd, &target) == 0)
                *stats = target;
            _close(fd);
        }
    }
    return 0;
#else
    return stat(path, stats);
#endif
}

static char* __fs_getcwd(char* buf, size_t size) {
#if FS_WINDOWS
    return _getcwd(buf, (int)size);
#else
    return getcwd(buf, size);
#endif
}

static int __fs_is_symlink(const char* path) {
#if FS_WINDOWS
    DWORD attrs = GetFileAttributesA(path);
    if (attrs == INVALID_FILE_ATTRIBUTES)
        return FS_FAILURE;

    if (attrs & FILE_ATTRIBUTE_REPARSE_POINT) {
        /* distinguish symlinks from other reparse points (e.g. junctions);
           for reparse points, dwReserved0 holds the reparse tag */
        WIN32_FIND_DATAA findData;
        HANDLE hFind = FindFirstFileA(path, &findData);
        if (hFind != INVALID_HANDLE_VALUE) {
            FindClose(hFind);
            if (findData.dwReserved0 == IO_REPARSE_TAG_SYMLINK)
                return FS_SUCCESS;
        }
    }
    return FS_FAILURE;
#else
    struct stat stats;
    if (lstat(path, &stats) == -1)
        return FS_FAILURE;  /* doesn't exist or can't be checked: not a (usable) symlink */
    if (S_ISLNK(stats.st_mode) != 0)
        return FS_SUCCESS;
    return FS_FAILURE;
#endif
}

static int __fs_mkdir(const char* path, mode_t mode) {
    errno = 0;
#if FS_WINDOWS
    (void)mode; /* Windows directories don't take a mode */
    int res = _mkdir(path);
#else
    int res = mkdir(path, mode);
#endif
    if (res == -1) {
        if (errno != EEXIST) {
            return FS_FAILURE;
        }
    }
    return FS_EXISTS;
}

static int __fs_rmdir(const char* path) {
    errno = 0;
#if FS_WINDOWS
    int res = _rmdir(path);
#else
    int res = rmdir(path);
#endif
    if (res == -1) {
        if (errno == EEXIST || errno == ENOTEMPTY)
            return FS_NOT_EMPTY;
        return FS_FAILURE;
    }
    return FS_SUCCESS;
}

static char** __fs_list_dir(const char* path, int* elms) {
    int growth_num = 10;
    int cur_size = growth_num;
    char** paths = (char**)calloc(cur_size, sizeof(char*));
    *elms = 0;
    if (paths == NULL)
        return NULL;
    bool failed = false;  /* a listing is all or nothing */

#if FS_WINDOWS
    /* use the ANSI (A) API explicitly, so defining UNICODE can't change it */
    WIN32_FIND_DATAA findFileData;
    HANDLE hFind;
    /* "<path>\*", sized to the path (a fixed MAX_PATH buffer silently
       truncated long paths, listing a different directory) */
    size_t path_len = strlen(path);
    char* search_path = (char*)malloc(path_len + 3);
    if (search_path == NULL) {
        free(paths);
        return NULL;
    }
    memcpy(search_path, path, path_len);
    if (path_len > 0 && __IS_SEP(path[path_len - 1]))
        memcpy(search_path + path_len, "*", 2);
    else
        memcpy(search_path + path_len, "\\*", 3);

    hFind = FindFirstFileA(search_path, &findFileData);
    free(search_path);
    int el_num = 0;
    if (hFind == INVALID_HANDLE_VALUE) {
        failed = true;  /* even an empty directory lists "." */
    } else {
        do {
            /* need to skip "." and ".." */
            int item_len = strlen(findFileData.cFileName);
            if (item_len == 1 && findFileData.cFileName[0] == '.')
                continue;
            else if (item_len == 2 && strcmp(findFileData.cFileName, "..") == 0)
                continue;
            char* name = __str_duplicate(findFileData.cFileName);
            if (name == NULL) {
                failed = true;
                break;
            }
            paths[el_num++] = name;

            if (el_num == cur_size) {
                char** tmp = (char**)realloc(paths, sizeof(char*) * (cur_size + growth_num));
                if (tmp == NULL) {
                    failed = true;
                    break;
                }
                cur_size += growth_num;
                paths = tmp;
            }
        } while (FindNextFileA(hFind, &findFileData) != 0);
        FindClose(hFind);
    }
#else
    DIR *d;
    d = opendir(path);
    int el_num = 0;
    if (d == NULL) {
        failed = true;  /* can't be read: an error, not an empty listing */
    } else {
        const struct dirent *dir;
        while ((dir = readdir(d)) != NULL) {
            /* need to skip "." and ".." */
            int item_len = strlen(dir->d_name);
            if (item_len == 1 && dir->d_name[0] == '.')
                continue;
            else if (item_len == 2 && strcmp(dir->d_name, "..") == 0)
                continue;
            char* name = __str_duplicate(dir->d_name);
            if (name == NULL) {
                failed = true;
                break;
            }
            paths[el_num++] = name;

            if (el_num == cur_size) {
                char** tmp = (char**)realloc(paths, sizeof(char*) * (cur_size + growth_num));
                if (tmp == NULL) {
                    failed = true;
                    break;
                }
                cur_size += growth_num;
                paths = tmp;
            }
        }
        closedir(d);
    }
#endif

    if (failed) {
        __free_double_array(paths, el_num);
        return NULL;
    }

    /* shrink to fit; realloc to 0 bytes may free `paths` and return NULL */
    if (el_num > 0 && cur_size != el_num) {
        char** tmp = (char**)realloc(paths, sizeof(char*) * el_num);
        if (tmp != NULL)
            paths = tmp;
    }
    *elms = el_num;
    qsort(paths, el_num, sizeof(const char*), __cmp_str);
    return paths;
}
