/*******************************************************************************
* djinterp [container]                                              graph_path.h
*
*   Shortest paths over a `dj_graph` (graph.h) from one vertex to every vertex
* it reaches: by edge count, or by weight. Weights come from a function of
* each edge, so an edge's payload can be a weight, a record with one inside
* it, or nothing at all: d_graph_weight_unit counts edges, and
* d_graph_weight_double reads a double at the front of each payload.
*   Four searches, for four kinds of weight: breadth-first where every edge
* counts one; Dijkstra's algorithm where no weight is negative; Bellman-Ford
* where some are, which finds a cycle of negative weight if one can be
* reached; and, in a directed graph without cycles, a pass in topological
* order, the fastest of all and correct for any weights.
*   Each search follows edges out, in, or both ways, as graph_traverse.h's
* do: searching in from a vertex finds the shortest paths to it.
*   The result is a dj_graph_paths: each reached vertex's distance, and the
* edge its shortest path arrives by, from which the whole path is read back.
* It is a snapshot: it answers for the vertices the graph had when it was
* made.
*
* HOW TO USE
* ----------
*     struct dj_graph_paths* paths = NULL;
*     double                 distance = 0.0;
*
*     if (d_container_ok(d_graph_paths_dijkstra(graph,
*                                               start,
*                                               D_GRAPH_DIRECTION_OUT,
*                                               d_graph_weight_double,
*                                               NULL,
*                                               &paths)))
*     {
*         d_graph_paths_distance(paths, goal, &distance);
*         d_graph_paths_free(paths);
*     }
*
* OPTIONS
* -------
*   Each search's direction, and its weight function and that function's
* context.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/graph/graph_path.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Weights and paths
         1.  dj_graph_weight_fn
         2.  dj_graph_paths
2.  WEIGHTS
    -------
    1.  Ready-made weights
         1.  d_graph_weight_unit
         2.  d_graph_weight_double
3.  SEARCHES
    --------
    1.  By edge count
         1.  d_graph_paths_bfs
    2.  By weight
         1.  d_graph_paths_dijkstra
         2.  d_graph_paths_bellman_ford
         3.  d_graph_paths_dag
4.  READING PATHS
    -------------
    1.  Vertices
         1.  d_graph_paths_source
         2.  d_graph_paths_reached
         3.  d_graph_paths_distance
         4.  d_graph_paths_hops
    2.  Paths
         1.  d_graph_paths_edge_to
         2.  d_graph_paths_path
         3.  d_graph_paths_vertices
    3.  Destruction
         1.  d_graph_paths_free
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_PATH_H
#define DJINTERP_C_CONTAINER_GRAPH_PATH_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"      // framework root
#include "../container_codes.h"  // dj_container_status_t
#include "./graph.h"             // dj_graph, the handles
#include "./graph_traverse.h"    // dj_graph_direction


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Weights and paths
//------------------------------------------------------------------------------
// 1.1.1
// dj_graph_weight_fn
//   type: an edge's weight, from its handle and its payload (NULL where edges
// carry none). A weight must be finite: a NaN or an infinity is refused.
typedef double (*dj_graph_weight_fn)(const struct dj_graph*  _graph,
                                     struct dj_graph_edge_id _edge,
                                     const void*             _payload,
                                     void*                   _context);

// 1.1.2
// dj_graph_paths
//   struct: the shortest paths from one vertex: what the searches below make.
// Its fields are its source's alone (graph_path.c).
// forward declarations
struct dj_graph_paths;


//==============================================================================
// 2.  WEIGHTS
//==============================================================================

// 2.1    Ready-made weights
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Every edge weighs 1, so a path's weight is its edge count.
 *
 * @param[in] _graph    the graph; unread.
 * @param[in] _edge     the edge; unread.
 * @param[in] _payload  its payload; unread.
 * @param[in] _context  unread.
 * @return 1.0.
 */
double
d_graph_weight_unit(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge,
    const void*             _payload,
    void*                   _context
);

// 2.1.2
/**
 * @brief An edge weighs the double its payload begins with.
 *
 * @pre The graph's edges carry payloads of at least sizeof(double) bytes,
 *      whose first are a double.
 *
 * @param[in] _graph    the graph; unread.
 * @param[in] _edge     the edge; unread.
 * @param[in] _payload  its payload.
 * @param[in] _context  unread.
 * @return the double, read whatever the payload's alignment; NaN where the
 *         edges carry no payload, which the searches refuse.
 */
double
d_graph_weight_double(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge,
    const void*             _payload,
    void*                   _context
);


//==============================================================================
// 3.  SEARCHES
//==============================================================================

// 3.1    By edge count
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief The fewest edges from a vertex to each vertex it reaches, by a
 *        breadth-first search.
 *
 * @note Each distance is an edge count, given as a double. Of the shortest
 *       paths, each vertex keeps the one the search found first.
 *
 * @param[in]  _graph      the graph.
 * @param[in]  _source     the vertex the paths start at.
 * @param[in]  _direction  the way to follow edges.
 * @param[out] _out        receives the paths; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the paths, which
 *         d_graph_paths_free releases; NULL_ARGUMENT if _graph or _out is
 *         NULL; INDEX_RANGE if _source names no vertex of the graph;
 *         INVALID_ARGUMENT for a direction dj_graph_direction does not name;
 *         NO_MEMORY if the work cannot be allocated. On a failure, *_out is
 *         NULL.
 */
dj_container_status_t
d_graph_paths_bfs(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _source,
    enum dj_graph_direction   _direction,
    struct dj_graph_paths**   _out
);

// 3.2    By weight
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief The lightest paths from a vertex, by Dijkstra's algorithm, for
 *        weights none of which is negative.
 *
 * @note The weight function is called each time the search meets an edge,
 *       and the search stops at the first weight it refuses. Ties between
 *       equal distances go to the vertex queued first.
 *
 * @param[in]  _graph      the graph.
 * @param[in]  _source     the vertex the paths start at.
 * @param[in]  _direction  the way to follow edges.
 * @param[in]  _weight     the weight of each edge.
 * @param[in]  _context    passed to _weight.
 * @param[out] _out        receives the paths; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the paths, which
 *         d_graph_paths_free releases; NULL_ARGUMENT if _graph, _weight or
 *         _out is NULL; INDEX_RANGE if _source names no vertex of the graph;
 *         INVALID_ARGUMENT for a direction dj_graph_direction does not name,
 *         or a weight that is negative, NaN or infinite; NO_MEMORY if the
 *         work cannot be allocated. On a failure, *_out is NULL.
 */
dj_container_status_t
d_graph_paths_dijkstra(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _source,
    enum dj_graph_direction   _direction,
    dj_graph_weight_fn        _weight,
    void*                     _context,
    struct dj_graph_paths**   _out
);

// 3.2.2
/**
 * @brief The lightest paths from a vertex, by the Bellman-Ford algorithm, for
 *        weights that may be negative.
 *
 * @note A cycle of negative weight that the source reaches has no lightest
 *       path around it, and is refused. Searching an undirected graph, or
 *       both ways, a negative edge the source reaches is such a cycle, there
 *       and back.
 *
 * @param[in]  _graph      the graph.
 * @param[in]  _source     the vertex the paths start at.
 * @param[in]  _direction  the way to follow edges.
 * @param[in]  _weight     the weight of each edge.
 * @param[in]  _context    passed to _weight.
 * @param[out] _out        receives the paths; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the paths, which
 *         d_graph_paths_free releases; NULL_ARGUMENT if _graph, _weight or
 *         _out is NULL; INDEX_RANGE if _source names no vertex of the graph;
 *         INVALID_ARGUMENT for a direction dj_graph_direction does not name,
 *         or a weight that is NaN or infinite; CYCLE if the source reaches a
 *         cycle of negative weight; NO_MEMORY if the work cannot be
 *         allocated. On a failure, *_out is NULL.
 */
dj_container_status_t
d_graph_paths_bellman_ford(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _source,
    enum dj_graph_direction   _direction,
    dj_graph_weight_fn        _weight,
    void*                     _context,
    struct dj_graph_paths**   _out
);

// 3.2.3
/**
 * @brief The lightest paths from a vertex in a directed graph without cycles,
 *        by one pass in topological order: for any weights, negative ones
 *        included, in time linear in what the source reaches.
 *
 * @note Only the part of the graph the source reaches must be acyclic. With
 *       weights negated, the lightest paths are the heaviest: a project's
 *       critical path, where the weights are durations.
 *
 * @param[in]  _graph      the graph, directed.
 * @param[in]  _source     the vertex the paths start at.
 * @param[in]  _direction  D_GRAPH_DIRECTION_OUT or D_GRAPH_DIRECTION_IN.
 * @param[in]  _weight     the weight of each edge.
 * @param[in]  _context    passed to _weight.
 * @param[out] _out        receives the paths; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the paths, which
 *         d_graph_paths_free releases; NULL_ARGUMENT if _graph, _weight or
 *         _out is NULL; INDEX_RANGE if _source names no vertex of the graph;
 *         INVALID_ARGUMENT if the graph is undirected, for a direction other
 *         than out or in, or a weight that is NaN or infinite; CYCLE if the
 *         source reaches a cycle; NO_MEMORY if the work cannot be allocated.
 *         On a failure, *_out is NULL.
 */
dj_container_status_t
d_graph_paths_dag(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _source,
    enum dj_graph_direction   _direction,
    dj_graph_weight_fn        _weight,
    void*                     _context,
    struct dj_graph_paths**   _out
);


//==============================================================================
// 4.  READING PATHS
//==============================================================================

// 4.1    Vertices
//------------------------------------------------------------------------------
// 4.1.1
/**
 * @brief The vertex the paths start at.
 *
 * @param[in] _paths  the paths.
 * @return the source's handle; the one that names no vertex if _paths is
 *         NULL.
 */
struct dj_graph_vertex_id
d_graph_paths_source(
    const struct dj_graph_paths* _paths
);

// 4.1.2
/**
 * @brief Whether the source reaches a vertex.
 *
 * @param[in] _paths   the paths.
 * @param[in] _vertex  the vertex, by the handle it had when the paths were
 *                     made.
 * @return D_CONTAINER_STATUS_OK if the source reaches it (the source reaches
 *         itself); NO if it does not, or _vertex named no vertex then;
 *         NULL_ARGUMENT if _paths is NULL.
 */
dj_container_status_t
d_graph_paths_reached(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex
);

// 4.1.3
/**
 * @brief The distance from the source to a vertex: its shortest path's weight,
 *        or edge count for d_graph_paths_bfs.
 *
 * @param[in]  _paths   the paths.
 * @param[in]  _vertex  the vertex.
 * @param[out] _out     receives the distance, 0 for the source; must not be
 *                      NULL.
 * @return D_CONTAINER_STATUS_OK; NO if the source does not reach it;
 *         NULL_ARGUMENT if _paths or _out is NULL. Where the code is not OK,
 *         *_out is 0.
 */
dj_container_status_t
d_graph_paths_distance(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    double*                      _out
);

// 4.1.4
/**
 * @brief The number of edges on the shortest path to a vertex.
 *
 * @param[in]  _paths   the paths.
 * @param[in]  _vertex  the vertex.
 * @param[out] _out     receives the count, 0 for the source; must not be
 *                      NULL.
 * @return D_CONTAINER_STATUS_OK; NO if the source does not reach it;
 *         NULL_ARGUMENT if _paths or _out is NULL. Where the code is not OK,
 *         *_out is 0.
 */
dj_container_status_t
d_graph_paths_hops(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    size_t*                      _out
);

// 4.2    Paths
//------------------------------------------------------------------------------
// 4.2.1
/**
 * @brief The last edge of the shortest path to a vertex: the one it arrives
 *        by.
 *
 * @param[in]  _paths   the paths.
 * @param[in]  _vertex  the vertex.
 * @param[out] _out     receives the edge's handle; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NO if the source does not reach it, or it is
 *         the source, which no edge arrives at; NULL_ARGUMENT if _paths or
 *         _out is NULL. Where the code is not OK, *_out names nothing.
 */
dj_container_status_t
d_graph_paths_edge_to(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    struct dj_graph_edge_id*     _out
);

// 4.2.2
/**
 * @brief The edges of the shortest path to a vertex, from the source on.
 *
 * @param[in]  _paths     the paths.
 * @param[in]  _vertex    the vertex.
 * @param[out] _out       receives the edges; may be NULL only where _capacity
 *                        is 0.
 * @param[in]  _capacity  the edges _out has room for, at least
 *                        d_graph_paths_hops'.
 * @param[out] _count     receives how many were written: none for the source.
 * @return D_CONTAINER_STATUS_OK; NO if the source does not reach it; FULL if
 *         the path has more edges than _capacity; NULL_ARGUMENT if _paths or
 *         _count is NULL, or _out is with a capacity. Where the code is not
 *         OK, *_count is 0.
 */
dj_container_status_t
d_graph_paths_path(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    struct dj_graph_edge_id*     _out,
    size_t                       _capacity,
    size_t*                      _count
);

// 4.2.3
/**
 * @brief The vertices of the shortest path to a vertex, the source first and
 *        the vertex last.
 *
 * @param[in]  _paths     the paths.
 * @param[in]  _vertex    the vertex.
 * @param[out] _out       receives the vertices; may be NULL only where
 *                        _capacity is 0.
 * @param[in]  _capacity  the vertices _out has room for, at least one more
 *                        than d_graph_paths_hops'.
 * @param[out] _count     receives how many were written.
 * @return D_CONTAINER_STATUS_OK; NO if the source does not reach it; FULL if
 *         the path has more vertices than _capacity; NULL_ARGUMENT if _paths
 *         or _count is NULL, or _out is with a capacity. Where the code is not
 *         OK, *_count is 0.
 */
dj_container_status_t
d_graph_paths_vertices(
    const struct dj_graph_paths* _paths,
    struct dj_graph_vertex_id    _vertex,
    struct dj_graph_vertex_id*   _out,
    size_t                       _capacity,
    size_t*                      _count
);

// 4.3    Destruction
//------------------------------------------------------------------------------
// 4.3.1
/**
 * @brief Frees paths.
 *
 * @param[in] _paths  the paths; NULL does nothing.
 * @post _paths is invalid.
 */
void
d_graph_paths_free(
    struct dj_graph_paths* _paths
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_GRAPH_PATH_H
