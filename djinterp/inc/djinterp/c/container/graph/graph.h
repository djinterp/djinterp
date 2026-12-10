/*******************************************************************************
* djinterp [c][container]                                                graph.h
*
*   A `dj_graph` is a general graph: vertices joined by edges, each vertex and
* each edge carrying a payload of a size fixed when the graph is made (none at
* all where the size is 0). The graph is directed or undirected, and may allow
* parallel edges, allow self-loops, or refuse any edge that would close a
* cycle; it is made with those choices and keeps them.
*   Vertices and edges are named by handles, `dj_graph_vertex_id` and
* `dj_graph_edge_id`: an index and a generation. A handle stays valid for as
* long as its vertex or edge does, however the graph grows, and is never
* mistaken for a later one: a slot a removed element leaves is reused under a
* new generation. A handle's index is below d_graph_vertex_bound (or
* d_graph_edge_bound), so a caller's own arrays, indexed by it, can keep what
* it attaches to the graph beside the payloads.
*   A payload's address is stable too: it moves only when its element is
* removed, so a pointer from d_graph_vertex_data stays good while its vertex
* lives. The graph owns its payloads: a hook given in its options drops each
* as its element leaves, and another copies each when the graph is copied.
*   Each vertex keeps its edges in two lists, the edges that leave it and the
* edges that enter it, in the order they were added, so adding and removing an
* edge are O(1), and the graph's vertices and edges iterate in the order they
* were added. Finding the edge between two vertices walks the smaller of their
* lists. graph_traverse.h, graph_algo.h and graph_path.h search, order and
* measure what this header builds.
*
* HOW TO USE
* ----------
*   Fill a dj_graph_options (d_graph_options_init gives the defaults: directed,
* simple, no payloads), make the graph, and add to it:
*
*     struct dj_graph_options options;
*     struct dj_graph*        graph = NULL;
*     struct dj_graph_vertex_id a, b;
*     struct dj_graph_edge_id   e;
*     double                    weight = 2.5;
*
*     d_graph_options_init(&options);
*     options.edge_size = sizeof(double);
*
*     if (d_container_failed(d_graph_new(&options, &graph)))
*     {
*         return;
*     }
*
*     d_graph_add_vertex(graph, NULL, &a);
*     d_graph_add_vertex(graph, NULL, &b);
*     d_graph_add_edge(graph, a, b, &weight, &e);
*     d_graph_free(graph);
*
*   Every function that can fail returns a dj_container_status_t
* (container_codes.h). A handle that names no live vertex or edge is answered,
* not refused, by what only asks about one: contains, the payload readers and
* writers, the endpoints, the degrees and remove say D_CONTAINER_STATUS_NO.
* What needs it live to go on refuses it as D_CONTAINER_STATUS_INDEX_RANGE:
* add_edge's endpoints, a reconnection, and an iteration's cursor. An
* iteration that has nothing more to give says D_CONTAINER_STATUS_EMPTY.
*
* OPTIONS
* -------
*   A graph's dj_graph_options choose its kind and its payloads: the flags
* (D_GRAPH_FLAG_UNDIRECTED, _PARALLEL, _LOOPS and _ACYCLIC), each payload's
* size, the hooks that drop and copy payloads, and the context passed to the
* hooks.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_ knob changes it.
*
*
* path:      /inc/djinterp/c/container/graph/graph.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.09
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  The graph and its handles
         1.  dj_graph
         2.  dj_graph_vertex_id
         3.  dj_graph_edge_id
    2.  Kinds
         1.  dj_graph_flag
         2.  D_GRAPH_FLAG_MASK
    3.  Hooks
         1.  dj_graph_drop_fn
         2.  dj_graph_copy_fn
         3.  dj_graph_vertex_pred_fn
         4.  dj_graph_edge_pred_fn
    4.  Options
         1.  dj_graph_options
    5.  Limits
         1.  D_GRAPH_VERTEX_LIMIT
         2.  D_GRAPH_EDGE_LIMIT
2.  HANDLES
    -------
    1.  Making and comparing
         1.  d_graph_vertex_none
         2.  d_graph_edge_none
         3.  d_graph_vertex_is_none
         4.  d_graph_edge_is_none
         5.  d_graph_vertex_equal
         6.  d_graph_edge_equal
3.  CREATION AND DESTRUCTION
    ------------------------
    1.  Options
         1.  d_graph_options_init
    2.  Creation
         1.  d_graph_new
         2.  d_graph_new_copy
    3.  Capacity and clearing
         1.  d_graph_reserve
         2.  d_graph_clear
    4.  Destruction
         1.  d_graph_free
4.  PROPERTIES
    ----------
    1.  Kind
         1.  d_graph_flags
         2.  d_graph_is_directed
         3.  d_graph_is_empty
    2.  Sizes
         1.  d_graph_vertex_count
         2.  d_graph_edge_count
         3.  d_graph_vertex_bound
         4.  d_graph_edge_bound
         5.  d_graph_vertex_size
         6.  d_graph_edge_size
5.  VERTICES
    --------
    1.  Adding and removing
         1.  d_graph_add_vertex
         2.  d_graph_remove_vertex
         3.  d_graph_contains_vertex
         4.  d_graph_vertex_of_index
    2.  Payloads
         1.  d_graph_vertex_data
         2.  d_graph_vertex_data_const
         3.  d_graph_vertex_get
         4.  d_graph_vertex_set
    3.  Degrees
         1.  d_graph_out_degree
         2.  d_graph_in_degree
         3.  d_graph_degree
    4.  Lookup
         1.  d_graph_find_vertex
6.  EDGES
    -----
    1.  Adding and removing
         1.  d_graph_add_edge
         2.  d_graph_remove_edge
         3.  d_graph_contains_edge
         4.  d_graph_edge_of_index
    2.  Endpoints
         1.  d_graph_edge_endpoints
         2.  d_graph_edge_opposite
    3.  Payloads
         1.  d_graph_edge_data
         2.  d_graph_edge_data_const
         3.  d_graph_edge_get
         4.  d_graph_edge_set
    4.  Lookup
         1.  d_graph_find_edge
         2.  d_graph_has_edge
         3.  d_graph_count_edges
         4.  d_graph_find_out_edge
    5.  Reconnecting
         1.  d_graph_reconnect_edge
         2.  d_graph_reverse_edge
7.  ITERATION
    ---------
    1.  Vertices
         1.  d_graph_vertex_first
         2.  d_graph_vertex_last
         3.  d_graph_vertex_next
         4.  d_graph_vertex_prev
    2.  Edges
         1.  d_graph_edge_first
         2.  d_graph_edge_last
         3.  d_graph_edge_next
         4.  d_graph_edge_prev
    3.  A vertex's edges
         1.  d_graph_out_first
         2.  d_graph_out_next
         3.  d_graph_in_first
         4.  d_graph_in_next
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_H
#define DJINTERP_C_CONTAINER_GRAPH_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../djinterp.h"      // framework root
#include "../container_codes.h"  // dj_container_status_t
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================


// 1.1    The graph and its handles
//------------------------------------------------------------------------------
// 1.1.1
// dj_graph
//   struct: the graph. Its fields are its source's alone (graph.c): every
// change goes through the functions below, which keep its lists consistent.
struct dj_graph;

// 1.1.2
// dj_graph_vertex_id
//   struct: names a vertex: the slot it holds, and the generation of that
// slot's occupant. Generation 0 is never given, so a zeroed handle names
// nothing.
struct dj_graph_vertex_id
{
    uint32_t index;       // the vertex's slot, below d_graph_vertex_bound
    uint32_t generation;  // the occupant's generation; 0 for no vertex
};

// 1.1.3
// dj_graph_edge_id
//   struct: names an edge, as dj_graph_vertex_id names a vertex.
struct dj_graph_edge_id
{
    uint32_t index;       // the edge's slot, below d_graph_edge_bound
    uint32_t generation;  // the occupant's generation; 0 for no edge
};

// 1.2    Kinds
//------------------------------------------------------------------------------
// 1.2.1
// dj_graph_flag
//   enum: the choices a graph is made with, OR-ed together in its options'
// flags. With none, the graph is directed and simple: no two edges join the
// same vertices in the same direction, and no edge joins a vertex to itself.
enum dj_graph_flag
{
    D_GRAPH_FLAG_DIRECTED   = 0x0u,  // the default: each edge has a direction
    D_GRAPH_FLAG_UNDIRECTED = 0x1u,  // edges join their endpoints both ways
    D_GRAPH_FLAG_PARALLEL   = 0x2u,  // two edges may join the same vertices
    D_GRAPH_FLAG_LOOPS      = 0x4u,  // an edge may join a vertex to itself
    D_GRAPH_FLAG_ACYCLIC    = 0x8u   // no edge may close a cycle: a directed
                                     // graph stays a DAG, an undirected one a
                                     // forest
};

// 1.2.2
// D_GRAPH_FLAG_MASK
//   constant: every flag dj_graph_flag defines; a graph is refused a flag
// outside it.
#define D_GRAPH_FLAG_MASK 0xFu

// 1.3    Hooks
//------------------------------------------------------------------------------
// 1.3.1
// dj_graph_drop_fn
//   type: releases what a payload owns as its vertex or edge leaves the graph:
// removed, cleared, overwritten or freed. The payload's own bytes are the
// graph's; the hook frees only what they point to.
typedef void (*dj_graph_drop_fn)(void* _payload,
                                 void* _context);

// 1.3.2
// dj_graph_copy_fn
//   type: copies a payload into a copy of the graph, deeply where it owns
// something; returns false where it could not, and the copy is then abandoned.
typedef bool (*dj_graph_copy_fn)(void*       _destination,
                                 const void* _source,
                                 void*       _context);

// 1.3.3
// dj_graph_vertex_pred_fn
//   type: a test of a vertex, by its handle and its payload (NULL where
// vertices carry none), for d_graph_find_vertex.
typedef bool (*dj_graph_vertex_pred_fn)(const struct dj_graph*    _graph,
                                        struct dj_graph_vertex_id _vertex,
                                        const void*               _payload,
                                        void*                     _context);

// 1.3.4
// dj_graph_edge_pred_fn
//   type: a test of an edge, by its handle and its payload (NULL where edges
// carry none), for d_graph_find_out_edge.
typedef bool (*dj_graph_edge_pred_fn)(const struct dj_graph*  _graph,
                                      struct dj_graph_edge_id _edge,
                                      const void*             _payload,
                                      void*                   _context);

// 1.4    Options
//------------------------------------------------------------------------------
// 1.4.1
// dj_graph_options
//   struct: what a graph is made with. d_graph_options_init gives every field
// its default; a caller changes the ones it needs.
struct dj_graph_options
{
    unsigned int     flags;        // dj_graph_flag values, OR-ed together
    size_t           vertex_size;  // each vertex's payload, in bytes; 0: none
    size_t           edge_size;    // each edge's payload, in bytes; 0: none
    dj_graph_drop_fn vertex_drop;  // drops a vertex's payload; NULL: nothing
    dj_graph_drop_fn edge_drop;    // drops an edge's payload; NULL: nothing
    dj_graph_copy_fn vertex_copy;  // copies a vertex's payload; NULL: its
                                   // bytes
    dj_graph_copy_fn edge_copy;    // copies an edge's payload; NULL: its bytes
    void*            context;      // passed to every hook
};

// 1.5    Limits
//------------------------------------------------------------------------------
// 1.5.1
// D_GRAPH_VERTEX_LIMIT
//   constant: the most vertices a graph holds at once, and the most slots it
// ever makes for them: an index is 32 bits, one value of which means none.
#define D_GRAPH_VERTEX_LIMIT 0xFFFFFFFEu

// 1.5.2
// D_GRAPH_EDGE_LIMIT
//   constant: the most edges a graph holds, as D_GRAPH_VERTEX_LIMIT.
#define D_GRAPH_EDGE_LIMIT 0xFFFFFFFEu


//==============================================================================
// 2.  HANDLES
//==============================================================================


// 2.1    Making and comparing
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief The handle that names no vertex.
 *
 * @return a handle of generation 0.
 */
D_INLINE
struct dj_graph_vertex_id
d_graph_vertex_none(void)
{
    struct dj_graph_vertex_id none = { 0u, 0u };

    return none;
}

// 2.1.2
/**
 * @brief The handle that names no edge.
 *
 * @return a handle of generation 0.
 */
D_INLINE
struct dj_graph_edge_id
d_graph_edge_none(void)
{
    struct dj_graph_edge_id none = { 0u, 0u };

    return none;
}

// 2.1.3
/**
 * @brief Whether a handle is the one that names no vertex.
 *
 * @note It says nothing of whether a vertex lives there:
 *       d_graph_contains_vertex does.
 *
 * @param[in] _vertex  the handle.
 * @return `true` if its generation is 0.
 */
D_INLINE
bool
d_graph_vertex_is_none(
    struct dj_graph_vertex_id _vertex
)
{
    return (_vertex.generation == 0u);
}

// 2.1.4
/**
 * @brief Whether a handle is the one that names no edge.
 *
 * @param[in] _edge  the handle.
 * @return `true` if its generation is 0.
 */
D_INLINE
bool
d_graph_edge_is_none(
    struct dj_graph_edge_id _edge
)
{
    return (_edge.generation == 0u);
}

// 2.1.5
/**
 * @brief Whether two handles name the same vertex.
 *
 * @param[in] _first   one handle.
 * @param[in] _second  the other.
 * @return `true` if their indices and generations are equal.
 */
D_INLINE
bool
d_graph_vertex_equal(
    struct dj_graph_vertex_id _first,
    struct dj_graph_vertex_id _second
)
{
    return ( (_first.index == _second.index) &&
             (_first.generation == _second.generation) );
}

// 2.1.6
/**
 * @brief Whether two handles name the same edge.
 *
 * @param[in] _first   one handle.
 * @param[in] _second  the other.
 * @return `true` if their indices and generations are equal.
 */
D_INLINE
bool
d_graph_edge_equal(
    struct dj_graph_edge_id _first,
    struct dj_graph_edge_id _second
)
{
    return ( (_first.index == _second.index) &&
             (_first.generation == _second.generation) );
}


//==============================================================================
// 3.  CREATION AND DESTRUCTION
//==============================================================================


// 3.1    Options
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Gives every field of a dj_graph_options its default: directed and
 *        simple, no payloads, no hooks, no context.
 *
 * @param[out] _options  the options to fill; NULL does nothing.
 */
void
d_graph_options_init(
    struct dj_graph_options* _options
);

// 3.2    Creation
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Makes an empty graph of the kind its options choose.
 *
 * @note D_GRAPH_FLAG_ACYCLIC refuses D_GRAPH_FLAG_LOOPS, since a self-loop is
 *       a cycle, and, in an undirected graph, D_GRAPH_FLAG_PARALLEL, since two
 *       edges between the same vertices are one.
 *
 * @param[in]  _options  the graph's kind, payloads and hooks.
 * @param[out] _out      receives the graph; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the new graph, which
 *         d_graph_free releases; NULL_ARGUMENT if either argument is NULL;
 *         INVALID_ARGUMENT for a flag outside D_GRAPH_FLAG_MASK or a pair of
 *         flags the note refuses; OVERFLOW if a payload size is so large that
 *         a block of the graph's payloads (64 of them) would not fit a
 *         size_t; NO_MEMORY if an allocation fails. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_graph_new(
    const struct dj_graph_options* _options,
    struct dj_graph**              _out
);

// 3.2.2
/**
 * @brief Makes a copy of a graph: its kind, its hooks, and every vertex and
 *        edge under the same handle.
 *
 * @note A handle of the source names the matching element of the copy, and
 *       the copy iterates in the source's order. Each payload is copied by its
 *       copy hook, or byte for byte where there is none.
 *
 * @param[in]  _source  the graph to copy.
 * @param[out] _out     receives the copy; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the copy, which d_graph_free
 *         releases; NULL_ARGUMENT if either argument is NULL; NO_MEMORY if an
 *         allocation or a copy hook fails, after the payloads copied so far
 *         are dropped. On a failure, *_out is NULL.
 */
dj_container_status_t
d_graph_new_copy(
    const struct dj_graph* _source,
    struct dj_graph**      _out
);

// 3.3    Capacity and clearing
//------------------------------------------------------------------------------
// 3.3.1
/**
 * @brief Makes room for a number of vertices and of edges, so that adding up
 *        to those counts allocates nothing.
 *
 * @param[in,out] _graph     the graph.
 * @param[in]     _vertices  the vertices to make room for, in all.
 * @param[in]     _edges     the edges to make room for, in all.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _graph is NULL; FULL if a
 *         count passes D_GRAPH_VERTEX_LIMIT or D_GRAPH_EDGE_LIMIT; OVERFLOW if
 *         the bytes it needs do not fit a size_t; NO_MEMORY if an allocation
 *         fails. A failure keeps what room the graph had.
 */
dj_container_status_t
d_graph_reserve(
    struct dj_graph* _graph,
    size_t           _vertices,
    size_t           _edges
);

// 3.3.2
/**
 * @brief Removes every vertex and edge, dropping their payloads, and keeps
 *        the graph's room.
 *
 * @param[in,out] _graph  the graph.
 * @post Every handle of the graph names nothing, and no later element takes
 *       one of them over.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _graph is NULL.
 */
dj_container_status_t
d_graph_clear(
    struct dj_graph* _graph
);

// 3.4    Destruction
//------------------------------------------------------------------------------
// 3.4.1
/**
 * @brief Frees a graph, dropping every payload.
 *
 * @param[in] _graph  the graph; NULL does nothing.
 * @post _graph, its handles, and every payload pointer taken from it are
 *       invalid.
 */
void
d_graph_free(
    struct dj_graph* _graph
);


//==============================================================================
// 4.  PROPERTIES
//==============================================================================


// 4.1    Kind
//------------------------------------------------------------------------------
// 4.1.1
/**
 * @brief The flags a graph was made with.
 *
 * @param[in] _graph  the graph.
 * @return its dj_graph_flag values, OR-ed; 0 if _graph is NULL.
 */
unsigned int
d_graph_flags(
    const struct dj_graph* _graph
);

// 4.1.2
/**
 * @brief Whether a graph is directed.
 *
 * @param[in] _graph  the graph.
 * @return D_CONTAINER_STATUS_OK if it is; NO if it is undirected;
 *         NULL_ARGUMENT if _graph is NULL.
 */
dj_container_status_t
d_graph_is_directed(
    const struct dj_graph* _graph
);

// 4.1.3
/**
 * @brief Whether a graph has no vertices (and so no edges).
 *
 * @param[in] _graph  the graph.
 * @return D_CONTAINER_STATUS_OK if it has none; NO if it has one or more;
 *         NULL_ARGUMENT if _graph is NULL.
 */
dj_container_status_t
d_graph_is_empty(
    const struct dj_graph* _graph
);

// 4.2    Sizes
//------------------------------------------------------------------------------
// 4.2.1
/**
 * @brief The number of vertices a graph holds.
 *
 * @param[in] _graph  the graph.
 * @return the count; 0 if _graph is NULL.
 */
size_t
d_graph_vertex_count(
    const struct dj_graph* _graph
);

// 4.2.2
/**
 * @brief The number of edges a graph holds.
 *
 * @param[in] _graph  the graph.
 * @return the count; 0 if _graph is NULL.
 */
size_t
d_graph_edge_count(
    const struct dj_graph* _graph
);

// 4.2.3
/**
 * @brief One past the greatest index a vertex handle of the graph can have:
 *        the length of an array a caller keys by vertex index.
 *
 * @note It never shrinks: removing and clearing keep the slots they free.
 *
 * @param[in] _graph  the graph.
 * @return the bound; 0 if _graph is NULL.
 */
size_t
d_graph_vertex_bound(
    const struct dj_graph* _graph
);

// 4.2.4
/**
 * @brief One past the greatest index an edge handle of the graph can have, as
 *        d_graph_vertex_bound for vertices.
 *
 * @param[in] _graph  the graph.
 * @return the bound; 0 if _graph is NULL.
 */
size_t
d_graph_edge_bound(
    const struct dj_graph* _graph
);

// 4.2.5
/**
 * @brief The size of each vertex's payload.
 *
 * @param[in] _graph  the graph.
 * @return the size in bytes, 0 where vertices carry none; 0 if _graph is NULL.
 */
size_t
d_graph_vertex_size(
    const struct dj_graph* _graph
);

// 4.2.6
/**
 * @brief The size of each edge's payload.
 *
 * @param[in] _graph  the graph.
 * @return the size in bytes, 0 where edges carry none; 0 if _graph is NULL.
 */
size_t
d_graph_edge_size(
    const struct dj_graph* _graph
);


//==============================================================================
// 5.  VERTICES
//==============================================================================


// 5.1    Adding and removing
//------------------------------------------------------------------------------
// 5.1.1
/**
 * @brief Adds a vertex, its payload copied in from _payload.
 *
 * @note The payload's bytes are copied, and what they own passes to the
 *       graph, which drops it when the vertex leaves.
 *
 * @param[in,out] _graph    the graph.
 * @param[in]     _payload  the payload, d_graph_vertex_size bytes; NULL gives
 *                          a payload of zero bytes' value.
 * @param[out]    _out      receives the new vertex's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the vertex, which iterates last;
 *         NULL_ARGUMENT if _graph or _out is NULL; FULL if the graph holds
 *         D_GRAPH_VERTEX_LIMIT vertices or has made that many slots;
 *         OVERFLOW or NO_MEMORY if its room cannot grow. On a failure, *_out
 *         names nothing and the graph is unchanged.
 */
dj_container_status_t
d_graph_add_vertex(
    struct dj_graph*           _graph,
    const void*                _payload,
    struct dj_graph_vertex_id* _out
);

// 5.1.2
/**
 * @brief Removes a vertex, and every edge that leaves or enters it.
 *
 * @note The edges' payloads are dropped first, then the vertex's.
 *
 * @param[in,out] _graph   the graph.
 * @param[in]     _vertex  the vertex.
 * @post _vertex, its edges' handles, and pointers to their payloads are
 *       invalid.
 * @return D_CONTAINER_STATUS_OK; NO if _vertex names no vertex of the graph,
 *         which is unchanged; NULL_ARGUMENT if _graph is NULL.
 */
dj_container_status_t
d_graph_remove_vertex(
    struct dj_graph*          _graph,
    struct dj_graph_vertex_id _vertex
);

// 5.1.3
/**
 * @brief Whether a handle names a vertex of the graph.
 *
 * @param[in] _graph   the graph.
 * @param[in] _vertex  the handle.
 * @return D_CONTAINER_STATUS_OK if it does; NO if it does not (removed, never
 *         given, or none); NULL_ARGUMENT if _graph is NULL.
 */
dj_container_status_t
d_graph_contains_vertex(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex
);

// 5.1.4
/**
 * @brief The handle of the vertex that holds a slot, for a caller that keys
 *        its own arrays by index.
 *
 * @param[in]  _graph  the graph.
 * @param[in]  _index  the slot.
 * @param[out] _out    receives the vertex's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the vertex; NO if no vertex holds
 *         the slot now; INDEX_RANGE if _index is not below
 *         d_graph_vertex_bound; NULL_ARGUMENT if _graph or _out is NULL.
 *         Where the code is not OK, *_out names nothing.
 */
dj_container_status_t
d_graph_vertex_of_index(
    const struct dj_graph*     _graph,
    size_t                     _index,
    struct dj_graph_vertex_id* _out
);

// 5.2    Payloads
//------------------------------------------------------------------------------
// 5.2.1
/**
 * @brief The address of a vertex's payload, to read or change in place.
 *
 * @param[in,out] _graph   the graph.
 * @param[in]     _vertex  the vertex.
 * @param[out]    _out     receives the address, NULL where vertices carry no
 *                         payload; must not be NULL.
 * @post The address stays good until the vertex is removed, the graph is
 *       cleared, or it is freed.
 * @return D_CONTAINER_STATUS_OK; NO if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out is NULL.
 */
dj_container_status_t
d_graph_vertex_data(
    struct dj_graph*          _graph,
    struct dj_graph_vertex_id _vertex,
    void**                    _out
);

// 5.2.2
/**
 * @brief The address of a vertex's payload, to read.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[out] _out     receives the address, NULL where vertices carry no
 *                      payload; must not be NULL.
 * @post The address stays good as d_graph_vertex_data's does.
 * @return D_CONTAINER_STATUS_OK; NO if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out is NULL.
 */
dj_container_status_t
d_graph_vertex_data_const(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    const void**              _out
);

// 5.2.3
/**
 * @brief Copies a vertex's payload out, byte for byte.
 *
 * @note What the payload owns stays the graph's.
 *
 * @param[in]  _graph        the graph.
 * @param[in]  _vertex       the vertex.
 * @param[out] _destination  receives d_graph_vertex_size bytes; may be NULL
 *                           only where vertices carry no payload.
 * @return D_CONTAINER_STATUS_OK; NO if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph is NULL, or _destination is where a payload
 *         is to be copied.
 */
dj_container_status_t
d_graph_vertex_get(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    void*                     _destination
);

// 5.2.4
/**
 * @brief Replaces a vertex's payload: the old one is dropped, and _source's
 *        bytes are copied in.
 *
 * @param[in,out] _graph   the graph.
 * @param[in]     _vertex  the vertex.
 * @param[in]     _source  the new payload, d_graph_vertex_size bytes; NULL
 *                         gives a payload of zero bytes' value.
 * @return D_CONTAINER_STATUS_OK; NO if _vertex names no vertex of the graph,
 *         and nothing is dropped; NULL_ARGUMENT if _graph is NULL.
 */
dj_container_status_t
d_graph_vertex_set(
    struct dj_graph*          _graph,
    struct dj_graph_vertex_id _vertex,
    const void*               _source
);

// 5.3    Degrees
//------------------------------------------------------------------------------
// 5.3.1
/**
 * @brief The number of edges that leave a vertex.
 *
 * @note In an undirected graph it is the vertex's degree, as
 *       d_graph_degree gives it.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[out] _out     receives the count; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NO if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out is 0.
 */
dj_container_status_t
d_graph_out_degree(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    size_t*                   _out
);

// 5.3.2
/**
 * @brief The number of edges that enter a vertex.
 *
 * @note In an undirected graph it is the vertex's degree, as
 *       d_graph_degree gives it.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[out] _out     receives the count; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NO if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out is 0.
 */
dj_container_status_t
d_graph_in_degree(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    size_t*                   _out
);

// 5.3.3
/**
 * @brief A vertex's degree: the ends of edges at it, a self-loop counted
 *        twice, as graph theory counts it.
 *
 * @note In a directed graph it is the out-degree and the in-degree summed.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[out] _out     receives the degree; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NO if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out is 0.
 */
dj_container_status_t
d_graph_degree(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    size_t*                   _out
);

// 5.4    Lookup
//------------------------------------------------------------------------------
// 5.4.1
/**
 * @brief The first vertex, in the order the vertices were added, that a test
 *        accepts.
 *
 * @param[in]  _graph      the graph.
 * @param[in]  _predicate  the test, called on each vertex in turn until it
 *                         accepts one.
 * @param[in]  _context    passed to the test.
 * @param[out] _out        receives the vertex's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the vertex; NO if the test accepts
 *         none; NULL_ARGUMENT if _graph, _predicate or _out is NULL. Where the
 *         code is not OK, *_out names nothing.
 */
dj_container_status_t
d_graph_find_vertex(
    const struct dj_graph*     _graph,
    dj_graph_vertex_pred_fn    _predicate,
    void*                      _context,
    struct dj_graph_vertex_id* _out
);


//==============================================================================
// 6.  EDGES
//==============================================================================


// 6.1    Adding and removing
//------------------------------------------------------------------------------
// 6.1.1
/**
 * @brief Adds an edge from one vertex to another, its payload copied in from
 *        _payload.
 *
 * @note In an undirected graph the edge joins its endpoints both ways; it
 *       keeps them in the order given, as d_graph_edge_endpoints gives them.
 *       The payload's bytes are copied, and what they own passes to the graph.
 *
 * @param[in,out] _graph    the graph.
 * @param[in]     _from     the edge's first endpoint (its source).
 * @param[in]     _to       its second endpoint (its target).
 * @param[in]     _payload  the payload, d_graph_edge_size bytes; NULL gives a
 *                          payload of zero bytes' value.
 * @param[out]    _out      receives the new edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge, which iterates last
 *         among the graph's edges and among each endpoint's; NULL_ARGUMENT if
 *         _graph or _out is NULL; INDEX_RANGE if an endpoint names no vertex
 *         of the graph; INVALID_ARGUMENT for a self-loop in a graph made
 *         without D_GRAPH_FLAG_LOOPS; DUPLICATE if the graph is simple and an
 *         edge already joins the two that way; CYCLE if the graph is acyclic
 *         and the edge would close a cycle, as a self-loop would; FULL if the
 *         graph holds
 *         D_GRAPH_EDGE_LIMIT edges or has made that many slots; OVERFLOW or
 *         NO_MEMORY if its room cannot grow. On a failure, *_out names nothing
 *         and the graph is unchanged.
 */
dj_container_status_t
d_graph_add_edge(
    struct dj_graph*          _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    const void*               _payload,
    struct dj_graph_edge_id*  _out
);

// 6.1.2
/**
 * @brief Removes an edge, dropping its payload.
 *
 * @param[in,out] _graph  the graph.
 * @param[in]     _edge   the edge.
 * @post _edge, and pointers to its payload, are invalid.
 * @return D_CONTAINER_STATUS_OK; NO if _edge names no edge of the graph, which
 *         is unchanged; NULL_ARGUMENT if _graph is NULL.
 */
dj_container_status_t
d_graph_remove_edge(
    struct dj_graph*        _graph,
    struct dj_graph_edge_id _edge
);

// 6.1.3
/**
 * @brief Whether a handle names an edge of the graph.
 *
 * @param[in] _graph  the graph.
 * @param[in] _edge   the handle.
 * @return D_CONTAINER_STATUS_OK if it does; NO if it does not; NULL_ARGUMENT if
 *         _graph is NULL.
 */
dj_container_status_t
d_graph_contains_edge(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge
);

// 6.1.4
/**
 * @brief The handle of the edge that holds a slot, as d_graph_vertex_of_index
 *        for vertices.
 *
 * @param[in]  _graph  the graph.
 * @param[in]  _index  the slot.
 * @param[out] _out    receives the edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; NO if no edge holds the
 *         slot now; INDEX_RANGE if _index is not below d_graph_edge_bound;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_edge_of_index(
    const struct dj_graph*   _graph,
    size_t                   _index,
    struct dj_graph_edge_id* _out
);

// 6.2    Endpoints
//------------------------------------------------------------------------------
// 6.2.1
/**
 * @brief An edge's endpoints, in the order it was given them.
 *
 * @param[in]  _graph  the graph.
 * @param[in]  _edge   the edge.
 * @param[out] _from   receives its first endpoint (source); may be NULL.
 * @param[out] _to     receives its second endpoint (target); may be NULL.
 * @return D_CONTAINER_STATUS_OK; NO if _edge names no edge of the graph;
 *         NULL_ARGUMENT if _graph is NULL. Where the code is not OK, each
 *         endpoint given names nothing.
 */
dj_container_status_t
d_graph_edge_endpoints(
    const struct dj_graph*     _graph,
    struct dj_graph_edge_id    _edge,
    struct dj_graph_vertex_id* _from,
    struct dj_graph_vertex_id* _to
);

// 6.2.2
/**
 * @brief The endpoint of an edge that is not a given one: where an edge met
 *        from a vertex leads.
 *
 * @note A self-loop leads back to its vertex.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _edge    the edge.
 * @param[in]  _vertex  one of its endpoints.
 * @param[out] _out     receives the other; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NO if _edge names no edge of the graph;
 *         INVALID_ARGUMENT if _vertex is not one of its endpoints;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_edge_opposite(
    const struct dj_graph*     _graph,
    struct dj_graph_edge_id    _edge,
    struct dj_graph_vertex_id  _vertex,
    struct dj_graph_vertex_id* _out
);

// 6.3    Payloads
//------------------------------------------------------------------------------
// 6.3.1
/**
 * @brief The address of an edge's payload, to read or change in place.
 *
 * @param[in,out] _graph  the graph.
 * @param[in]     _edge   the edge.
 * @param[out]    _out    receives the address, NULL where edges carry no
 *                        payload; must not be NULL.
 * @post The address stays good until the edge is removed, the graph is
 *       cleared, or it is freed.
 * @return D_CONTAINER_STATUS_OK; NO if _edge names no edge of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out is NULL.
 */
dj_container_status_t
d_graph_edge_data(
    struct dj_graph*        _graph,
    struct dj_graph_edge_id _edge,
    void**                  _out
);

// 6.3.2
/**
 * @brief The address of an edge's payload, to read.
 *
 * @param[in]  _graph  the graph.
 * @param[in]  _edge   the edge.
 * @param[out] _out    receives the address, NULL where edges carry no
 *                     payload; must not be NULL.
 * @post The address stays good as d_graph_edge_data's does.
 * @return D_CONTAINER_STATUS_OK; NO if _edge names no edge of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out is NULL.
 */
dj_container_status_t
d_graph_edge_data_const(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge,
    const void**            _out
);

// 6.3.3
/**
 * @brief Copies an edge's payload out, byte for byte.
 *
 * @note What the payload owns stays the graph's.
 *
 * @param[in]  _graph        the graph.
 * @param[in]  _edge         the edge.
 * @param[out] _destination  receives d_graph_edge_size bytes; may be NULL only
 *                           where edges carry no payload.
 * @return D_CONTAINER_STATUS_OK; NO if _edge names no edge of the graph;
 *         NULL_ARGUMENT if _graph is NULL, or _destination is where a payload
 *         is to be copied.
 */
dj_container_status_t
d_graph_edge_get(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge,
    void*                   _destination
);

// 6.3.4
/**
 * @brief Replaces an edge's payload: the old one is dropped, and _source's
 *        bytes are copied in.
 *
 * @param[in,out] _graph   the graph.
 * @param[in]     _edge    the edge.
 * @param[in]     _source  the new payload, d_graph_edge_size bytes; NULL gives
 *                         a payload of zero bytes' value.
 * @return D_CONTAINER_STATUS_OK; NO if _edge names no edge of the graph, and
 *         nothing is dropped; NULL_ARGUMENT if _graph is NULL.
 */
dj_container_status_t
d_graph_edge_set(
    struct dj_graph*        _graph,
    struct dj_graph_edge_id _edge,
    const void*             _source
);

// 6.4    Lookup
//------------------------------------------------------------------------------
// 6.4.1
/**
 * @brief An edge from one vertex to another: in a directed graph, the first
 *        of them added.
 *
 * @note In an undirected graph an edge given either way joins the two, and
 *       the one found is the first a walk of the endpoint with fewer edges
 *       meets. The search walks the shorter of the two vertices' lists.
 *
 * @param[in]  _graph  the graph.
 * @param[in]  _from   the edge's source.
 * @param[in]  _to     its target.
 * @param[out] _out    receives the edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; NO if no edge joins
 *         them that way, or an endpoint names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_find_edge(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    struct dj_graph_edge_id*  _out
);

// 6.4.2
/**
 * @brief Whether an edge joins one vertex to another.
 *
 * @param[in] _graph  the graph.
 * @param[in] _from   the source.
 * @param[in] _to     the target; in an undirected graph, either way.
 * @return D_CONTAINER_STATUS_OK if one does; NO if none does, or an endpoint
 *         names no vertex of the graph; NULL_ARGUMENT if _graph is NULL.
 */
dj_container_status_t
d_graph_has_edge(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to
);

// 6.4.3
/**
 * @brief The number of edges that join one vertex to another: at most one in
 *        a simple graph.
 *
 * @param[in]  _graph  the graph.
 * @param[in]  _from   the source.
 * @param[in]  _to     the target; in an undirected graph, either way.
 * @param[out] _out    receives the count; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NO if an endpoint names no vertex of the
 *         graph; NULL_ARGUMENT if _graph or _out is NULL. Where the code is
 *         not OK, *_out is 0.
 */
dj_container_status_t
d_graph_count_edges(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    size_t*                   _out
);

// 6.4.4
/**
 * @brief The first edge leaving a vertex that a test accepts: the edge a
 *        label names, where the payloads are labels.
 *
 * @note The edges are tested in the order d_graph_out_first and
 *       d_graph_out_next give them.
 *
 * @param[in]  _graph      the graph.
 * @param[in]  _from       the vertex.
 * @param[in]  _predicate  the test, called on each edge in turn until it
 *                         accepts one.
 * @param[in]  _context    passed to the test.
 * @param[out] _out        receives the edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; NO if the test accepts
 *         none, or _from names no vertex of the graph; NULL_ARGUMENT if
 *         _graph, _predicate or _out is NULL. Where the code is not OK, *_out
 *         names nothing.
 */
dj_container_status_t
d_graph_find_out_edge(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    dj_graph_edge_pred_fn     _predicate,
    void*                     _context,
    struct dj_graph_edge_id*  _out
);

// 6.5    Reconnecting
//------------------------------------------------------------------------------
// 6.5.1
/**
 * @brief Gives an edge new endpoints, keeping its handle and its payload: a
 *        connector moved from one vertex to another.
 *
 * @note The edge is checked as a new one would be, without itself: a simple
 *       graph refuses a second edge between the new endpoints, an acyclic one
 *       an edge that would close a cycle. Given its own endpoints, it is
 *       unchanged.
 *
 * @param[in,out] _graph  the graph.
 * @param[in]     _edge   the edge.
 * @param[in]     _from   its new source.
 * @param[in]     _to     its new target.
 * @post Where the endpoints change, the edge iterates last among its new
 *       endpoints' edges.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _graph is NULL; INDEX_RANGE
 *         if _edge names no edge, or an endpoint no vertex, of the graph;
 *         INVALID_ARGUMENT, DUPLICATE or CYCLE as d_graph_add_edge refuses an
 *         edge. On a failure, the graph is unchanged.
 */
dj_container_status_t
d_graph_reconnect_edge(
    struct dj_graph*          _graph,
    struct dj_graph_edge_id   _edge,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to
);

// 6.5.2
/**
 * @brief Turns a directed edge around: its source becomes its target.
 *
 * @param[in,out] _graph  the graph.
 * @param[in]     _edge   the edge.
 * @post The edge iterates last among each endpoint's edges, unless it is a
 *       self-loop, which is unchanged.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _graph is NULL; INDEX_RANGE
 *         if _edge names no edge of the graph; INVALID_ARGUMENT if the graph
 *         is undirected; DUPLICATE or CYCLE as d_graph_reconnect_edge refuses
 *         the turned edge. On a failure, the graph is unchanged.
 */
dj_container_status_t
d_graph_reverse_edge(
    struct dj_graph*        _graph,
    struct dj_graph_edge_id _edge
);


//==============================================================================
// 7.  ITERATION
//==============================================================================


// 7.1    Vertices
//------------------------------------------------------------------------------
// 7.1.1
/**
 * @brief The vertex added first: where an iteration over the vertices begins.
 *
 * @param[in]  _graph  the graph.
 * @param[out] _out    receives the vertex's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the vertex; EMPTY if the graph has
 *         no vertices; NULL_ARGUMENT if _graph or _out is NULL. Where the code
 *         is not OK, *_out names nothing.
 */
dj_container_status_t
d_graph_vertex_first(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id* _out
);

// 7.1.2
/**
 * @brief The vertex added last: where an iteration backwards begins.
 *
 * @param[in]  _graph  the graph.
 * @param[out] _out    receives the vertex's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the vertex; EMPTY if the graph has
 *         no vertices; NULL_ARGUMENT if _graph or _out is NULL. Where the code
 *         is not OK, *_out names nothing.
 */
dj_container_status_t
d_graph_vertex_last(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id* _out
);

// 7.1.3
/**
 * @brief The vertex added after another.
 *
 * @note To remove vertices while iterating, take the next one before
 *       removing the current one.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the current vertex.
 * @param[out] _out     receives the next vertex's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the vertex; EMPTY if _vertex is the
 *         last; INDEX_RANGE if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_vertex_next(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id  _vertex,
    struct dj_graph_vertex_id* _out
);

// 7.1.4
/**
 * @brief The vertex added before another.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the current vertex.
 * @param[out] _out     receives the previous vertex's handle; must not be
 *                      NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the vertex; EMPTY if _vertex is the
 *         first; INDEX_RANGE if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_vertex_prev(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id  _vertex,
    struct dj_graph_vertex_id* _out
);

// 7.2    Edges
//------------------------------------------------------------------------------
// 7.2.1
/**
 * @brief The edge added first: where an iteration over the edges begins.
 *
 * @param[in]  _graph  the graph.
 * @param[out] _out    receives the edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; EMPTY if the graph has
 *         no edges; NULL_ARGUMENT if _graph or _out is NULL. Where the code is
 *         not OK, *_out names nothing.
 */
dj_container_status_t
d_graph_edge_first(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id* _out
);

// 7.2.2
/**
 * @brief The edge added last: where an iteration backwards begins.
 *
 * @param[in]  _graph  the graph.
 * @param[out] _out    receives the edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; EMPTY if the graph has
 *         no edges; NULL_ARGUMENT if _graph or _out is NULL. Where the code is
 *         not OK, *_out names nothing.
 */
dj_container_status_t
d_graph_edge_last(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id* _out
);

// 7.2.3
/**
 * @brief The edge added after another.
 *
 * @note To remove edges while iterating, take the next one before removing
 *       the current one.
 *
 * @param[in]  _graph  the graph.
 * @param[in]  _edge   the current edge.
 * @param[out] _out    receives the next edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; EMPTY if _edge is the
 *         last; INDEX_RANGE if _edge names no edge of the graph; NULL_ARGUMENT
 *         if _graph or _out is NULL. Where the code is not OK, *_out names
 *         nothing.
 */
dj_container_status_t
d_graph_edge_next(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id  _edge,
    struct dj_graph_edge_id* _out
);

// 7.2.4
/**
 * @brief The edge added before another.
 *
 * @param[in]  _graph  the graph.
 * @param[in]  _edge   the current edge.
 * @param[out] _out    receives the previous edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; EMPTY if _edge is the
 *         first; INDEX_RANGE if _edge names no edge of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_edge_prev(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id  _edge,
    struct dj_graph_edge_id* _out
);

// 7.3    A vertex's edges
//------------------------------------------------------------------------------
// 7.3.1
/**
 * @brief The first edge leaving a vertex: where an iteration over its
 *        out-edges begins.
 *
 * @note A directed graph gives the edges whose source is the vertex, in the
 *       order they were added. An undirected one gives every edge at the
 *       vertex once: those it was given first, then those it was given second,
 *       a self-loop among the first.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[out] _out     receives the edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; EMPTY if no edge leaves
 *         the vertex; INDEX_RANGE if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_out_first(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id  _vertex,
    struct dj_graph_edge_id*   _out
);

// 7.3.2
/**
 * @brief The edge leaving a vertex after another.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[in]  _edge    the current edge, one that leaves the vertex.
 * @param[out] _out     receives the next edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; EMPTY if _edge is the
 *         last; INDEX_RANGE if _vertex names no vertex, or _edge no edge, of
 *         the graph; INVALID_ARGUMENT if _edge does not leave _vertex;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_out_next(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    struct dj_graph_edge_id   _edge,
    struct dj_graph_edge_id*  _out
);

// 7.3.3
/**
 * @brief The first edge entering a vertex: where an iteration over its
 *        in-edges begins.
 *
 * @note A directed graph gives the edges whose target is the vertex; an
 *       undirected one gives every edge at the vertex, as d_graph_out_first
 *       does.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[out] _out     receives the edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; EMPTY if no edge enters
 *         the vertex; INDEX_RANGE if _vertex names no vertex of the graph;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_in_first(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id  _vertex,
    struct dj_graph_edge_id*   _out
);

// 7.3.4
/**
 * @brief The edge entering a vertex after another.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[in]  _edge    the current edge, one that enters the vertex.
 * @param[out] _out     receives the next edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the edge; EMPTY if _edge is the
 *         last; INDEX_RANGE if _vertex names no vertex, or _edge no edge, of
 *         the graph; INVALID_ARGUMENT if _edge does not enter _vertex;
 *         NULL_ARGUMENT if _graph or _out is NULL. Where the code is not OK,
 *         *_out names nothing.
 */
dj_container_status_t
d_graph_in_next(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    struct dj_graph_edge_id   _edge,
    struct dj_graph_edge_id*  _out
);


D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_GRAPH_H
