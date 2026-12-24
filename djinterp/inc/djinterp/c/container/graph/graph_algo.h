/*******************************************************************************
* djinterp [container]                                              graph_algo.h
*
*   What a `dj_graph`'s shape says: an order of its vertices that every edge
* respects, whether it has a cycle and where, and how its vertices fall into
* components, connected or strongly connected.
*   A topological order exists only in a directed graph without cycles; a
* graph made with D_GRAPH_FLAG_ACYCLIC always has one. Where there is a cycle,
* d_graph_find_cycle names its edges, so that a caller can say what went
* wrong, as a build tool says which dependencies loop.
*   Components come back as a dj_graph_partition: each vertex's component, by
* its handle, each component's size and members, made once and read as often
* as needed. The partition is a snapshot: it answers for the vertices the
* graph had when it was made, and NO for any added later.
*
* HOW TO USE
* ----------
*     struct dj_graph_vertex_id order[64];
*     size_t                    count = 0;
*
*     if (d_container_code(d_graph_topological_sort(graph,
*                                                   order,
*                                                   64,
*                                                   &count)) ==
*         D_CONTAINER_STATUS_CYCLE)
*     {
*         ...  // d_graph_find_cycle says which edges loop
*     }
*
*     struct dj_graph_partition* parts = NULL;
*
*     d_graph_strong_components(graph, &parts);
*     ...  // d_graph_partition_of, _size, _members
*     d_graph_partition_free(parts);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/container/graph/graph_algo.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Partitions
         1.  dj_graph_partition
2.  ORDER AND CYCLES
    ----------------
    1.  Topological order
         1.  d_graph_topological_sort
    2.  Cycles
         1.  d_graph_is_acyclic
         2.  d_graph_find_cycle
3.  COMPONENTS
    ----------
    1.  Finding them
         1.  d_graph_connected_components
         2.  d_graph_strong_components
    2.  Reading a partition
         1.  d_graph_partition_count
         2.  d_graph_partition_of
         3.  d_graph_partition_size
         4.  d_graph_partition_members
         5.  d_graph_partition_free
*/

#ifndef DJINTERP_C_CONTAINER_GRAPH_ALGO_H
#define DJINTERP_C_CONTAINER_GRAPH_ALGO_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../djinterp.h"      // framework root
#include "../container_codes.h"  // dj_container_status_t
#include "./graph.h"             // dj_graph, the handles


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Partitions
//------------------------------------------------------------------------------
// 1.1.1
// dj_graph_partition
//   struct: a graph's vertices, each in one component: what
// d_graph_connected_components and d_graph_strong_components make. Its
// fields are its source's alone (graph_algo.c).
// forward declarations
struct dj_graph_partition;


//==============================================================================
// 2.  ORDER AND CYCLES
//==============================================================================

// 2.1    Topological order
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief An order of a directed graph's vertices in which every edge goes
 *        from an earlier vertex to a later one: a dependency before what
 *        depends on it, where edges point from the one needed to the one that
 *        needs it.
 *
 * @note Of the orders there are, it gives the one Kahn's algorithm gives with
 *       a queue: the vertices without in-edges first, in the order they were
 *       added, then each vertex as soon as its last in-edge is accounted for.
 *
 * @param[in]  _graph     the graph, directed.
 * @param[out] _out       receives the vertices; may be NULL only where
 *                        _capacity is 0.
 * @param[in]  _capacity  the vertices _out has room for, at least
 *                        d_graph_vertex_count.
 * @param[out] _count     receives how many were written: every vertex.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _graph or _count is NULL, or
 *         _out is with a capacity; INVALID_ARGUMENT if the graph is
 *         undirected; FULL if _capacity is less than the vertices; CYCLE if
 *         the graph has a cycle, so that no such order exists; NO_MEMORY if
 *         the work cannot be allocated. Where the code is not OK, *_count is
 *         0.
 */
dj_container_status_t
d_graph_topological_sort(
    const struct dj_graph*     _graph,
    struct dj_graph_vertex_id* _out,
    size_t                     _capacity,
    size_t*                    _count
);

// 2.2    Cycles
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Whether a graph has no cycle: a directed graph no directed cycle, an
 *        undirected one no cycle at all (it is a forest).
 *
 * @note A self-loop is a cycle, and so, in an undirected graph, are two edges
 *       between the same vertices.
 *
 * @param[in] _graph  the graph.
 * @return D_CONTAINER_STATUS_OK if it has none; NO if it has one;
 *         NULL_ARGUMENT if _graph is NULL; NO_MEMORY if the search cannot
 *         allocate what it needs.
 */
dj_container_status_t
d_graph_is_acyclic(
    const struct dj_graph* _graph
);

// 2.2.2
/**
 * @brief The edges of a cycle, where the graph has one: each edge leads from
 *        the vertex the one before it led to, and the last back to where the
 *        first began.
 *
 * @note The cycle is the first a depth-first search over the whole graph
 *       closes. A cycle has no more edges than the graph has vertices, so a
 *       buffer of d_graph_vertex_count edges always suffices.
 *
 * @param[in]  _graph     the graph.
 * @param[out] _out       receives the edges; may be NULL only where _capacity
 *                        is 0.
 * @param[in]  _capacity  the edges _out has room for.
 * @param[out] _count     receives how many were written.
 * @return D_CONTAINER_STATUS_OK, with the cycle written; NO if the graph has
 *         no cycle; NULL_ARGUMENT if _graph or _count is NULL, or _out is with
 *         a capacity; FULL if the cycle is longer than _capacity; NO_MEMORY if
 *         the search cannot allocate what it needs. Where the code is not OK,
 *         *_count is 0.
 */
dj_container_status_t
d_graph_find_cycle(
    const struct dj_graph*   _graph,
    struct dj_graph_edge_id* _out,
    size_t                   _capacity,
    size_t*                  _count
);


//==============================================================================
// 3.  COMPONENTS
//==============================================================================

// 3.1    Finding them
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief The graph's connected components: the vertices that reach each
 *        other with direction ignored (in a directed graph, its weakly
 *        connected components).
 *
 * @note The components are numbered from 0 in the order their first vertices
 *       were added.
 *
 * @param[in]  _graph  the graph.
 * @param[out] _out    receives the partition; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the partition, which
 *         d_graph_partition_free releases; NULL_ARGUMENT if _graph or _out is
 *         NULL; NO_MEMORY if the work cannot be allocated. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_graph_connected_components(
    const struct dj_graph*      _graph,
    struct dj_graph_partition** _out
);

// 3.1.2
/**
 * @brief The graph's strongly connected components: the vertices that reach
 *        each other along the edges' directions (in an undirected graph, its
 *        connected components).
 *
 * @note The components are numbered from 0 in a topological order of the
 *       graph they form: an edge between two components goes from the lower
 *       number to the higher, so the components can be taken in order, each
 *       after every component it depends on, where edges point that way.
 *
 * @param[in]  _graph  the graph.
 * @param[out] _out    receives the partition; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out the partition, which
 *         d_graph_partition_free releases; NULL_ARGUMENT if _graph or _out is
 *         NULL; NO_MEMORY if the work cannot be allocated. On a failure,
 *         *_out is NULL.
 */
dj_container_status_t
d_graph_strong_components(
    const struct dj_graph*      _graph,
    struct dj_graph_partition** _out
);

// 3.2    Reading a partition
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief The number of components in a partition.
 *
 * @param[in] _partition  the partition.
 * @return the count; 0 if _partition is NULL, or the graph had no vertices.
 */
size_t
d_graph_partition_count(
    const struct dj_graph_partition* _partition
);

// 3.2.2
/**
 * @brief The component a vertex is in.
 *
 * @param[in]  _partition  the partition.
 * @param[in]  _vertex     the vertex, by the handle it had when the partition
 *                         was made.
 * @param[out] _out        receives its component's number; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; NO if _vertex named no vertex when the
 *         partition was made; NULL_ARGUMENT if _partition or _out is NULL.
 *         Where the code is not OK, *_out is 0.
 */
dj_container_status_t
d_graph_partition_of(
    const struct dj_graph_partition* _partition,
    struct dj_graph_vertex_id        _vertex,
    size_t*                          _out
);

// 3.2.3
/**
 * @brief The number of vertices in a component.
 *
 * @param[in]  _partition  the partition.
 * @param[in]  _component  the component's number.
 * @param[out] _out        receives its size; must not be NULL.
 * @return D_CONTAINER_STATUS_OK; INDEX_RANGE if _component is not below
 *         d_graph_partition_count; NULL_ARGUMENT if _partition or _out is
 *         NULL. Where the code is not OK, *_out is 0.
 */
dj_container_status_t
d_graph_partition_size(
    const struct dj_graph_partition* _partition,
    size_t                           _component,
    size_t*                          _out
);

// 3.2.4
/**
 * @brief The vertices in a component, in the order they were added to the
 *        graph.
 *
 * @param[in]  _partition  the partition.
 * @param[in]  _component  the component's number.
 * @param[out] _out        receives the vertices; may be NULL only where
 *                         _capacity is 0.
 * @param[in]  _capacity   the vertices _out has room for, at least the
 *                         component's size.
 * @param[out] _count      receives how many were written.
 * @return D_CONTAINER_STATUS_OK; INDEX_RANGE if _component is not below
 *         d_graph_partition_count; FULL if the component has more vertices
 *         than _capacity; NULL_ARGUMENT if _partition or _count is NULL, or
 *         _out is with a capacity. Where the code is not OK, *_count is 0.
 */
dj_container_status_t
d_graph_partition_members(
    const struct dj_graph_partition* _partition,
    size_t                           _component,
    struct dj_graph_vertex_id*       _out,
    size_t                           _capacity,
    size_t*                          _count
);

// 3.2.5
/**
 * @brief Frees a partition.
 *
 * @param[in] _partition  the partition; NULL does nothing.
 * @post _partition is invalid.
 */
void
d_graph_partition_free(
    struct dj_graph_partition* _partition
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CONTAINER_GRAPH_ALGO_H
