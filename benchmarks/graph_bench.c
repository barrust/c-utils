#include "bench.h"
#include <stdbool.h>
#include "../src/graph.h"


int main(void) {
    printf("graph\n");
    unsigned int num_verts = 20000, num_edges = 400000;
    unsigned int i;
    graph_t g = g_init();

    BENCH("g_vertex_add", num_verts,
          for (i = 0; i < num_verts; ++i) g_vertex_add(g, NULL));
    BENCH("g_edge_add (random)", num_edges,
          for (i = 0; i < num_edges; ++i) {
              unsigned int src = (unsigned int)(bench_rand() % num_verts);
              unsigned int dest = (unsigned int)(bench_rand() % num_verts);
              g_edge_add(g, src, dest, NULL);
          });

    unsigned int size = 0;
    unsigned int* res;
    BENCH("g_breadth_first_traverse", num_verts,
          res = g_breadth_first_traverse(g, g_vertex_get(g, 0), &size));
    bench_sink += size;
    free(res);
    BENCH("g_depth_first_traverse", num_verts,
          res = g_depth_first_traverse(g, g_vertex_get(g, 0), &size));
    bench_sink += size;
    free(res);

    /* each removal scans every edge slot in the graph: O(E) per vertex */
    unsigned int to_remove = 2000;
    BENCH("g_vertex_remove (scans all edges)", to_remove,
          for (i = 0; i < to_remove; ++i) {
              vertex_t v = g_vertex_remove_alt(g, i, false);
              g_vertex_free_alt(v, false);
          });

    unsigned int remaining_edges = g_num_edges(g);
    BENCH("g_free", remaining_edges, g_free_alt(g, false));
    return 0;
}
