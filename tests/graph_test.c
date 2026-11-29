#include <stdlib.h>
#include <stdbool.h>
#if defined (_OPENMP)
    #include <omp.h>
#endif
#include "../src/minunit.h"
#include "../src/graph.h"


graph_t g;

void test_setup(void) {
    g = g_init();
}

void test_teardown(void) {
    g_free(g);
    g = NULL;
}

/* private functions */
static char* __str_duplicate(const char* s);
static void  __add_vertices(graph_t g, int num);
static void  __add_edge(graph_t g, unsigned int src, unsigned int dest, int val);


/*******************************************************************************
*   Test the setup
*******************************************************************************/
MU_TEST(test_default_setup) {
    mu_assert_int_eq(0, g_num_edges(g));
    mu_assert_int_eq(0, g_num_vertices(g));
}


/*******************************************************************************
*   Test adding and removing vertices
*******************************************************************************/
MU_TEST(test_add_vertices) {
    mu_assert_int_eq(0, g_num_vertices(g));
    vertex_t v = g_vertex_add(g, __str_duplicate("this is a test"));
    mu_assert_int_eq(1, g_num_vertices(g));
    mu_assert_int_eq(0, g_vertex_id(v));
    mu_assert_string_eq("this is a test", (char*)g_vertex_metadata(v));

    g_vertex_add(g, __str_duplicate("d3-football"));
    g_vertex_add(g, __str_duplicate("college hoops"));
    mu_assert_int_eq(3, g_num_vertices(g));

    v = g_vertex_get(g, 1);
    mu_assert_int_eq(1, g_vertex_id(v));
    mu_assert_string_eq("d3-football", (char*)g_vertex_metadata(v));
}

MU_TEST(test_add_verticies_idx_error) {
    vertex_t v = g_vertex_add(g, __str_duplicate("we are here..."));
    v = g_vertex_add_alt(g, 0, NULL); // this should be an error!
    mu_assert_null(v);
}

MU_TEST(test_add_vertex_large_idx) {
    vertex_t v = g_vertex_add_alt(g, 4097, __str_duplicate("we are here..."));
    mu_assert_int_eq(1, g_num_vertices(g));
    mu_assert_int_eq(4097, g_vertex_id(v));

    vertex_t q = g_vertex_get(g, 4097);
    mu_assert_int_eq(4097, g_vertex_id(q));
}

MU_TEST(test_remove_vertices) {
    mu_assert_int_eq(0, g_num_vertices(g));
    g_vertex_add(g, __str_duplicate("this is a test"));
    g_vertex_add(g, __str_duplicate("d3-football"));
    g_vertex_add(g, __str_duplicate("college hoops"));

    mu_assert_int_eq(3, g_num_vertices(g));

    vertex_t v = g_vertex_remove(g, 0);
    mu_assert_int_eq(0, g_vertex_id(v));
    mu_assert_string_eq("this is a test", (char*)g_vertex_metadata(v));
    mu_assert_int_eq(2, g_num_vertices(g));
    g_vertex_free(v);

    v = g_vertex_remove(g, 2);
    mu_assert_int_eq(2, g_vertex_id(v));
    mu_assert_string_eq("college hoops", (char*)g_vertex_metadata(v));
    mu_assert_int_eq(1, g_num_vertices(g));
    g_vertex_free(v);

    /* check that something removed is clean! */
    v = g_vertex_remove(g, 0);
    mu_assert_null(v);
    mu_assert_int_eq(1, g_num_vertices(g));  /* it shouldn't change the num vertices */
}

MU_TEST(test_vertices_growth) {
    __add_vertices(g, 4000); /* add 4000 vertices! */
    unsigned int i;
    for (i = 0; i < 4000; i++) {  /* good for checking order when using openmp; only "check" if would fail */
        vertex_t v = g_vertex_get(g, i);
        if (g_vertex_id(v) != i) {
            mu_assert_int_eq(g_vertex_id(v), i);
        }
    }
    mu_assert_int_eq(4000, g_num_vertices(g));
}

MU_TEST(test_updating_vertex_metadata) {
    __add_vertices(g, 5);
    vertex_t v = g_vertex_get(g, 0);
    int* metadata = (int*)g_vertex_metadata(v);
    mu_assert_int_eq(0, *metadata);
    *metadata = 255;
    g_vertex_metadata_update(v, metadata);
    v = g_vertex_get(g, 0);
    mu_assert_int_eq(255, *(int*)g_vertex_metadata(v));
}

MU_TEST(test_get_vertex_errors) {
    __add_vertices(g, 5);
    mu_assert_null(g_vertex_get(g, 10));
}


/*******************************************************************************
*   Test adding and removing edges
*******************************************************************************/
MU_TEST(test_add_edges) {
    __add_vertices(g, 15);
    mu_assert_int_eq(15, g_num_vertices(g));

    g_edge_add(g, 0, 1, __str_duplicate("1"));
    g_edge_add(g, 0, 2, __str_duplicate("2"));
    g_edge_add(g, 0, 3, __str_duplicate("3"));
    g_edge_add(g, 0, 4, __str_duplicate("4"));
    g_edge_add(g, 0, 5, __str_duplicate("5"));
    g_edge_add(g, 0, 6, __str_duplicate("6"));
    mu_assert_int_eq(6, g_num_edges(g));

    edge_t e = g_edge_get(g, 5);
    mu_assert_int_eq(0, g_edge_src(e));
    mu_assert_int_eq(6, g_edge_dest(e));
    mu_assert_string_eq("6", (char*)g_edge_metadata(e));
}

MU_TEST(test_remove_edges) {
    __add_vertices(g, 15);
    mu_assert_int_eq(15, g_num_vertices(g));

    g_edge_add(g, 0, 1, __str_duplicate("1"));
    g_edge_add(g, 0, 2, __str_duplicate("2"));
    g_edge_add(g, 0, 3, __str_duplicate("3"));
    g_edge_add(g, 0, 4, __str_duplicate("4"));
    g_edge_add(g, 0, 5, __str_duplicate("5"));
    g_edge_add(g, 0, 6, __str_duplicate("6"));

    mu_assert_int_eq(6, g_num_edges(g));
    edge_t e = g_edge_remove(g, 0);
    mu_assert_int_eq(0, g_edge_id(e));
    mu_assert_int_eq(0, g_edge_src(e));
    mu_assert_int_eq(1, g_edge_dest(e));
    mu_assert_int_eq(5, g_num_edges(g));
    g_edge_free(e);
}

MU_TEST(test_remove_edges_src) {
    /*  this tests removing a vertex and ensuring that all the edges it was
        attached to are also removed */
    __add_vertices(g, 15);
    mu_assert_int_eq(15, g_num_vertices(g));

    g_edge_add(g, 0, 1, __str_duplicate("0-1"));
    g_edge_add(g, 0, 2, __str_duplicate("0-2"));
    g_edge_add(g, 0, 3, __str_duplicate("0-3"));
    g_edge_add(g, 0, 4, __str_duplicate("0-4"));
    g_edge_add(g, 0, 5, __str_duplicate("0-5"));
    g_edge_add(g, 0, 6, __str_duplicate("0-6"));
    g_edge_add(g, 14, 0, __str_duplicate("15-0"));

    /* not attached edges */
    g_edge_add(g, 1, 10, __str_duplicate("1-10"));

    mu_assert_int_eq(8, g_num_edges(g));
    vertex_t v = g_vertex_get(g, 0);

    mu_assert_int_eq(6, g_vertex_num_edges_out(v));
    mu_assert_int_eq(1, g_vertex_num_edges_in(v));

    v = g_vertex_remove(g, 0);
    mu_assert_int_eq(14, g_num_vertices(g));
    mu_assert_int_eq(1, g_num_edges(g));
    g_vertex_free(v);
}

MU_TEST(test_edges_growth) {
    __add_vertices(g, 4000); /* add 4000 vertices! */
    mu_assert_int_eq(4000, g_num_vertices(g));
    unsigned int i;
    for (i = 0; i < 4000; i++) {
        vertex_t v = g_vertex_get(g, i);
        if (v == NULL)
            printf("Vertex id=%d == NULL\n", i);
        // else
        //     mu_assert_int_eq(i, g_vertex_id(v));
    }
    for (i = 1; i < g_num_vertices(g); i++) {
        edge_t e = g_edge_add(g, i - 1, i, NULL);
        if (e == NULL) {
            printf("e was NULL: %d\n", i);
        }
    }
    mu_assert_int_eq(3999, g_num_edges(g));
}

MU_TEST(test_updating_edge_metadata) {
    __add_vertices(g, 15);
    g_edge_add(g, 0, 1, __str_duplicate("0-1"));
    g_edge_add(g, 0, 2, __str_duplicate("0-2"));
    g_edge_add(g, 0, 3, __str_duplicate("0-3"));

    edge_t e = g_edge_get(g, 0);
    char* metadata = (char*)g_edge_metadata(e);
    mu_assert_string_eq("0-1", metadata);
    metadata[0] = '-';
    g_edge_metadata_update(e, metadata);

    char* val = (char*)g_edge_metadata(e);
    mu_assert_string_eq("--1", val);
}

MU_TEST(test_edge_add_error) {
    __add_vertices(g, 5);
    edge_t e = g_edge_add(g, 0, 5, NULL); /* this should return NULL since dest is too large*/
    mu_assert_null(e);
    e = g_edge_add(g, 6, 0, NULL);
    mu_assert_null(e);

    /* now remove a vertex and try to add an edge to it */
    vertex_t v = g_vertex_remove(g, 0);
    g_vertex_free(v);
    e = g_edge_add(g, 0, 1, NULL);
    mu_assert_null(e);
    e = g_edge_add(g, 1, 0, NULL);
    mu_assert_null(e);
}

MU_TEST(test_edge_remove_error) {
    __add_vertices(g, 5);
    g_edge_add(g, 0, 4, NULL);
    g_edge_add(g, 1, 4, NULL);
    g_edge_add(g, 2, 4, NULL);
    g_edge_add(g, 3, 4, NULL);

    edge_t e = g_edge_remove(g, 5);
    mu_assert_null(e);

    e = g_edge_remove(g, 3); /* this should be fine */
    g_edge_free(e);
    e = g_edge_remove(g, 3); /* now we should get a NULL back */
    mu_assert_null(e);
}

MU_TEST(test_edge_get_error) {
    __add_vertices(g, 5);
    g_edge_add(g, 0, 4, NULL);
    mu_assert_null(g_edge_get(g, 2));
}


/*******************************************************************************
*   Test iterating over the vertices
*******************************************************************************/
MU_TEST(test_iterate_vertices_all_there) {
    __add_vertices(g, 5);
    unsigned int i;
    vertex_t v;
    g_iterate_vertices(g,v,i) {
        mu_assert_int_eq(i, *(int*)g_vertex_metadata(v));
    }
}

MU_TEST(test_iterate_vertices_some_removed) {
    __add_vertices(g, 5);

    vertex_t t = g_vertex_remove(g, 2);
    g_vertex_free(t);

    unsigned int i;
    vertex_t v;
    g_iterate_vertices(g,v,i) {
        mu_assert_int_eq(i, *(int*)g_vertex_metadata(v));
    }
}

MU_TEST(test_iterate_edges) {
    __add_vertices(g, 5);
    __add_edge(g, 0, 1, 0);
    __add_edge(g, 0, 2, 1);
    __add_edge(g, 0, 3, 2);
    __add_edge(g, 0, 4, 3);

    unsigned int i, j = 0;
    edge_t e;
    vertex_t v = g_vertex_get(g, 0);
    g_iterate_edges(v, e, i) {
        mu_assert_int_eq(i, *(int*)g_edge_metadata(e));
        ++j;
    }
    mu_assert_int_eq(4, j);
}

MU_TEST(test_iterate_edges_large) {
    __add_vertices(g, 5);
    unsigned int i, j = 0;
    for (i = 0; i < 65; i++) { /* add 64 edges to the same vertex */
        __add_edge(g, 0, i % 5, i);
    }


    mu_assert_int_eq(65, g_num_edges(g));

    edge_t e;
    vertex_t v = g_vertex_get(g, 0);
    g_iterate_edges(v, e, i) {
        // mu_assert_int_eq(i, *(int*)g_edge_metadata(e));
        ++j;
    }
    mu_assert_int_eq(65, j);
}

MU_TEST(test_iterate_edges_some_removed) {
    __add_vertices(g, 5);
    __add_edge(g, 0, 1, 0);
    __add_edge(g, 0, 2, 1);
    __add_edge(g, 0, 3, 2);
    __add_edge(g, 0, 4, 3);

    edge_t t = g_edge_remove(g, 1);
    g_edge_free(t);
    t = g_edge_remove(g, 2);
    g_edge_free(t);
    unsigned int i, j = 0;
    edge_t e;
    vertex_t v = g_vertex_get(g, 0);
    /* wierd test, but should be true since we should have vals 0 and 3 left */
    g_iterate_edges(v, e, i) {
        mu_assert_int_eq(i * 3, *(int*)g_edge_metadata(e));
        ++j;
    }
    mu_assert_int_eq(2, j);
}

MU_TEST(test_iterate_edges_some_removed_add_back) {
    __add_vertices(g, 5);
    __add_edge(g, 0, 1, 0);
    __add_edge(g, 0, 2, 1);
    __add_edge(g, 0, 3, 2);
    __add_edge(g, 0, 4, 3);

    edge_t t = g_edge_remove(g, 1);
    g_edge_free(t);
    t = g_edge_remove(g, 2);
    g_edge_free(t);

    __add_edge(g, 0, 4, 6); /* this function just turns the last int into a pointer for metadata */
    unsigned int i, j = 0;
    edge_t e;
    vertex_t v = g_vertex_get(g, 0);
    /* wierd test, but should be true since we should have vals 0, 3, and 6 left */
    g_iterate_edges(v, e, i) {
        mu_assert_int_eq(i * 3, *(int*)g_edge_metadata(e));
        ++j;
    }
    mu_assert_int_eq(3, j);
}

MU_TEST(test_g_vertex_edge_error) {
    __add_vertices(g, 5);
    __add_edge(g, 0, 1, 0);
    vertex_t v = g_vertex_get(g, 0);
    mu_assert_null(g_vertex_edge(v, 1));
    mu_assert_null(g_vertex_edge(v, 17));
}

/*******************************************************************************
*   Test iterating with breadth and depth
*******************************************************************************/
MU_TEST(test_g_breadth_first_traverse) {
    __add_vertices(g, 15);
    __add_edge(g, 0, 1, 0);
    __add_edge(g, 0, 3, 0);
    __add_edge(g, 0, 2, 0);
    __add_edge(g, 1, 4, 0);
    __add_edge(g, 1, 5, 0);
    __add_edge(g, 2, 9, 0);
    __add_edge(g, 3, 10, 0);
    __add_edge(g, 10, 6, 0);
    __add_edge(g, 4, 8, 0);
    __add_edge(g, 4, 12, 0);
    __add_edge(g, 6, 14, 0);
    __add_edge(g, 9, 13, 0);
    __add_edge(g, 9, 1, 0);

    int answers[] = {0, 1, 3, 2, 4, 5, 10, 9, 8, 12, 6, 13, 14};
    unsigned int len, i;
    unsigned int* res = g_breadth_first_traverse(g, g_vertex_get(g, 0), &len);

    mu_assert_int_eq(13, len);
    for (i = 0; i < len; i++) {
        mu_assert_int_eq(answers[i], res[i]);
    }
    free(res);
}


MU_TEST(test_g_depth_first_traverse) {
    __add_vertices(g, 15);
    __add_edge(g, 0, 1, 0);
    __add_edge(g, 0, 3, 0);
    __add_edge(g, 0, 2, 0);
    __add_edge(g, 1, 4, 0);
    __add_edge(g, 1, 5, 0);
    __add_edge(g, 2, 9, 0);
    __add_edge(g, 3, 10, 0);
    __add_edge(g, 10, 6, 0);
    __add_edge(g, 4, 8, 0);
    __add_edge(g, 4, 12, 0);
    __add_edge(g, 6, 14, 0);
    __add_edge(g, 9, 13, 0);
    __add_edge(g, 9, 1, 0);

    int answers[] = {0, 1, 4, 8, 12, 5, 3, 10, 6, 14, 2, 9, 13};
    unsigned int len, i;
    unsigned int* res = g_depth_first_traverse(g, g_vertex_get(g, 0), &len);
    mu_assert_int_eq(13, len);
    for (i = 0; i < len; i++) {
        mu_assert_int_eq(answers[i], res[i]);
    }
    free(res);
}

/*******************************************************************************
*   Test boundaries and growth
*******************************************************************************/
MU_TEST(test_get_past_end_at_capacity) {
    graph_t q = g_init_alt(4);
    int i;
    for (i = 0; i < 4; i++)
        g_vertex_add(q, NULL);
    for (i = 0; i < 4; i++)
        g_edge_add(q, 0, 1, NULL);
    mu_assert_int_eq(4, g_vertices_inserted(q));
    mu_assert_null(g_vertex_get(q, 4));
    mu_assert_null(g_vertex_get(q, 5000));
    mu_assert_null(g_edge_get(q, 4));
    mu_assert_null(g_edge_add(q, 0, 4, NULL));
    mu_assert_null(g_edge_remove(q, 4));
    mu_assert_null(g_vertex_remove(q, 4));
    g_free(q);
}

MU_TEST(test_add_alt_at_double_capacity) {
    graph_t q = g_init_alt(4);
    vertex_t v = g_vertex_add_alt(q, 8, NULL);
    mu_assert_not_null(v);
    mu_assert_int_eq(8, g_vertex_id(g_vertex_get(q, 8)));
    mu_assert_int_eq(9, g_vertices_inserted(q));
    g_free(q);
}

MU_TEST(test_add_alt_zero_then_add) {
    vertex_t v = g_vertex_add_alt(g, 0, NULL);
    mu_assert_not_null(v);
    mu_assert_int_eq(1, g_vertices_inserted(g));
    v = g_vertex_add(g, NULL);
    mu_assert_not_null(v);
    mu_assert_int_eq(1, g_vertex_id(v));
    mu_assert_int_eq(2, g_num_vertices(g));
}

MU_TEST(test_remove_vertex_with_full_edge_array) {
    graph_t q = g_init_alt(4);
    g_vertex_add(q, NULL);
    g_vertex_add(q, NULL);
    int i;
    for (i = 0; i < 4; i++)
        g_edge_add(q, 0, 1, NULL);
    mu_assert_int_eq(4, g_num_edges(q));
    vertex_t v = g_vertex_remove(q, 0);
    mu_assert_not_null(v);
    mu_assert_int_eq(0, g_num_edges(q));
    mu_assert_int_eq(0, g_vertex_num_edges_in(g_vertex_get(q, 1)));
    g_vertex_free(v);
    g_free(q);
}

MU_TEST(test_init_zero_size) {
    graph_t q = g_init_alt(0);
    mu_assert_not_null(q);
    mu_assert_not_null(g_vertex_add(q, NULL));
    mu_assert_not_null(g_vertex_add(q, NULL));
    mu_assert_not_null(g_vertex_add_alt(q, 5, NULL));
    mu_assert_not_null(g_edge_add(q, 0, 1, NULL));
    mu_assert_not_null(g_edge_add(q, 1, 5, NULL));
    mu_assert_int_eq(3, g_num_vertices(q));
    mu_assert_int_eq(2, g_num_edges(q));
    g_free(q);
}

MU_TEST(test_many_out_edges) {
    __add_vertices(g, 2);
    unsigned int i;
    for (i = 0; i < 40; i++)
        mu_assert_not_null(g_edge_add(g, 0, 1, NULL));
    vertex_t v = g_vertex_get(g, 0);
    mu_assert_int_eq(40, g_vertex_num_edges_out(v));
    for (i = 0; i < 40; i++)
        mu_assert_not_null(g_vertex_edge(v, i));
    mu_assert_int_eq(40, g_vertex_num_edges_in(g_vertex_get(g, 1)));
}

MU_TEST(test_free_null) {
    g_free(NULL);  /* like free(NULL), a no-op */
    g_free_alt(NULL, true);
    g_vertex_free(NULL);
    g_vertex_free_alt(NULL, false);
    g_edge_free(NULL);
    mu_check(1);
}

/*******************************************************************************
*   Test concurrent modification (only parallel when built with OpenMP)
*******************************************************************************/
/* counts, out-edge lists and in-degrees all agree with each other */
static int __graph_consistent(graph_t q) {
    unsigned int i, j, verts = 0, outs = 0, ins = 0;
    vertex_t v;
    g_iterate_vertices(q, v, i) {
        ++verts;
        outs += g_vertex_num_edges_out(v);
        ins += g_vertex_num_edges_in(v);
        for (j = 0; j < g_vertex_num_edges_out(v); ++j) {
            edge_t e = g_vertex_edge(v, j);
            if (e == NULL || g_edge_src(e) != g_vertex_id(v) || g_edge_get(q, g_edge_id(e)) != e)
                return 0;
        }
    }
    return verts == g_num_vertices(q) && outs == g_num_edges(q) && ins == g_num_edges(q);
}

MU_TEST(test_parallel_vertex_adds_with_growth) {
    /* start tiny so the vertex array is reallocated many times while other
       threads are adding */
    graph_t q = g_init_alt(2);
    int i, added = 0;
    /* explicit, sparse ids (mixing these with g_vertex_add in the same loop
       would legitimately collide: g_vertex_add takes the next id after the
       highest one used) */
    #pragma omp parallel for reduction(+:added)
    for (i = 0; i < 1000; i++)
        added += g_vertex_add_alt(q, (unsigned int)i * 3, NULL) != NULL;
    /* then automatic ids, which all come after the highest explicit one */
    #pragma omp parallel for reduction(+:added)
    for (i = 0; i < 1000; i++)
        added += g_vertex_add(q, NULL) != NULL;
    unsigned int verts = g_num_vertices(q);
    int consistent = __graph_consistent(q);
    g_free_alt(q, false);
    mu_assert_int_eq(2000, added);
    mu_assert_int_eq(2000, verts);
    mu_assert_int_eq(1, consistent);
}

MU_TEST(test_parallel_edge_adds_with_growth) {
    /* tiny edge array and many edges per vertex, so both the graph's edge
       array and each vertex's edge array grow while other threads are adding */
    graph_t q = g_init_alt(2);
    int i, added = 0;
    for (i = 0; i < 20; i++)
        g_vertex_add(q, NULL);
    #pragma omp parallel for reduction(+:added)
    for (i = 0; i < 4000; i++)
        added += g_edge_add(q, (unsigned int)(i % 20), (unsigned int)((i * 7) % 20), NULL) != NULL;
    mu_assert_int_eq(4000, added);
    mu_assert_int_eq(4000, g_num_edges(q));
    mu_assert_int_eq(1, __graph_consistent(q));

    /* and remove them again concurrently */
    int removed = 0;
    #pragma omp parallel for reduction(+:removed)
    for (i = 0; i < 4000; i++) {
        edge_t e = g_edge_remove(q, (unsigned int)i);
        removed += e != NULL;
        g_edge_free_alt(e, false);
    }
    mu_assert_int_eq(4000, removed);
    mu_assert_int_eq(0, g_num_edges(q));
    mu_assert_int_eq(1, __graph_consistent(q));
    g_free_alt(q, false);
}

MU_TEST(test_failed_add_does_not_consume_id) {
    /* adding at an id that is already taken fails, and the next g_vertex_add
       still gets the next free id */
    g_vertex_add(g, NULL);                       /* id 0 */
    mu_assert_null(g_vertex_add_alt(g, 0, NULL));
    vertex_t v = g_vertex_add(g, NULL);
    mu_assert_int_eq(1, g_vertex_id(v));
    mu_assert_int_eq(2, g_vertices_inserted(g));
    /* an edge to a missing vertex fails without using an edge id */
    mu_assert_null(g_edge_add(g, 0, 99, NULL));
    edge_t e = g_edge_add(g, 0, 1, NULL);
    mu_assert_int_eq(0, g_edge_id(e));
}

MU_TEST(test_remove_vertex_in_out_and_self_edges) {
    /* removal only walks the vertex's own outgoing and incoming lists now */
    graph_t q = g_init_alt(4);
    unsigned int i;
    for (i = 0; i < 4; i++)
        g_vertex_add(q, NULL);
    g_edge_add(q, 0, 1, NULL);  /* out of 0 */
    g_edge_add(q, 0, 2, NULL);  /* out of 0 */
    g_edge_add(q, 2, 0, NULL);  /* into 0 */
    g_edge_add(q, 3, 0, NULL);  /* into 0 */
    g_edge_add(q, 0, 0, NULL);  /* self-loop: in both of 0's lists */
    g_edge_add(q, 1, 2, NULL);  /* unrelated */
    g_edge_add(q, 3, 1, NULL);  /* unrelated */
    mu_assert_int_eq(7, g_num_edges(q));

    vertex_t v = g_vertex_remove_alt(q, 0, false);
    mu_assert_not_null(v);
    mu_assert_int_eq(2, g_num_edges(q));
    mu_assert_int_eq(1, __graph_consistent(q));
    mu_assert_int_eq(1, g_vertex_num_edges_out(g_vertex_get(q, 1)));  /* 1 -> 2 */
    mu_assert_int_eq(1, g_vertex_num_edges_in(g_vertex_get(q, 1)));   /* 3 -> 1 */
    mu_assert_int_eq(1, g_vertex_num_edges_in(g_vertex_get(q, 2)));   /* 1 -> 2 */
    mu_assert_int_eq(0, g_vertex_num_edges_out(g_vertex_get(q, 2)));
    mu_assert_int_eq(1, g_vertex_num_edges_out(g_vertex_get(q, 3)));  /* 3 -> 1 */
    g_vertex_free_alt(v, false);

    /* removing the rest leaves an empty graph */
    for (i = 1; i < 4; i++)
        g_vertex_free_alt(g_vertex_remove_alt(q, i, false), false);
    mu_assert_int_eq(0, g_num_edges(q));
    mu_assert_int_eq(0, g_num_vertices(q));
    g_free_alt(q, false);
}

/* the previous, recursive depth-first traversal, as a reference */
static void __dfs_reference_visit(graph_t q, unsigned int id, unsigned int* res, char* seen, unsigned int* size) {
    vertex_t v = g_vertex_get(q, id);
    unsigned int i;
    edge_t e;
    g_iterate_edges(v, e, i) {
        unsigned int dest = g_edge_dest(e);
        if (seen[dest])
            continue;
        seen[dest] = 1;
        res[(*size)++] = dest;
        __dfs_reference_visit(q, dest, res, seen, size);
    }
}

MU_TEST(test_depth_first_matches_recursive_order) {
    /* the traversal is iterative now; the visiting order must not change */
    unsigned int sizes[] = {1, 2, 10, 200, 1500};
    unsigned int seed = 12345, k;
    for (k = 0; k < sizeof(sizes) / sizeof(sizes[0]); k++) {
        unsigned int n = sizes[k], i;
        graph_t q = g_init_alt(4);
        for (i = 0; i < n; i++)
            g_vertex_add(q, NULL);
        for (i = 0; i < n * 3; i++) {  /* random edges, incl. self-loops and duplicates */
            seed = seed * 1103515245u + 12345u;
            unsigned int src = (seed >> 8) % n;
            seed = seed * 1103515245u + 12345u;
            g_edge_add(q, src, (seed >> 8) % n, NULL);
        }
        unsigned int start;
        for (start = 0; start < n; start += (n / 4) + 1) {
            unsigned int got_size = 0, want_size = 1;
            unsigned int* got = g_depth_first_traverse(q, g_vertex_get(q, start), &got_size);
            unsigned int* want = (unsigned int*)calloc(n, sizeof(unsigned int));
            char* seen = (char*)calloc(n, 1);
            want[0] = start;
            seen[start] = 1;
            __dfs_reference_visit(q, start, want, seen, &want_size);
            int same = got_size == want_size;
            for (i = 0; same && i < got_size; i++)
                same = got[i] == want[i];
            free(got);
            free(want);
            free(seen);
            mu_assert(same, "depth-first order differs from the recursive version");
        }
        g_free_alt(q, false);
    }
}

MU_TEST(test_depth_first_long_chain) {
    /* the recursive version overflowed the call stack on long paths
       (~100k-150k vertices with an 8 MB stack, sooner under sanitizers) */
    unsigned int n = 200000, i, size = 0;
    graph_t q = g_init_alt(n);
    for (i = 0; i < n; i++)
        g_vertex_add(q, NULL);
    for (i = 0; i + 1 < n; i++)
        g_edge_add(q, i, i + 1, NULL);
    unsigned int* res = g_depth_first_traverse(q, g_vertex_get(q, 0), &size);
    mu_assert_not_null(res);
    mu_assert_int_eq(n, size);
    mu_assert_int_eq(0, res[0]);
    mu_assert_int_eq(n - 1, res[n - 1]);
    free(res);
    g_free_alt(q, false);
}

/*******************************************************************************
*    Test Suite Setup
*******************************************************************************/
MU_TEST_SUITE(test_suite) {
    MU_SUITE_CONFIGURE(&test_setup, &test_teardown);

    MU_RUN_TEST(test_default_setup);

    /* add & remove vertices */
    MU_RUN_TEST(test_add_vertices);
    MU_RUN_TEST(test_add_verticies_idx_error);
    MU_RUN_TEST(test_add_vertex_large_idx);

    /* boundaries / growth */
    MU_RUN_TEST(test_get_past_end_at_capacity);
    MU_RUN_TEST(test_add_alt_at_double_capacity);
    MU_RUN_TEST(test_add_alt_zero_then_add);
    MU_RUN_TEST(test_remove_vertex_with_full_edge_array);
    MU_RUN_TEST(test_init_zero_size);
    MU_RUN_TEST(test_many_out_edges);
    MU_RUN_TEST(test_remove_vertices);
    MU_RUN_TEST(test_vertices_growth);
    MU_RUN_TEST(test_updating_vertex_metadata);
    MU_RUN_TEST(test_get_vertex_errors);

    /* add & remove edges */
    MU_RUN_TEST(test_add_edges);
    MU_RUN_TEST(test_remove_edges);
    MU_RUN_TEST(test_remove_edges_src);
    MU_RUN_TEST(test_edges_growth);
    MU_RUN_TEST(test_edge_add_error);
    MU_RUN_TEST(test_edge_remove_error);
    MU_RUN_TEST(test_edge_get_error);
    MU_RUN_TEST(test_g_vertex_edge_error);

    /* Iteration tests */
    MU_RUN_TEST(test_iterate_vertices_all_there);
    MU_RUN_TEST(test_iterate_vertices_some_removed);
    MU_RUN_TEST(test_iterate_edges);
    MU_RUN_TEST(test_iterate_edges_large);
    MU_RUN_TEST(test_updating_edge_metadata);
    MU_RUN_TEST(test_iterate_edges_some_removed);
    MU_RUN_TEST(test_iterate_edges_some_removed_add_back);

    /* Traversals */
    MU_RUN_TEST(test_g_breadth_first_traverse);
    MU_RUN_TEST(test_g_depth_first_traverse);
    MU_RUN_TEST(test_free_null);

    /* concurrent modification */
    MU_RUN_TEST(test_parallel_vertex_adds_with_growth);
    MU_RUN_TEST(test_parallel_edge_adds_with_growth);
    MU_RUN_TEST(test_failed_add_does_not_consume_id);
    MU_RUN_TEST(test_remove_vertex_in_out_and_self_edges);
    MU_RUN_TEST(test_depth_first_matches_recursive_order);
    MU_RUN_TEST(test_depth_first_long_chain);
}


int main(void) {
    printf("\nRunning graph tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}


/* Private Functions */
static char* __str_duplicate(const char* s) {
    size_t len = strlen(s);
    char* buf = (char*)malloc((len + 1) * sizeof(char));
    if (buf == NULL)
        return NULL;
    strcpy(buf, s);
    buf[len] = '\0';
    return buf;
}

static void  __add_vertices(graph_t g, int num) {
    int i;
    #pragma omp parallel for
    for (i = 0; i < num; i++) {
        int* q = (int*)calloc(1, sizeof(int));
        *q = i;
        g_vertex_add_alt(g, i, q);
    }
}

static void __add_edge(graph_t g, unsigned int src, unsigned int dest, int val) {
    int* q = (int*)calloc(1, sizeof(int));
    *q = val;
    g_edge_add(g, src, dest, q);
}
