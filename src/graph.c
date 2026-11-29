/*******************************************************************************
***  Author: Tyler Barrus
***  email:  barrust@gmail.com
***  License: MIT 2020
*******************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "graph.h"


/*  Thread safety (OpenMP builds): every function that changes a graph holds
    that graph's lock for its whole update. The vertex and edge arrays can be
    moved by realloc while growing, so no thread may read or write them
    outside it. Each graph has its own lock, so different graphs can be
    modified in parallel. The public functions take the lock and call the
    unlocked __* helpers below, which may call each other (the lock is not
    re-entrant). */
#if defined (_OPENMP)
    #include <omp.h>
    #define GRAPH_LOCK(g)       omp_set_lock(&(g)->lock)
    #define GRAPH_UNLOCK(g)     omp_unset_lock(&(g)->lock)
#else
    #define GRAPH_LOCK(g)
    #define GRAPH_UNLOCK(g)
#endif

typedef struct __graph {
    unsigned int num_verts;
    unsigned int num_edges;
    unsigned int _max_verts;
    unsigned int _max_edges;
    unsigned int _prev_vert_id;
    unsigned int _prev_edge_id;
    vertex_t* verts;
    edge_t* edges;
#if defined (_OPENMP)
    omp_lock_t lock;    /* guards everything above; see the top of the file */
#endif
} Graph;

typedef struct __vertex_node {
    unsigned int id;
    unsigned int num_edges_in;
    unsigned int num_edges_out;
    unsigned int _max_edges;
    unsigned int _max_in_edges;
    void* metadata;  /* use this to hold name, other wanted information, etc */
    edge_t* edges;      /* outgoing edges */
    edge_t* in_edges;   /* incoming edges (allocated on first use), so removing
                           a vertex doesn't have to scan every edge */
} Vertex;

typedef struct __edge_node{
    unsigned int id;
    unsigned int src;
    unsigned int dest;
    void* metadata;
} Edge;

/* private functions */
static bool __graph_vertices_grow(graph_t g, unsigned int id);
static bool __graph_edges_grow(graph_t g, unsigned int id);
static bool __edge_list_grow(edge_t** list, unsigned int* max, unsigned int needed);
static void __edge_list_remove(edge_t* list, unsigned int num, edge_t e);
static vertex_t __vertex_add(graph_t g, unsigned int id, void* metadata);
static vertex_t __vertex_remove(graph_t g, unsigned int id, bool free_edge_metadata);
static edge_t   __edge_add(graph_t g, unsigned int src, unsigned int dest, void* metadata);
static edge_t   __edge_remove(graph_t g, unsigned int id);

/*******************************************************************************
*   Graph Properties / Functions
*******************************************************************************/
graph_t g_init(void) {
    return g_init_alt(1024);
}

graph_t g_init_alt(unsigned int size) {
    graph_t g = (graph_t)calloc(1, sizeof(Graph));
    if (g == NULL)
        return NULL;

    g->num_edges = 0;
    g->num_verts = 0;
    g->_prev_vert_id = 0;
    g->_prev_edge_id = 0;
    g->_max_verts = size;
    g->_max_edges = size;

    g->verts = (vertex_t*)calloc(g->_max_verts, sizeof(vertex_t));
    g->edges = (edge_t*)calloc(g->_max_edges, sizeof(edge_t));
    if ((g->verts == NULL || g->edges == NULL) && size > 0) {
        free(g->verts);
        free(g->edges);
        free(g);
        return NULL;
    }

    unsigned int i;
    for (i = 0; i < g->_max_edges; ++i) {
        g->verts[i] = NULL;
        g->edges[i] = NULL;
    }
#if defined (_OPENMP)
    omp_init_lock(&g->lock);
#endif

    return g;
}

void g_free(graph_t g) {
    g_free_alt(g, true);
}

void g_free_alt(graph_t g, bool free_metadata) {
    if (g == NULL)
        return;
    unsigned int i;
    for (i = 0; i < g->_max_edges; ++i) {
        edge_t e = g->edges[i];
        if (e == NULL)
            continue;
        g_edge_free_alt(e, free_metadata);
    }
    free(g->edges);

    for (i = 0; i < g->_max_verts; ++i) {
        vertex_t v = g->verts[i];
        if (v == NULL)
            continue;
        g_vertex_free_alt(v, free_metadata);
    }
    free(g->verts);

    g->num_verts = 0;
    g->num_edges = 0;
    g->_max_verts = 0;
    g->_max_edges = 0;
    g->_prev_vert_id = 0;
    g->_prev_edge_id = 0;
    g->verts = NULL;
    g->edges = NULL;
#if defined (_OPENMP)
    omp_destroy_lock(&g->lock);
#endif

    free(g);
}

unsigned int g_num_vertices(graph_t g) {
    return g->num_verts;
}

unsigned int g_num_edges(graph_t g) {
    return g->num_edges;
}

unsigned int g_vertices_inserted(graph_t g) {
    return g->_prev_vert_id;
}

vertex_t g_vertex_get(graph_t g, unsigned int id) {
    if (id >= g->_prev_vert_id || id >= g->_max_verts)
        return NULL;
    return g->verts[id];
}

edge_t g_edge_get(graph_t g, unsigned int id) {
    if (id >= g->_prev_edge_id || id >= g->_max_edges)
        return NULL;
    return g->edges[id];
}

vertex_t g_vertex_add(graph_t g, void* metadata) {
    vertex_t v;
    GRAPH_LOCK(g);
    v = __vertex_add(g, g->_prev_vert_id, metadata);
    GRAPH_UNLOCK(g);
    return v;
}

vertex_t g_vertex_add_alt(graph_t g, unsigned int id, void* metadata) {
    vertex_t v;
    GRAPH_LOCK(g);
    v = __vertex_add(g, id, metadata);
    GRAPH_UNLOCK(g);
    return v;
}

vertex_t g_vertex_remove(graph_t g, unsigned int id) {
    return g_vertex_remove_alt(g, id, true);
}

vertex_t g_vertex_remove_alt(graph_t g, unsigned int id, bool free_edge_metadata) {
    vertex_t v;
    GRAPH_LOCK(g);
    v = __vertex_remove(g, id, free_edge_metadata);
    GRAPH_UNLOCK(g);
    return v;
}

edge_t g_edge_add(graph_t g, unsigned int src, unsigned int dest, void* metadata) {
    edge_t e;
    GRAPH_LOCK(g);
    e = __edge_add(g, src, dest, metadata);
    GRAPH_UNLOCK(g);
    return e;
}

edge_t g_edge_remove(graph_t g, unsigned int id) {
    edge_t e;
    GRAPH_LOCK(g);
    e = __edge_remove(g, id);
    GRAPH_UNLOCK(g);
    return e;
}


/*******************************************************************************
*   Vertex Properties / Functions
*******************************************************************************/
unsigned int g_vertex_id(vertex_t v) {
    return v->id;
}

unsigned int g_vertex_num_edges_in(vertex_t v) {
    return v->num_edges_in;
}

unsigned int g_vertex_num_edges_out(vertex_t v) {
    return v->num_edges_out;
}

void* g_vertex_metadata(vertex_t v) {
    return v->metadata;
}

void g_vertex_metadata_update(vertex_t v, void* metadata) {
    v->metadata = metadata;
}

edge_t g_vertex_edge(vertex_t v, unsigned int idx) {
    if (idx >= v->_max_edges)
        return NULL;
    return v->edges[idx];
}

void g_vertex_free(vertex_t v) {
    g_vertex_free_alt(v, true);
}

void g_vertex_free_alt(vertex_t v, bool free_metadata) {
    if (v == NULL)
        return;
    v->id = 0;
    v->num_edges_in = 0;
    v->num_edges_out = 0;
    v->_max_edges = 0;
    v->_max_in_edges = 0;
    free(v->edges);
    free(v->in_edges);
    if (free_metadata == true)
        free(v->metadata);

    v->metadata = NULL;
    v->edges = NULL;
    v->in_edges = NULL;
    free(v);
}

/*******************************************************************************
*   Edge Properties / Functions
*******************************************************************************/

unsigned int g_edge_id(edge_t e) {
    return e->id;
}

unsigned int g_edge_src(edge_t e) {
    return e->src;
}

unsigned int g_edge_dest(edge_t e) {
    return e->dest;
}

void* g_edge_metadata(edge_t e) {
    return e->metadata;
}

void g_edge_metadata_update(edge_t e, void* metadata) {
    e->metadata = metadata;
}

void g_edge_free(edge_t e) {
    g_edge_free_alt(e, true);
}

void g_edge_free_alt(edge_t e, bool free_metadata) {
    if (e == NULL)
        return;
    e->id = 0;
    e->src = 0;
    e->dest = 0;
    if (free_metadata == true)
        free(e->metadata);
    e->metadata = NULL;
    free(e);
}


/*******************************************************************************
*   traversals
*******************************************************************************/
#define SET_BIT(A,k)        (A[((k) / 8)] |=  (1 << ((k) % 8)))
#define CHECK_BIT(A, k)     (A[((k) / 8)] &   (1 << ((k) % 8)))
#define CEILING(n,d)  ((n / d) + (n % d > 0))
unsigned int* g_breadth_first_traverse(graph_t g, vertex_t v, unsigned int* size) {
    *size = 0;
    unsigned int* ret = (unsigned int*)calloc(g_num_vertices(g), sizeof(unsigned int));
    /* we will use a bitarray to track which vertices have been visited */
    char* bitarray = (char*)calloc(CEILING(g_vertices_inserted(g), 8), sizeof(char));
    if (ret == NULL || bitarray == NULL) {
        free(ret);
        free(bitarray);
        return NULL;
    }
    unsigned int id = g_vertex_id(v);
    SET_BIT(bitarray, id);

    int cur_pos = 0, pos = 0;
    ret[pos++] = id;

    edge_t e;
    unsigned int i;
    while (cur_pos != pos) {  /* this signifies that we have hit the end */
        vertex_t ver = g_vertex_get(g, ret[cur_pos]);
        g_iterate_edges(ver, e, i) {
            id = g_edge_dest(e);
            if (CHECK_BIT(bitarray, id) != 0)
                continue;  /* already visited */
            SET_BIT(bitarray, id);
            ret[pos++] = id;
        }
        ++cur_pos;
    }

    free(bitarray);
    *size = pos;
    return ret;
}


/* one level of the depth-first search: a vertex and the next edge to try */
typedef struct {
    unsigned int vertex;
    unsigned int next_edge;
} __dfs_frame;

unsigned int* g_depth_first_traverse(graph_t g, vertex_t v, unsigned int* size) {
    *size = 0;
    unsigned int num_verts = g_num_vertices(g);
    unsigned int* ret = (unsigned int*)calloc(num_verts, sizeof(unsigned int));
    char* bitarray = (char*)calloc(CEILING(g_vertices_inserted(g), 8), sizeof(char));
    /*  an explicit stack instead of recursion, so long paths can't overflow
        the call stack; every frame is a different visited vertex, so it
        never needs more than num_verts entries */
    __dfs_frame* stack = (__dfs_frame*)malloc(num_verts * sizeof(__dfs_frame));
    if (ret == NULL || bitarray == NULL || stack == NULL) {
        free(ret);
        free(bitarray);
        free(stack);
        return NULL;
    }

    unsigned int id = g_vertex_id(v);
    SET_BIT(bitarray, id);
    ret[(*size)++] = id;
    stack[0].vertex = id;
    stack[0].next_edge = 0;
    unsigned int depth = 1;

    /*  same visiting order as the recursive version: take the current
        vertex's next unvisited neighbor and descend into it; when a vertex
        has no edges left, go back up and continue with its parent */
    while (depth > 0) {
        __dfs_frame* frame = &stack[depth - 1];
        vertex_t cur = g_vertex_get(g, frame->vertex);
        bool descended = false;
        while (frame->next_edge < g_vertex_num_edges_out(cur)) {
            edge_t e = g_vertex_edge(cur, frame->next_edge++);
            if (e == NULL)
                continue;
            id = g_edge_dest(e);
            if (CHECK_BIT(bitarray, id) != 0)
                continue;  /* already visited */
            SET_BIT(bitarray, id);
            ret[(*size)++] = id;
            stack[depth].vertex = id;
            stack[depth].next_edge = 0;
            ++depth;
            descended = true;
            break;
        }
        if (!descended)
            --depth;
    }

    free(stack);
    free(bitarray);
    return ret;
}

/* the unlocked implementations; callers hold the graph lock (see top) */
static vertex_t __vertex_add(graph_t g, unsigned int id, void* metadata) {
    /* check if mixed adding by id and add and clobbered the other */
    if (id >= g->_max_verts) {
        if (!__graph_vertices_grow(g, id))
            return NULL;
    } else if (g->verts[id] != NULL) {
        return NULL;
    }

    vertex_t v = (vertex_t)calloc(1, sizeof(Vertex));
    if (v == NULL)
        return NULL;

    v->id = id;
    v->metadata = metadata;
    v->_max_edges = 16;  /* some starting point */
    v->edges = (edge_t*)calloc(v->_max_edges, sizeof(edge_t));
    if (v->edges == NULL) {
        free(v);
        return NULL;
    }
    v->num_edges_out = 0;
    v->num_edges_in = 0;

    /* only consume the id once the vertex is actually added */
    if (id >= g->_prev_vert_id)
        g->_prev_vert_id = id + 1;
    g->verts[id] = v;
    ++g->num_verts;
    return v;
}

static vertex_t __vertex_remove(graph_t g, unsigned int id, bool free_edge_metadata) {
    vertex_t v = g_vertex_get(g, id);
    if (v == NULL)
        return NULL;

    /*  remove every edge out of and into this vertex; __edge_remove takes each
        one off both endpoints' lists, so take the first until they're empty
        (a self-loop is in both lists and is removed once) */
    while (v->num_edges_out > 0)
        g_edge_free_alt(__edge_remove(g, v->edges[0]->id), free_edge_metadata);
    while (v->num_edges_in > 0)
        g_edge_free_alt(__edge_remove(g, v->in_edges[0]->id), free_edge_metadata);

    /* remove the vertex from the graph */
    g->verts[id] = NULL;
    --g->num_verts;
    return v;
}

static edge_t __edge_add(graph_t g, unsigned int src, unsigned int dest, void* metadata) {
    /*  some tests to make sure src and dest are valid;
        need to make sure they are still present too */
    vertex_t v_src = g_vertex_get(g, src);
    vertex_t v_dest = g_vertex_get(g, dest);
    if (v_src == NULL || v_dest == NULL)
        return NULL;

    /* make room first, so a failure leaves the graph unchanged */
    unsigned int id = g->_prev_edge_id;
    if (id >= g->_max_edges && !__graph_edges_grow(g, id))
        return NULL;
    if (!__edge_list_grow(&v_src->edges, &v_src->_max_edges, v_src->num_edges_out + 1))
        return NULL;
    if (!__edge_list_grow(&v_dest->in_edges, &v_dest->_max_in_edges, v_dest->num_edges_in + 1))
        return NULL;

    edge_t e = (edge_t)calloc(1, sizeof(Edge));
    if (e == NULL)
        return NULL;
    e->id = id;
    e->src = src;
    e->dest = dest;
    e->metadata = metadata;

    /* only consume the id once the edge is actually added */
    g->_prev_edge_id = id + 1;
    g->edges[id] = e;
    v_src->edges[v_src->num_edges_out++] = e;
    v_dest->in_edges[v_dest->num_edges_in++] = e;
    ++g->num_edges;
    return e;
}

static edge_t __edge_remove(graph_t g, unsigned int id) {
    edge_t e = g_edge_get(g, id);
    if (e == NULL)
        return NULL;
    g->edges[id] = NULL;
    --g->num_edges;

    /* take it off the source's outgoing and the destination's incoming lists */
    vertex_t v_src = g->verts[e->src];
    vertex_t v_dest = g->verts[e->dest];
    __edge_list_remove(v_src->edges, v_src->num_edges_out--, e);
    __edge_list_remove(v_dest->in_edges, v_dest->num_edges_in--, e);
    return e;
}

static bool __graph_vertices_grow(graph_t g, unsigned int id) {
    if (id < g->_max_verts)
        return true;

    /*  need to expand the verts!
        NOTE: ensure that we are growing enough to capture idx and
        not just double... */
    unsigned int new_num_verts = g->_max_verts == 0 ? 1 : g->_max_verts * 2;
    while (new_num_verts <= id) {
        new_num_verts *= 2;
    }

    vertex_t* tmp = (vertex_t*)realloc(g->verts, new_num_verts * sizeof(vertex_t));
    if (tmp == NULL)
        return false;
    g->verts = tmp;

    /* ensure everything in the new memory space is NULL if not used */
    unsigned int i;
    for (i = g->_max_verts; i < new_num_verts; ++i) {
        g->verts[i] = NULL;
    }
    g->_max_verts = new_num_verts;
    return true;
}

static bool __graph_edges_grow(graph_t g, unsigned int id) {
    if (id < g->_max_edges)
        return true;

    /* need to expand the edges! */
    unsigned int new_num_edges = g->_max_edges == 0 ? 1 : g->_max_edges * 2; /* double */
    while (new_num_edges <= id) {
        new_num_edges *= 2;
    }

    edge_t* tmp = (edge_t*)realloc(g->edges, new_num_edges * sizeof(edge_t));
    if (tmp == NULL)
        return false;
    g->edges = tmp;

    /* ensure everything in the new memory space is NULL if not used */
    unsigned int i;
    for (i = g->_max_edges; i < new_num_edges; ++i) {
        g->edges[i] = NULL;
    }
    g->_max_edges = new_num_edges;
    return true;
}

/* make room for at least `needed` entries in an edge list (doubling) */
static bool __edge_list_grow(edge_t** list, unsigned int* max, unsigned int needed) {
    if (needed <= *max)
        return true;

    unsigned int new_max = *max == 0 ? 16 : *max * 2;  /* 16: some starting point */
    while (new_max < needed)
        new_max *= 2;

    edge_t* tmp = (edge_t*)realloc(*list, new_max * sizeof(edge_t));
    if (tmp == NULL)
        return false;
    unsigned int i;
    for (i = *max; i < new_max; ++i)
        tmp[i] = NULL;
    *max = new_max;
    *list = tmp;
    return true;
}

/*  remove `e` from the first `num` entries of `list`, moving the last entry
    into its place (order isn't kept) */
static void __edge_list_remove(edge_t* list, unsigned int num, edge_t e) {
    unsigned int i;
    for (i = 0; i < num; ++i) {
        if (list[i] == e) {
            list[i] = list[num - 1];
            list[num - 1] = NULL;
            return;
        }
    }
}
