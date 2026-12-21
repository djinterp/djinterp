/*******************************************************************************
* djinterp [container]                                          graph_traverse.h
*
*   Searches over a `dj_graph` (graph.h): breadth-first and depth-first, from
* one vertex or over the whole graph, each telling a visitor what it meets,
* and the reachability questions the searches answer.
*   A search follows edges one way, the other, or both: out along each edge's
* direction, in against it (from a vertex to what points at it, as a
* dependency to what depends on it), or both, ignoring direction. An
* undirected graph is searched both ways whatever is asked.
*   A depth-first search classifies each edge it meets as graph theory does:
* a tree edge reaches a new vertex, a back edge an ancestor (a cycle), a
* forward edge a descendant already finished, a cross edge anything else. A
* search that ignores direction meets each edge once and finds only tree and
* back edges. A breadth-first search tells tree edges from the rest.
*   Every search allocates what it needs before it calls the visitor, so a
* failed allocation is reported before anything is visited, and a search never
* changes the graph.
*
* HOW TO USE
* ----------
*   Fill a dj_graph_visitor with the callbacks wanted (any may be NULL) and
* search:
*
*     static bool
*     on_discover(
*         const struct dj_graph*    _graph,
*         struct dj_graph_vertex_id _vertex,
*         size_t                    _depth,
*         void*                     _context
*     )
*     {
*         ...
*
*         return true;  // false ends the search
*     }
*
*     struct dj_graph_visitor visitor = { on_discover, NULL, NULL, &state };
*
*     d_graph_bfs(graph, start, D_GRAPH_DIRECTION_OUT, &visitor);
*
* OPTIONS
* -------
*   Each search's direction, and the visitor's callbacks and context.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/graph/graph_traverse.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Directions and edge kinds
         1.  dj_graph_direction
         2.  dj_graph_edge_kind
    2.  Visitors
         1.  dj_graph_vertex_visit_fn
         2.  dj_graph_edge_visit_fn
         3.  dj_graph_visitor
2.  SEARCHES
    --------
    1.  Breadth-first
         1.  d_graph_bfs
         2.  d_graph_bfs_all
    2.  Depth-first
         1.  d_graph_dfs
         2.  d_graph_dfs_all
3.  REACHABILITY
    ------------
    1.  Questions
         1.  d_graph_is_reachable
         2.  d_graph_reachable
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_TRAVERSE_H
#define DJINTERP_C_CONTAINER_GRAPH_TRAVERSE_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../djinterp.h"      // framework root
#include "../container_codes.h"  // dj_container_status_t
#include "./graph.h"             // dj_graph, the handles


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Directions and edge kinds
//------------------------------------------------------------------------------
// 1.1.1
// dj_graph_direction
//   enum: the way a search follows edges.
enum dj_graph_direction
{
    D_GRAPH_DIRECTION_OUT  = 0,  // from source to target
    D_GRAPH_DIRECTION_IN   = 1,  // from target to source
    D_GRAPH_DIRECTION_BOTH = 2   // either way, as if undirected
};

// 1.1.2
// dj_graph_edge_kind
//   enum: what an edge a search meets is to that search.
enum dj_graph_edge_kind
{
    D_GRAPH_EDGE_TREE     = 0,  // it reaches a vertex for the first time
    D_GRAPH_EDGE_BACK     = 1,  // depth-first: to an ancestor, a cycle
    D_GRAPH_EDGE_FORWARD  = 2,  // depth-first: to a finished descendant
    D_GRAPH_EDGE_CROSS    = 3,  // depth-first: to a vertex in another branch
    D_GRAPH_EDGE_NON_TREE = 4   // breadth-first: to a vertex already reached
};

// 1.2    Visitors
//------------------------------------------------------------------------------
// 1.2.1
// dj_graph_vertex_visit_fn
//   type: called on a vertex a search discovers or finishes, with its depth:
// edges from the search's start (breadth-first) or from the root of its tree
// (depth-first). It returns false to end the search there.
typedef bool (*dj_graph_vertex_visit_fn)(const struct dj_graph*    _graph,
                                         struct dj_graph_vertex_id _vertex,
                                         size_t                    _depth,
                                         void*                     _context);

// 1.2.2
// dj_graph_edge_visit_fn
//   type: called on an edge a search meets, as it went: from the vertex being
// searched to the one the edge leads to, and what the edge is to the search.
// It returns false to end the search there.
typedef bool (*dj_graph_edge_visit_fn)(const struct dj_graph*    _graph,
                                       struct dj_graph_edge_id   _edge,
                                       struct dj_graph_vertex_id _from,
                                       struct dj_graph_vertex_id _to,
                                       enum dj_graph_edge_kind   _kind,
                                       void*                     _context);

// 1.2.3
// dj_graph_visitor
//   struct: what a search tells, and to whom. Each callback may be NULL.
struct dj_graph_visitor
{
    dj_graph_vertex_visit_fn discover;  // a vertex first reached
    dj_graph_vertex_visit_fn finish;    // a vertex whose edges are all met
    dj_graph_edge_visit_fn   edge;      // each edge met
    void*                    context;   // passed to every callback
};


//==============================================================================
// 2.  SEARCHES
//==============================================================================

// 2.1    Breadth-first
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief Searches breadth-first from a vertex: the vertices one edge away,
 *        then two, and so on, each discovered once.
 *
 * @note A vertex is discovered as it is reached and finished once its edges
 *       are met, in the order of a queue; its edges are met in the order
 *       d_graph_out_first gives them (d_graph_in_first, searching in). An edge
 *       is a tree edge where it discovers its vertex, else a non-tree edge;
 *       searching both ways, each edge is met once.
 *
 * @param[in] _graph      the graph.
 * @param[in] _source     the vertex to start at, discovered at depth 0.
 * @param[in] _direction  the way to follow edges.
 * @param[in] _visitor    the callbacks.
 * @return D_CONTAINER_STATUS_OK once the search is done, or a callback ended
 *         it; NULL_ARGUMENT if _graph or _visitor is NULL; INDEX_RANGE if
 *         _source names no vertex of the graph; INVALID_ARGUMENT for a
 *         direction dj_graph_direction does not name; NO_MEMORY if the search
 *         cannot allocate what it needs, before any callback.
 */
dj_container_status_t
d_graph_bfs(
    const struct dj_graph*         _graph,
    struct dj_graph_vertex_id      _source,
    enum dj_graph_direction        _direction,
    const struct dj_graph_visitor* _visitor
);

// 2.1.2
/**
 * @brief Searches breadth-first over the whole graph: from each vertex not
 *        yet reached, in the order the vertices were added.
 *
 * @note Each new start is discovered at depth 0.
 *
 * @param[in] _graph      the graph.
 * @param[in] _direction  the way to follow edges.
 * @param[in] _visitor    the callbacks.
 * @return D_CONTAINER_STATUS_OK once every vertex is finished, or a callback
 *         ended the search; NULL_ARGUMENT if _graph or _visitor is NULL;
 *         INVALID_ARGUMENT for a direction dj_graph_direction does not name;
 *         NO_MEMORY if the search cannot allocate what it needs, before any
 *         callback.
 */
dj_container_status_t
d_graph_bfs_all(
    const struct dj_graph*         _graph,
    enum dj_graph_direction        _direction,
    const struct dj_graph_visitor* _visitor
);

// 2.2    Depth-first
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Searches depth-first from a vertex: as far along each edge as it
 *        leads before the next.
 *
 * @note A vertex is discovered as it is reached and finished once every
 *       vertex beyond it is, so finishing order is a postorder; its edges are
 *       met in the order d_graph_out_first gives them (d_graph_in_first,
 *       searching in). The search keeps its own stack, so a long path
 *       cannot overflow the call stack.
 *
 * @param[in] _graph      the graph.
 * @param[in] _source     the vertex to start at, discovered at depth 0.
 * @param[in] _direction  the way to follow edges.
 * @param[in] _visitor    the callbacks.
 * @return D_CONTAINER_STATUS_OK once the search is done, or a callback ended
 *         it; NULL_ARGUMENT if _graph or _visitor is NULL; INDEX_RANGE if
 *         _source names no vertex of the graph; INVALID_ARGUMENT for a
 *         direction dj_graph_direction does not name; NO_MEMORY if the search
 *         cannot allocate what it needs, before any callback.
 */
dj_container_status_t
d_graph_dfs(
    const struct dj_graph*         _graph,
    struct dj_graph_vertex_id      _source,
    enum dj_graph_direction        _direction,
    const struct dj_graph_visitor* _visitor
);

// 2.2.2
/**
 * @brief Searches depth-first over the whole graph: a tree from each vertex
 *        not yet reached, in the order the vertices were added.
 *
 * @note Each tree's root is discovered at depth 0. An edge to a vertex of an
 *       earlier tree is a cross edge.
 *
 * @param[in] _graph      the graph.
 * @param[in] _direction  the way to follow edges.
 * @param[in] _visitor    the callbacks.
 * @return D_CONTAINER_STATUS_OK once every vertex is finished, or a callback
 *         ended the search; NULL_ARGUMENT if _graph or _visitor is NULL;
 *         INVALID_ARGUMENT for a direction dj_graph_direction does not name;
 *         NO_MEMORY if the search cannot allocate what it needs, before any
 *         callback.
 */
dj_container_status_t
d_graph_dfs_all(
    const struct dj_graph*         _graph,
    enum dj_graph_direction        _direction,
    const struct dj_graph_visitor* _visitor
);


//==============================================================================
// 3.  REACHABILITY
//==============================================================================

// 3.1    Questions
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Whether one vertex reaches another along edges followed one way:
 *        whether a dependency is needed, or depends, at any remove.
 *
 * @note A vertex reaches itself.
 *
 * @param[in] _graph      the graph.
 * @param[in] _from       the vertex to start at.
 * @param[in] _to         the vertex sought.
 * @param[in] _direction  the way to follow edges.
 * @return D_CONTAINER_STATUS_OK if _from reaches _to; NO if it does not;
 *         NULL_ARGUMENT if _graph is NULL; INDEX_RANGE if _from or _to names
 *         no vertex of the graph; INVALID_ARGUMENT for a direction
 *         dj_graph_direction does not name; NO_MEMORY if the search cannot
 *         allocate what it needs.
 */
dj_container_status_t
d_graph_is_reachable(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _from,
    struct dj_graph_vertex_id _to,
    enum dj_graph_direction   _direction
);

// 3.1.2
/**
 * @brief Every vertex one vertex reaches, itself first, in the order a
 *        breadth-first search discovers them: a dependency's dependents, all
 *        at once.
 *
 * @param[in]  _graph      the graph.
 * @param[in]  _from       the vertex to start at.
 * @param[in]  _direction  the way to follow edges.
 * @param[out] _out        receives the vertices; may be NULL only where
 *                         _capacity is 0.
 * @param[in]  _capacity   the vertices _out has room for; a buffer of
 *                         d_graph_vertex_count of them always suffices.
 * @param[out] _count      receives how many were written; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _graph or _count is NULL, or
 *         _out is with a capacity; INDEX_RANGE if _from names no vertex of the
 *         graph; INVALID_ARGUMENT for a direction dj_graph_direction does not
 *         name; FULL if more vertices are reached than _capacity; NO_MEMORY if
 *         the search cannot allocate what it needs. Where the code is not OK,
 *         *_count is 0.
 */
dj_container_status_t
d_graph_reachable(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id  _from,
    enum dj_graph_direction    _direction,
    struct dj_graph_vertex_id* _out,
    size_t                     _capacity,
    size_t*                    _count
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_GRAPH_TRAVERSE_H
