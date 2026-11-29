/*******************************************************************************
***  Author: Tyler Barrus
***  email:  barrust@gmail.com
***  License: MIT 2019
*******************************************************************************/
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "stringlib.h"


void s_free_array_of_strings(char** a, int num) {
    int i;
    for (i = 0; i < num; ++i) {
        free(a[i]);
        a[i] = NULL;
    }
    free(a);
}


char* s_duplicate(const char* s) {
    if (s == NULL)
        return NULL;

    size_t len = strlen(s);  /* ensure room for NULL terminated */
    char* buf = (char*)malloc((len + 1) * sizeof(char));
    if (buf == NULL)
        return NULL;
    strcpy(buf, s);
    buf[len] = '\0';
    return buf;
}


char* s_reverse(char* s) {
    if (s == NULL)
        return NULL;

    int i, j;
    for (i = 0, j = strlen(s) - 1; i < j; ++i, --j) {
        char tmp = s[i];
        s[i] = s[j];
        s[j] = tmp;
    }
    return s;
}


size_t s_trim(char* s) {
    if (s == NULL || s[0] == '\0')
        return 0;

    size_t res = 0, j = 0, length = strlen(s);

    /* remove trailing spaces */
    while (length > 0 && isspace((unsigned char)s[length - 1]) != 0) {
        s[--length] = '\0';
        ++res;
    }

    /* count the number of leading spaces */
    while (isspace((unsigned char)s[j]) != 0) ++j;

    /* set our return value */
    res += j;

    /* now we need to move things */
    if (j > 0) {
        size_t i = 0;
        while (j <= length) s[i++] = s[j++];
    }
    return res;
}


char* s_standardize_whitespace(char* s, const char c) {
    if (s == NULL)
        return NULL;

    size_t i = 0;
    while (s[i] != '\0') {
        if (isspace((unsigned char)s[i]))
            s[i] = c;
        ++i;
    }
    return s;
}


char* s_snprintf(const char* fmt, ...) {
    if (fmt == NULL)
        return NULL;

    va_list args;

    va_start(args, fmt);

    int len = vsnprintf(NULL, 0, fmt, args);
    va_end(args);
    if (len < 0)
        return NULL;  /* formatting error (e.g. an unconvertible wide string) */

    char* buf = (char*)malloc(((size_t)len + 1) * sizeof(char));
    if (buf == NULL)
        return NULL; /* must be an error state */

    va_start(args, fmt);
    int res = vsnprintf(buf, (size_t)len + 1, fmt, args);
    va_end(args);
    if (res < 0) {
        free(buf);
        return NULL;
    }

    return buf;
}

/* mark each byte in `chars` in a 256-entry table */
static void __byte_table(const char* chars, unsigned char table[256]) {
    memset(table, 0, 256);
    const unsigned char* c;
    for (c = (const unsigned char*)chars; *c != '\0'; ++c)
        table[*c] = 1;
}

char* s_remove_unwanted_chars(char* s, const char* unwanted) {
    if (s == NULL || unwanted == NULL)
        return s;

    unsigned char drop[256];
    __byte_table(unwanted, drop);

    size_t i = 0, j;
    for (j = 0; s[j] != '\0'; ++j) {
        if (!drop[(unsigned char)s[j]])
            s[i++] = s[j];
    }
    s[i] = '\0';
    return s;
}


char* s_replace_unwanted_chars(char* s, const char* unwanted, const char c) {
    if (s == NULL || unwanted == NULL)
        return s;

    unsigned char replace[256];
    __byte_table(unwanted, replace);

    size_t i;
    for (i = 0; s[i] != '\0'; ++i) {
        if (replace[(unsigned char)s[i]])
            s[i] = c;
    }
    return s;
}


char* s_toupper(char* s) {
    if (s == NULL || s[0] == '\0')
        return s;

    size_t i;
    for (i = 0; s[i] != '\0'; ++i)
        s[i] = (char)toupper((unsigned char)s[i]);
    return s;
}


char* s_tolower(char* s) {
    if (s == NULL || s[0] == '\0')
        return s;

    size_t i;
    for (i = 0; s[i] != '\0'; ++i)
        s[i] = (char)tolower((unsigned char)s[i]);
    return s;
}


int s_find(const char* s, const char c) {
    if (s == NULL)
        return -1;

    const char* loc = strchr((char*)s, c);
    if (loc == NULL)
        return -1;
    return loc - s;
}


int s_find_reverse(const char* s, const char c) {
    if (s == NULL)
        return -1;

    const char* loc = strrchr((char*)s, c);
    if (loc == NULL)
        return -1;
    return loc - s;
}


int s_find_cnt(const char* s, const char c) {
    if (s == NULL)
        return -1;
    if (c == '\0')
        return 0;  /* the terminator is not an occurrence (and searching past it reads out of bounds) */

    int res = 0;
    const char* loc = strchr((char*)s, c);
    while (loc != NULL) {
        ++res;
        loc = strchr(loc + 1, c);
    }
    return res;
}


int s_find_alt(const char*s, const char c, int idx) {
    if (s == NULL || c == '\0')
        return -1;  /* the terminator is not an occurrence (and searching past it reads out of bounds) */

    int i = 0;
    const char* loc = strchr((char*)s, c);
    while (loc != NULL) {
        if (++i == idx)
            break;
        loc = strchr(loc + 1, c);
    }
    if (loc == NULL)
        return -1;
    return loc - s;
}


int s_find_str(const char* s, const char* sub) {
    if (s == NULL || sub == NULL)
        return -1;

    const char* loc = strstr((char*)s, sub);
    if (loc == NULL)
        return -1;
    return loc - s;
}


char* s_strrstr(const char* s, const char* sub) {
    if (s == NULL || sub == NULL || sub[0] == '\0')
        return NULL;

    int len = strlen(sub);
    char* res = NULL;
    char* loc = strstr((char*)s, sub);

    while (loc != NULL) {
        res = loc;
        loc = strstr(loc + len, sub);
    }
    return res;
}


int s_find_str_reverse(const char* s, const char* sub) {
    if (s == NULL || sub == NULL)
        return -1;

    const char* loc = s_strrstr(s, sub);
    if (loc == NULL)
        return -1;
    return loc - s;
}


int s_find_cnt_str(const char* s, const char* sub) {
    if (s == NULL || sub == NULL || sub[0] == '\0')
        return 0;

    int res = 0;
    int len = strlen(sub);
    char* loc = strstr((char*)s, sub);
    while (loc != NULL) {
        ++res;
        loc = strstr(loc + len, sub);
    }
    return res;
}


int s_find_alt_str(const char*s, const char* sub, int idx) {
    if (s == NULL || sub == NULL || sub[0] == '\0')
        return -1;

    int i = 0;
    int len = strlen(sub);
    char* loc = strstr((char*)s, sub);
    while (loc != NULL) {
        if (++i == idx)
            break;
        loc = strstr(loc + len, sub);
    }
    if (loc == NULL)
        return -1;
    return loc - s;
}


int s_find_any(const char* s, const char* s2) {
    if (s == NULL || s2 == NULL)
        return -1;

    const char* loc = strpbrk((char*)s, s2);
    if (loc == NULL)
        return -1;
    return loc - s;
}


int s_find_any_reverse(const char* s, const char* s2) {
    if (s == NULL || s2 == NULL)
        return -1;

    const char* res = NULL;
    const char* loc = strpbrk(s, s2);
    if (loc == NULL)  /* quick exit */
        return -1;

    while (loc != NULL) {
        res = loc; /* it matches a single element... */
        loc = strpbrk(loc + 1, s2);
    }
    return res - s;
}


int s_find_cnt_any(const char* s, const char* s2) {
    if (s == NULL || s2 == NULL)
        return 0;

    int res = 0;
    const char* loc = strpbrk((char*)s, s2);
    while (loc != NULL) {
        ++res;
        loc = strpbrk(loc + 1, s2);
    }
    return res;
}


int s_find_alt_any(const char*s, const char* s2, int idx) {
    if (s == NULL || s2 == NULL)
        return -1;

    int i = 0;
    const char* loc = strpbrk((char*)s, s2);
    while (loc != NULL) {
        if (++i == idx)
            break;
        loc = strpbrk(loc + 1, s2);
    }
    if (loc == NULL)
        return -1;
    return loc - s;
}


char* s_append(char* s1, const char* s2) {
    s1 = s_append_alt(&s1, s2);
    return s1;
}


char* s_append_alt(char* (*s1), const char* s2) {
    if (s2 == NULL)
        return (*s1);

    char* res;
    if ((*s1) == NULL)
        res = (char*)calloc(strlen(s2) + 1, sizeof(char));
    else {
        res = (char*)realloc(*s1, strlen(*s1) + strlen(s2) + 1);
    }

    if (res == NULL) {
        return NULL;  // something went wrong getting memory
    }

    strcat(res, s2);
    /* set s1 pointer to the res pointer */
    *s1 = res;
    res = NULL;
    return *s1;
}

char* s_concat(const char* s1, const char* s2) {
    if (s1 == NULL || s2 == NULL)
        return NULL;
    size_t len1 = strlen(s1), len2 = strlen(s2);
    char* ret = (char*)malloc(len1 + len2 + 1);
    if (ret == NULL)
        return NULL;
    memcpy(ret, s1, len1);
    memcpy(ret + len1, s2, len2 + 1);  /* includes the '\0' */
    return ret;
}


int s_cmp(const char* s1, const char* s2) {
    return s_cmp_alt(s1, s2, CASE_SENSITIVE);  /* we want it case sensitive */
}


int s_cmp_alt(const char* s1, const char* s2, int casesensitive) {
    if (s1 == s2)  // then they point to the same thing!
        return 0;
    else if (s1 == NULL)  // give it some behavior
        return -1;
    else if (s2 == NULL)
        return 1;

    if (casesensitive) {
        return strcmp(s1, s2);
    }

    /* compare character by character; this cannot fail, so it must not
       allocate. Identical bytes need no tolower() call, which is the common
       case and the expensive part. */
    const unsigned char* p1 = (const unsigned char*)s1;
    const unsigned char* p2 = (const unsigned char*)s2;
    for (;; ++p1, ++p2) {
        if (*p1 == *p2) {
            if (*p1 == '\0')
                return 0;
            continue;
        }
        int diff = tolower(*p1) - tolower(*p2);
        if (diff != 0)
            return diff;
    }
}


char* s_extract_substring(const char* s, size_t start, size_t length) {
    if (s == NULL)
        return NULL;

    size_t len = strlen(s);
    if (start >= len)
        return NULL;
    if (length > len - start)  /* written this way so it cannot overflow */
        return s_duplicate(s + start);

    char* ret = (char*)calloc(length + 1, sizeof(char));
    if (ret == NULL)
        return NULL;
    strncpy(ret, s + start, length);
    return ret;
}


char* s_extract_substring_str(const char* s, const char* sub, size_t length) {
    int start = s_find_str(s, sub);
    if (start == -1)
        return NULL;
    return s_extract_substring(s, start, length);
}


char* s_extract_substring_c(const char* s, const char c, size_t length) {
    int start = s_find(s, c);
    if (start == -1)
        return NULL;
    return s_extract_substring(s, start, length);
}


/*  allocated copy of the `len` characters at `s` (the split functions know
    each token's length; s_extract_substring would strlen() the rest of the
    string for every token, making splitting quadratic) */
static char* __copy_token(const char* s, size_t len) {
    char* token = (char*)malloc(len + 1);
    if (token == NULL)
        return NULL;
    memcpy(token, s, len);
    token[len] = '\0';
    return token;
}

/* store `token` as the next split result; on allocation failure (NULL
   token) free everything collected so far and return 0 */
static int __split_store(char** results, int* cnt, char* token) {
    if (token == NULL) {
        s_free_array_of_strings(results, *cnt);
        *cnt = 0;
        return 0;
    }
    results[(*cnt)++] = token;
    return 1;
}


char** s_split_string_c(const char* s, const char c, int* num) {
    if (s == NULL || num == NULL)
        return NULL;
    *num = 0;  /* also the result on failure */

    int max_size = s_find_cnt(s, c);
    char** results = (char**)calloc(max_size + 1, sizeof(char*));  /* will be cut down for empty lines... */
    if (results == NULL)
        return NULL;

    const char* loc = s;
    int cnt = 0;
    /* '\0' never splits (it would also walk past the end of the string) */
    int len = c == '\0' ? -1 : s_find(loc, c);

    while (len != -1) {
        if (len == 0) {
            len = s_find(++loc, c);
            continue;
        }
        if (!__split_store(results, &cnt, __copy_token(loc, (size_t)len)))
            return NULL;
        loc += len + 1;
        len = s_find(loc, c);
    }
    if (loc[0] != '\0' && !__split_store(results, &cnt, s_duplicate(loc)))
        return NULL;
    *num = cnt;

    /* realloc to 0 bytes may free `results` and return NULL; keep the
       (always non-empty) original allocation instead */
    if (cnt == 0)
        return results;
    char** v = (char**)realloc(results, cnt * sizeof(char*));
    if (v == NULL)
        return results;
    return v;
}


char** s_split_string_str(const char* s, const char* sub, int* num) {
    if (s == NULL || sub == NULL || num == NULL)
        return NULL;
    *num = 0;  /* also the result on failure */

    int max_size = s_find_cnt_str(s, sub);
    char** results = (char**)calloc(max_size + 1, sizeof(char*));  /* will be cut down for empty lines... */
    if (results == NULL)
        return NULL;

    int sub_len = strlen(sub);

    const char* loc = s;
    int cnt = 0;
    /* an empty delimiter never splits (and would never advance `loc`) */
    int len = sub_len == 0 ? -1 : s_find_str(loc, sub);

    while (len != -1) {
        if (len == 0) {
            loc += sub_len;
            len = s_find_str(loc, sub);
            continue;
        }
        if (!__split_store(results, &cnt, __copy_token(loc, (size_t)len)))
            return NULL;
        loc += len + sub_len;
        len = s_find_str(loc, sub);
    }
    if (loc[0] != '\0' && !__split_store(results, &cnt, s_duplicate(loc)))
        return NULL;
    *num = cnt;

    /* realloc to 0 bytes may free `results` and return NULL; keep the
       (always non-empty) original allocation instead */
    if (cnt == 0)
        return results;
    char** v = (char**)realloc(results, cnt * sizeof(char*));
    if (v == NULL)
        return results;
    return v;
}


char** s_split_string_any(const char* s, const char* s2, int* num) {
    if (s == NULL || num == NULL)
        return NULL;
    *num = 0;  /* also the result on failure */

    const char* find;
    if (s2 == NULL)
        find = " \n\r\f\v\t";
    else
        find = s2;

    int max_size = s_find_cnt_any(s, find);
    char** results = (char**)calloc(max_size + 1, sizeof(char*));
    if (results == NULL)
        return NULL;
    const char* loc = s;
    int cnt = 0;
    int len = s_find_any(loc, find);

    while (len != -1) {
        if (len == 0) {
            len = s_find_any(++loc, find);
            continue;
        }
        if (!__split_store(results, &cnt, __copy_token(loc, (size_t)len)))
            return NULL;
        loc += len + 1;
        len = s_find_any(loc, find);
    }
    if (loc[0] != '\0' && !__split_store(results, &cnt, s_duplicate(loc)))
        return NULL;
    *num = cnt;

    /* realloc to 0 bytes may free `results` and return NULL; keep the
       (always non-empty) original allocation instead */
    if (cnt == 0)
        return results;
    char** v = (char**)realloc(results, cnt * sizeof(char*));
    if (v == NULL)
        return results;
    return v;
}


char** s_split_lines(const char* s, int* num) {
    return s_split_string_any(s, "\n\r\f", num);
}


char* s_single_space(char* s) {
    if (s == NULL || s[0] == '\0')
        return s;

    s_trim(s);

    int i = 0, j = 0, found = 0;
    while (s[j] != '\0') {
        int space = isspace((unsigned char)s[j]);
        if (space != 0 && found > 0) {
            ++found;
            ++j;
        } else if (space != 0) {
            ++found;
            s[i++] = ' ';
            ++j;
        } else {
            s[i++] = s[j++];
            found = 0;
        }
    }
    s[i] = '\0';

    return s;
}
