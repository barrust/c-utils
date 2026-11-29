/*******************************************************************************
***  Author: Tyler Barrus
***  email:  barrust@gmail.com
***  License: MIT 2019
*******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "llist.h"


typedef struct __linked_list {
    ll_node* head;
    ll_node* tail;  /* last node, so appending doesn't walk the list */
    size_t elms;
} linked_list;


llist_t ll_init(void) {
    llist_t l = (llist_t)calloc(1, sizeof(linked_list));
    if (l == NULL)
        return NULL;
    l->head = NULL;
    l->tail = NULL;
    l->elms = 0;
    return l;
}

void ll_free(llist_t l) {
    ll_free_alt(l, false);
}

void ll_free_alt(llist_t l, bool free_data) {
    if (l == NULL)
        return;
    ll_node* n = l->head;
    while (n != NULL) {
        if (free_data == true)
            free(n->data);
        n->data = NULL;
        ll_node* t = n->next;
        free(n);
        n = t;
    }

    l->head = NULL;
    l->tail = NULL;
    l->elms = 0;
    free(l);
}

size_t ll_num_elements(llist_t l) {
    return l->elms;
}

ll_node* ll_first_node(llist_t l) {
    if (l->elms == 0)
        return NULL;
    return l->head;
}

int ll_append(llist_t l, void* data) {
    return ll_insert(l, data, l->elms + 1);
}

int ll_insert(llist_t l, void* data, size_t idx) {
    ll_node* t = (ll_node*)calloc(1, sizeof(ll_node));
    if (t == NULL)
        return LL_FAILURE;

    t->data = data;
    t->next = NULL;

    if (l->elms == 0 || idx == 0) {
        t->next = l->head;
        l->head = t;
        if (l->tail == NULL)
            l->tail = t;
    } else if (idx >= l->elms) {  /* append: no need to walk the list */
        l->tail->next = t;
        l->tail = t;
    } else {
        ll_node* n = l->head;
        size_t i = 0;
        while (n->next != NULL) {
            if (++i == idx)
                break;
            n = n->next;
        }
        t->next = n->next;
        n->next = t;
        if (t->next == NULL)
            l->tail = t;
    }

    ++(l->elms);
    return LL_SUCCESS;
}

void* ll_remove(llist_t l, size_t idx) {
    if (idx >= l->elms)
        return NULL;

    ll_node* ret = l->head;
    if (idx == 0) {
        l->head = ret->next;
        if (l->head == NULL)
            l->tail = NULL;
    } else {
        ll_node* t = NULL;
        size_t i;
        for (i = 0; i < idx; ++i) {
            t = ret;
            ret = ret->next;
        }
        /* update the trailing "next" */
        if (t != NULL)
            t->next = ret->next;
        if (ret == l->tail)
            l->tail = t;
    }

    void* data = ret->data;
    free(ret);
    --(l->elms);
    return data;
}

void ll_remove_alt(llist_t l, size_t idx, bool free_data) {
    void* res = ll_remove(l, idx);
    if (free_data == true)
        free(res);
}
