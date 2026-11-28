/*******************************************************************************
***  Author: Tyler Barrus
***  email:  barrust@gmail.com
***  License: MIT 2020
*******************************************************************************/
#include <limits.h>
#include <stdlib.h>
#include <string.h>

#include "permutations.h"


typedef struct __permutations {
    unsigned short alphabet_len;
    size_t input_len;
    unsigned short* cur_perm;
    char* cur_perm_str;
    char* alphabet;
} __permutations;


/* private functions */
static void __update_current_str(permutations_t p, size_t pos);


permutations_t perm_init(size_t input_len, const char* alphabet) {
    if (alphabet == NULL)
        return NULL;
    size_t alphabet_len = strlen(alphabet);
    if (alphabet_len > USHRT_MAX)
        return NULL;  /* cur_perm stores indices as unsigned short */

    permutations_t p = (permutations_t)calloc(1, sizeof(permutations));
    if (p == NULL)
        return NULL;
    p->alphabet_len = (unsigned short)alphabet_len;
    p->input_len = input_len;
    // setup the alphabet
    p->alphabet = (char*)calloc(alphabet_len + 1, sizeof(char));
    // set up the permutations
    p->cur_perm = (unsigned short*)calloc(input_len + 1, sizeof(unsigned short));
    p->cur_perm_str = (char*)calloc(input_len + 1, sizeof(char));
    if (p->alphabet == NULL || p->cur_perm == NULL || p->cur_perm_str == NULL) {
        perm_free(p);
        return NULL;
    }
    strcpy(p->alphabet, alphabet);
    __update_current_str(p, 0);

    return p;
}

void perm_free(permutations_t p) {
    if (p == NULL)
        return;
    free(p->alphabet);
    free(p->cur_perm);
    free(p->cur_perm_str);

    p->alphabet_len = 0;
    p->input_len = 0;
    p->cur_perm = NULL;
    p->cur_perm_str = NULL;
    p->alphabet = NULL;
    free(p);
}

const unsigned short* perm_current_permutation(permutations_t p) {
    return p->cur_perm;
}

const char* perm_to_string(permutations_t p) {
    return p->cur_perm_str;
}

const char* perm_alphabet(permutations_t p) {
    return p->alphabet;
}

unsigned short perm_alphabet_length(permutations_t p) {
    return p->alphabet_len;
}

size_t perm_input_size(permutations_t p) {
    return p->input_len;
}

void perm_inc(permutations_t p) {
    perm_add(p, 1);
}

void perm_add(permutations_t p, size_t num) {
    if (p->input_len == 0 || p->alphabet_len == 0)
        return;

    size_t i, min_pos = p->input_len;  /* left-most position that changed */
    for (i = 0; i < num; ++i) {
        size_t pos = p->input_len;
        while (pos > 0) {
            --pos;
            if (++p->cur_perm[pos] < p->alphabet_len)
                break;
            p->cur_perm[pos] = 0;  /* carry; wraps to all zeros past the end */
        }
        if (pos < min_pos)
            min_pos = pos;
    }
    __update_current_str(p, min_pos);
}

void perm_dec(permutations_t p) {
    perm_sub(p, 1);
}

void perm_sub(permutations_t p, size_t num) {
    if (p->input_len == 0 || p->alphabet_len == 0)
        return;

    size_t i, min_pos = p->input_len;  /* left-most position that changed */
    for (i = 0; i < num; ++i) {
        /* find the right-most non-zero position; if none, we are at the
           first permutation and do not go any lower */
        size_t pos = p->input_len;
        while (pos > 0 && p->cur_perm[pos - 1] == 0)
            --pos;
        if (pos == 0)
            break;
        --pos;

        --p->cur_perm[pos];
        size_t j;
        for (j = pos + 1; j < p->input_len; ++j)
            p->cur_perm[j] = p->alphabet_len - 1;  /* borrow */

        if (pos < min_pos)
            min_pos = pos;
    }
    __update_current_str(p, min_pos);
}


/*******************************************************************************
*   private functions
*******************************************************************************/
static void __update_current_str(permutations_t p, size_t pos) {
    size_t i;
    for (i = pos; i < p->input_len; ++i) {
        p->cur_perm_str[i] = p->alphabet[p->cur_perm[i]];
    }
}
