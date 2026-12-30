/*******************************************************************************
* djinterp [container]                                             graph_tests.h
*
* The graph family's suite in DTest's C face (modules/test/c/test_suite.h):
* graph.h's handles, lifetime, vertices, edges and walks, graph_traverse.h's
* searches, graph_algo.h's orders, cycles and components, and graph_path.h's
* shortest paths, one block each.
*   Most tests build the same small graph, d_tests_graph_weighted's: six
* vertices, 0 to 5, and six weighted edges, 0>1 (4), 0>2 (1), 2>1 (2), 1>3
* (1), 2>3 (5) and 3>4 (3), with 5 alone. Its searches, orders and paths are
* worked out by hand in the tests that read them.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURE
    -------
    1.  Codes
         1.  d_tests_graph_is
    2.  Hooks
         1.  dj_tests_graph_tally
         2.  d_tests_graph_drop
         3.  d_tests_graph_copy
    3.  Graphs
         1.  d_tests_graph_make
         2.  d_tests_graph_weighted
    4.  Search logs
         1.  D_TESTS_GRAPH_LOG_ROOM
         2.  dj_tests_graph_log
         3.  d_tests_graph_log_visitor
2.  TESTS
    -----
    1.  Handles and lifetime (graph_tests_handle.c)
    2.  Vertices (graph_tests_vertex.c)
    3.  Edges (graph_tests_edge.c)
    4.  Walks (graph_tests_walk.c)
    5.  Searches (graph_tests_traverse.c)
    6.  Orders, cycles and components (graph_tests_algo.c)
    7.  Shortest paths (graph_tests_path.c)
3.  SPEC
    ----
    1.  The blocks
         1.  dj_internal_graph_handle_rows
         2.  dj_internal_graph_vertex_rows
         3.  dj_internal_graph_edge_rows
         4.  dj_internal_graph_walk_rows
         5.  dj_internal_graph_traverse_rows
         6.  dj_internal_graph_algo_rows
         7.  dj_internal_graph_path_rows
         8.  dj_internal_graph_blocks
    2.  The provider
         1.  dj_internal_graph_module
         2.  d_tests_graph_spec
*/

#ifndef DJINTERP_TESTS_C_CONTAINER_GRAPH_TESTS_H
#define DJINTERP_TESTS_C_CONTAINER_GRAPH_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/c/container/container_codes.h"  // codes
#include "../../../../../inc/djinterp/c/container/graph/graph.h"  // graph
#include "../../../../../inc/djinterp/c/container/graph/graph_traverse.h"  // bfs
#include "../../../../../inc/djinterp/c/container/graph/graph_algo.h"  // order
#include "../../../../../inc/djinterp/c/container/graph/graph_path.h"  // paths
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

#ifndef DTEST_SPEC_MODE

// 1.1    Codes
//------------------------------------------------------------------------------
// 1.1.1
/**
 * @brief Whether a status carries a code.
 *
 * @param[in] _status  the status.
 * @param[in] _code    the code.
 * @return `true` if they match.
 */
D_STATIC_INLINE
bool
d_tests_graph_is(
    dj_container_status_t    _status,
    enum dj_container_status _code
)
{
    return (d_container_code(_status) == _code);
}

// 1.2    Hooks
//------------------------------------------------------------------------------
// 1.2.1
// dj_tests_graph_tally
//   struct: what the hooks below count: payloads dropped and copied, with the
// copy that is to fail.
struct dj_tests_graph_tally
{
    int drops;    // payloads dropped
    int copies;   // payloads copied
    int fail_at;  // the copy, counting from 1, that fails; 0 for none
    int dropped;  // the sum of the int payloads dropped
};

// 1.2.2
/**
 * @brief A drop hook: counts the drop, and adds the int payload to the sum.
 *
 * @param[in] _payload  the payload, an int.
 * @param[in] _context  the dj_tests_graph_tally.
 */
void
d_tests_graph_drop(
    void* _payload,
    void* _context
);

// 1.2.3
/**
 * @brief A copy hook: copies an int payload and counts it, failing at the
 *        tally's fail_at.
 *
 * @param[out] _destination  the copy's payload.
 * @param[in]  _source       the source's payload, an int.
 * @param[in]  _context      the dj_tests_graph_tally.
 * @return `true`; `false` at the copy that is to fail.
 */
bool
d_tests_graph_copy(
    void*       _destination,
    const void* _source,
    void*       _context
);

// 1.3    Graphs
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Makes an empty graph of a kind, with payload sizes and no hooks.
 *
 * @param[in] _flags        dj_graph_flag values, OR-ed.
 * @param[in] _vertex_size  each vertex's payload, in bytes.
 * @param[in] _edge_size    each edge's payload, in bytes.
 * @return the graph; NULL if it could not be made.
 */
struct dj_graph*
d_tests_graph_make(
    unsigned int _flags,
    size_t       _vertex_size,
    size_t       _edge_size
);

// 1.3.2
/**
 * @brief Makes the suite's directed graph: six vertices carrying 0 to 5, and
 *        edges 0>1 (4), 0>2 (1), 2>1 (2), 1>3 (1), 2>3 (5) and 3>4 (3),
 *        carrying their weights as doubles.
 *
 * @param[out] _vertices  receives the six vertices, in order.
 * @param[out] _edges     receives the six edges, in order.
 * @return the graph; NULL if it could not be made.
 */
struct dj_graph*
d_tests_graph_weighted(
    struct dj_graph_vertex_id _vertices[6],
    struct dj_graph_edge_id   _edges[6]
);

// 1.4    Search logs
//------------------------------------------------------------------------------
// 1.4.1
// D_TESTS_GRAPH_LOG_ROOM
//   constant: the characters a search log holds.
#define D_TESTS_GRAPH_LOG_ROOM 512u

// 1.4.2
// dj_tests_graph_log
//   struct: what a search told its visitor, as text: "+v@d" for a vertex
// discovered at depth d, "-v" for one finished, and "Ka>b" for an edge met
// from a to b, K its kind (T tree, B back, F forward, C cross, N non-tree),
// separated by spaces; and the call after which the visitor ends the search.
struct dj_tests_graph_log
{
    char   text[D_TESTS_GRAPH_LOG_ROOM];  // the log
    size_t length;                         // its characters
    size_t calls;                          // the calls the visitor took
    size_t stop_after;                     // the call that ends the search;
                                           // 0 for none
};

// 1.4.3
/**
 * @brief A visitor over a log: its three calls, each appending to the log.
 *
 * @param[in,out] _log  the log, emptied.
 * @return the visitor.
 */
struct dj_graph_visitor
d_tests_graph_log_visitor(
    struct dj_tests_graph_log* _log
);

#endif  // DTEST_SPEC_MODE


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Handles and lifetime (graph_tests_handle.c)
//------------------------------------------------------------------------------
bool
d_tests_graph_handle_none(void);

bool
d_tests_graph_handle_options(void);

bool
d_tests_graph_handle_properties(void);

bool
d_tests_graph_handle_hooks(void);

bool
d_tests_graph_handle_copy(void);

bool
d_tests_graph_handle_reserve(void);

// 2.2    Vertices (graph_tests_vertex.c)
//------------------------------------------------------------------------------
bool
d_tests_graph_vertex_add(void);

bool
d_tests_graph_vertex_remove(void);

bool
d_tests_graph_vertex_data(void);

bool
d_tests_graph_vertex_index(void);

bool
d_tests_graph_vertex_degree(void);

bool
d_tests_graph_vertex_find(void);

// 2.3    Edges (graph_tests_edge.c)
//------------------------------------------------------------------------------
bool
d_tests_graph_edge_add(void);

bool
d_tests_graph_edge_kinds(void);

bool
d_tests_graph_edge_acyclic(void);

bool
d_tests_graph_edge_lookup(void);

bool
d_tests_graph_edge_data(void);

bool
d_tests_graph_edge_labels(void);

bool
d_tests_graph_edge_reconnect(void);

bool
d_tests_graph_edge_reverse(void);

// 2.4    Walks (graph_tests_walk.c)
//------------------------------------------------------------------------------
bool
d_tests_graph_walk_vertices(void);

bool
d_tests_graph_walk_edges(void);

bool
d_tests_graph_walk_directed(void);

bool
d_tests_graph_walk_undirected(void);

// 2.5    Searches (graph_tests_traverse.c)
//------------------------------------------------------------------------------
bool
d_tests_graph_traverse_bfs(void);

bool
d_tests_graph_traverse_dfs(void);

bool
d_tests_graph_traverse_both(void);

bool
d_tests_graph_traverse_all(void);

bool
d_tests_graph_traverse_errors(void);

bool
d_tests_graph_traverse_reach(void);

// 2.6    Orders, cycles and components (graph_tests_algo.c)
//------------------------------------------------------------------------------
bool
d_tests_graph_algo_order(void);

bool
d_tests_graph_algo_acyclic(void);

bool
d_tests_graph_algo_cycle(void);

bool
d_tests_graph_algo_components(void);

bool
d_tests_graph_algo_strong(void);

// 2.7    Shortest paths (graph_tests_path.c)
//------------------------------------------------------------------------------
bool
d_tests_graph_path_weights(void);

bool
d_tests_graph_path_bfs(void);

bool
d_tests_graph_path_dijkstra(void);

bool
d_tests_graph_path_bellman_ford(void);

bool
d_tests_graph_path_dag(void);

bool
d_tests_graph_path_readers(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 3.1    The blocks
//------------------------------------------------------------------------------
// 3.1.1
// dj_internal_graph_handle_rows
//   constant: the handles block's rows.
static const struct dj_test_case_spec dj_internal_graph_handle_rows[] =
{
    D_TEST_CASE(d_tests_graph_handle_none,
                "the handle of generation 0 names nothing; equal is exact"),
    D_TEST_CASE(d_tests_graph_handle_options,
                "the defaults; new refuses NULL, bad flags and huge payloads"),
    D_TEST_CASE(d_tests_graph_handle_properties,
                "flags, kind, emptiness, counts, bounds and sizes, NULL too"),
    D_TEST_CASE(d_tests_graph_handle_hooks,
                "removing, setting, clearing and freeing drop each payload"),
    D_TEST_CASE(d_tests_graph_handle_copy,
                "a copy keeps handles and order; a failed copy hook undoes"),
    D_TEST_CASE(d_tests_graph_handle_reserve,
                "reserve makes room, refuses past the limits, keeps handles")
};

// 3.1.2
// dj_internal_graph_vertex_rows
//   constant: the vertices block's rows.
static const struct dj_test_case_spec dj_internal_graph_vertex_rows[] =
{
    D_TEST_CASE(d_tests_graph_vertex_add,
                "a payload is copied, or zero-filled; a new vertex is last"),
    D_TEST_CASE(d_tests_graph_vertex_remove,
                "a vertex goes with its edges; its handle never names again"),
    D_TEST_CASE(d_tests_graph_vertex_data,
                "payloads read, written and held still while the graph grows"),
    D_TEST_CASE(d_tests_graph_vertex_index,
                "a slot gives its vertex, NO when free, INDEX_RANGE past it"),
    D_TEST_CASE(d_tests_graph_vertex_degree,
                "degrees each way; a self-loop counts twice in the degree"),
    D_TEST_CASE(d_tests_graph_vertex_find,
                "find gives the first vertex a test accepts, in order")
};

// 3.1.3
// dj_internal_graph_edge_rows
//   constant: the edges block's rows.
static const struct dj_test_case_spec dj_internal_graph_edge_rows[] =
{
    D_TEST_CASE(d_tests_graph_edge_add,
                "an edge keeps its endpoints and payload; stale ends refused"),
    D_TEST_CASE(d_tests_graph_edge_kinds,
                "self-loops and second edges as the graph's flags allow"),
    D_TEST_CASE(d_tests_graph_edge_acyclic,
                "an acyclic graph refuses every edge that would close a cycle"),
    D_TEST_CASE(d_tests_graph_edge_lookup,
                "find, has, count and opposite, either way when undirected"),
    D_TEST_CASE(d_tests_graph_edge_data,
                "edge payloads read and written; a removed edge drops its own"),
    D_TEST_CASE(d_tests_graph_edge_labels,
                "find_out_edge follows a labelled transition, as a DAFSA does"),
    D_TEST_CASE(d_tests_graph_edge_reconnect,
                "an edge moves, keeping handle and payload, or is refused"),
    D_TEST_CASE(d_tests_graph_edge_reverse,
                "a directed edge turns around, or is refused unchanged")
};

// 3.1.4
// dj_internal_graph_walk_rows
//   constant: the walks block's rows.
static const struct dj_test_case_spec dj_internal_graph_walk_rows[] =
{
    D_TEST_CASE(d_tests_graph_walk_vertices,
                "vertices in the order added, both ways, past removals"),
    D_TEST_CASE(d_tests_graph_walk_edges,
                "edges in the order added, both ways, past removals"),
    D_TEST_CASE(d_tests_graph_walk_directed,
                "out- and in-walks, and a cursor the walk does not give"),
    D_TEST_CASE(d_tests_graph_walk_undirected,
                "an undirected walk gives each edge at a vertex once")
};

// 3.1.5
// dj_internal_graph_traverse_rows
//   constant: the searches block's rows.
static const struct dj_test_case_spec dj_internal_graph_traverse_rows[] =
{
    D_TEST_CASE(d_tests_graph_traverse_bfs,
                "breadth-first: depths, tree and non-tree edges, in order"),
    D_TEST_CASE(d_tests_graph_traverse_dfs,
                "depth-first: tree, back, forward and cross edges, out and in"),
    D_TEST_CASE(d_tests_graph_traverse_both,
                "searching both ways meets each edge once"),
    D_TEST_CASE(d_tests_graph_traverse_all,
                "the whole graph, each search rooted at depth 0, and stopped"),
    D_TEST_CASE(d_tests_graph_traverse_errors,
                "NULL, a stale source and a bad direction are refused"),
    D_TEST_CASE(d_tests_graph_traverse_reach,
                "is_reachable and reachable, each way, and their capacity")
};

// 3.1.6
// dj_internal_graph_algo_rows
//   constant: the algorithms block's rows.
static const struct dj_test_case_spec dj_internal_graph_algo_rows[] =
{
    D_TEST_CASE(d_tests_graph_algo_order,
                "a topological order, the soonest free first; cycles refused"),
    D_TEST_CASE(d_tests_graph_algo_acyclic,
                "cycles directed and undirected, loops and parallels too"),
    D_TEST_CASE(d_tests_graph_algo_cycle,
                "find_cycle gives a closed run of edges, or NO"),
    D_TEST_CASE(d_tests_graph_algo_components,
                "connected components numbered by first vertex, and read"),
    D_TEST_CASE(d_tests_graph_algo_strong,
                "strong components, numbered so every edge between leads up")
};

// 3.1.7
// dj_internal_graph_path_rows
//   constant: the paths block's rows.
static const struct dj_test_case_spec dj_internal_graph_path_rows[] =
{
    D_TEST_CASE(d_tests_graph_path_weights,
                "the unit weight, and a double read from any payload"),
    D_TEST_CASE(d_tests_graph_path_bfs,
                "paths of fewest edges"),
    D_TEST_CASE(d_tests_graph_path_dijkstra,
                "lightest paths, ties to the first found; bad weights refused"),
    D_TEST_CASE(d_tests_graph_path_bellman_ford,
                "negative weights, and the negative cycles the source reaches"),
    D_TEST_CASE(d_tests_graph_path_dag,
                "one pass in topological order, either sign; cycles refused"),
    D_TEST_CASE(d_tests_graph_path_readers,
                "distances, hops, edges and paths, for the vertices then")
};

// 3.1.8
// dj_internal_graph_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_graph_blocks[] =
{
    { "handle",
      "graph.h's handles, options, properties and lifetime",
      dj_internal_graph_handle_rows,
      sizeof(dj_internal_graph_handle_rows) /
          sizeof(dj_internal_graph_handle_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "vertex",
      "graph.h's vertices",
      dj_internal_graph_vertex_rows,
      sizeof(dj_internal_graph_vertex_rows) /
          sizeof(dj_internal_graph_vertex_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "edge",
      "graph.h's edges",
      dj_internal_graph_edge_rows,
      sizeof(dj_internal_graph_edge_rows) /
          sizeof(dj_internal_graph_edge_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "walk",
      "graph.h's iteration",
      dj_internal_graph_walk_rows,
      sizeof(dj_internal_graph_walk_rows) /
          sizeof(dj_internal_graph_walk_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "traverse",
      "graph_traverse.h's searches and reachability",
      dj_internal_graph_traverse_rows,
      sizeof(dj_internal_graph_traverse_rows) /
          sizeof(dj_internal_graph_traverse_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "algo",
      "graph_algo.h's orders, cycles and components",
      dj_internal_graph_algo_rows,
      sizeof(dj_internal_graph_algo_rows) /
          sizeof(dj_internal_graph_algo_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL },
    { "path",
      "graph_path.h's shortest paths",
      dj_internal_graph_path_rows,
      sizeof(dj_internal_graph_path_rows) /
          sizeof(dj_internal_graph_path_rows[0]),
      NULL,
      NULL,
      NULL,
      NULL,
      NULL }
};

// 3.2    The provider
//------------------------------------------------------------------------------
// 3.2.1
// dj_internal_graph_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_graph_module =
{
    "graph",
    "c/container/graph: the graph, its searches, algorithms and paths",
    dj_internal_graph_blocks,
    sizeof(dj_internal_graph_blocks) / sizeof(dj_internal_graph_blocks[0]),
    NULL,
    NULL,
    NULL
};

// 3.2.2
/**
 * @brief The suite's provider.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_graph_spec(void)
{
    return &dj_internal_graph_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_CONTAINER_GRAPH_TESTS_H
