#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "../src/minunit.h"
#include "../src/graph.h"
#include "alloc_fail.h"

/* Allocation-failure tests for graph; built and run by `make test-alloc` */

/* counts, out-edge lists and in-degrees all agree with each other */
static int __graph_consistent(graph_t g) {
    unsigned int i, j, verts = 0, outs = 0, ins = 0;
    vertex_t v;
    edge_t e;
    g_iterate_vertices(g, v, i) {
        ++verts;
        outs += g_vertex_num_edges_out(v);
        ins += g_vertex_num_edges_in(v);
        for (j = 0; j < g_vertex_num_edges_out(v); ++j) {
            e = g_vertex_edge(v, j);
            if (e == NULL || g_edge_src(e) != g_vertex_id(v) || g_edge_get(g, g_edge_id(e)) != e)
                return 1;
            if (g_vertex_get(g, g_edge_dest(e)) == NULL)
                return 1;
        }
    }
    return verts != g_num_vertices(g) || outs != g_num_edges(g) || ins != g_num_edges(g);
}

static int op_init(void* p) {
    (void)p;
    graph_t g = g_init_alt(4);
    if (g == NULL)
        return 0;
    int bad = g_num_vertices(g) != 0 || g_num_edges(g) != 0;
    g_free(g);
    return bad;
}

typedef struct {
    graph_t g;
} graph_ctx;

static void setup_small_graph(void* p) {
    /* capacity 2 so that adding vertices and edges exercises every growth path */
    ((graph_ctx*)p)->g = g_init_alt(2);
}

static void teardown_graph(void* p) {
    graph_ctx* c = (graph_ctx*)p;
    if (c->g != NULL)
        g_free_alt(c->g, false);
    c->g = NULL;
}

/* adds that fail return NULL and leave the graph consistent */
static int op_build_graph(void* p) {
    graph_ctx* c = (graph_ctx*)p;
    graph_t g = c->g;
    if (g == NULL)
        return 0;
    unsigned int i, added = 0, edges = 0;
    for (i = 0; i < 6; ++i)
        added += g_vertex_add(g, NULL) != NULL;
    added += g_vertex_add_alt(g, 20, NULL) != NULL;  /* grows the vertex array a lot */
    if (added != g_num_vertices(g) || __graph_consistent(g) != 0)
        return 1;

    /* 20 edges out of vertex 0 (per-vertex edge array starts at 16) and some
       between the others (graph edge array starts at 2) */
    for (i = 0; i < 20; ++i)
        edges += g_edge_add(g, 0, 1 + (i % 5), NULL) != NULL;
    for (i = 1; i < 6; ++i)
        edges += g_edge_add(g, i, 20, NULL) != NULL;
    if (edges != g_num_edges(g) || __graph_consistent(g) != 0)
        return 1;
    return 0;
}

static void setup_built_graph(void* p) {
    graph_ctx* c = (graph_ctx*)p;
    c->g = g_init_alt(2);
    if (c->g == NULL)
        return;
    unsigned int i;
    for (i = 0; i < 8; ++i)
        g_vertex_add(c->g, NULL);
    for (i = 0; i < 7; ++i)
        g_edge_add(c->g, i, i + 1, NULL);
    g_edge_add(c->g, 7, 0, NULL);
}

/* traversals return NULL, or a valid ordering that starts at the start vertex */
static int op_traverse(void* p) {
    graph_ctx* c = (graph_ctx*)p;
    if (c->g == NULL)
        return 0;
    int bad = 0, pass;
    for (pass = 0; pass < 2; ++pass) {
        unsigned int size = 99;
        unsigned int* res = pass == 0 ? g_breadth_first_traverse(c->g, g_vertex_get(c->g, 0), &size)
                                      : g_depth_first_traverse(c->g, g_vertex_get(c->g, 0), &size);
        if (res == NULL) {
            bad |= size != 0;
            continue;
        }
        bad |= size != 8 || res[0] != 0;
        free(res);
    }
    return bad;
}

/* removing a vertex doesn't allocate, but must still work after failed adds */
static int op_build_then_remove(void* p) {
    graph_ctx* c = (graph_ctx*)p;
    if (op_build_graph(p) != 0)
        return 1;
    if (c->g == NULL)
        return 0;
    vertex_t v = g_vertex_remove_alt(c->g, 0, false);
    if (v != NULL)
        g_vertex_free_alt(v, false);
    return __graph_consistent(c->g);
}


MU_TEST(test_init) {
    mu_assert_alloc_sweep(NULL, op_init, NULL, NULL);
}

MU_TEST(test_build) {
    graph_ctx c = {NULL};
    mu_assert_alloc_sweep(setup_small_graph, op_build_graph, teardown_graph, &c);
}

MU_TEST(test_traverse) {
    graph_ctx c = {NULL};
    mu_assert_alloc_sweep(setup_built_graph, op_traverse, teardown_graph, &c);
}

MU_TEST(test_build_then_remove) {
    graph_ctx c = {NULL};
    mu_assert_alloc_sweep(setup_small_graph, op_build_then_remove, teardown_graph, &c);
}


MU_TEST_SUITE(test_suite) {
    MU_RUN_TEST(test_init);
    MU_RUN_TEST(test_build);
    MU_RUN_TEST(test_traverse);
    MU_RUN_TEST(test_build_then_remove);
}

int main(void) {
    printf("\nRunning graph allocation-failure tests...\n");
    MU_RUN_SUITE(test_suite);
    MU_REPORT();
    printf("Number failed tests: %d\n", minunit_fail);
    return minunit_fail;
}
