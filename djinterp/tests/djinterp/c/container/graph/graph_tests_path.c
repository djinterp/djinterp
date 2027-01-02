/*******************************************************************************
* djinterp [container]                                        graph_tests_path.c
*
* The graph suite, block "path": graph_path.h's weights, its four searches
* and their refusals, and the readers of the paths they make, over the
* suite's graph and a small one with a negative weight.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_tests_path.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.28
*******************************************************************************/

#include "./graph_tests.h"  // corresponding header

// std
#include <string.h>  // memcpy


/**
 * @brief Makes a small directed graph with one negative weight: edges 0>1
 *        (4), 0>2 (5) and 2>1 (-3), so the path to 1 through 2 is lighter.
 *
 * @param[out] _vertices  receives the three vertices.
 * @param[out] _edges     receives the three edges.
 * @return the graph; NULL if it could not be made.
 */
static
struct dj_graph*
d_tests_graph_path_negative(
    struct dj_graph_vertex_id _vertices[3],
    struct dj_graph_edge_id   _edges[3]
)
{
    static const int    from[3]   = { 0, 0, 2 };
    static const int    to[3]     = { 1, 2, 1 };
    static const double weight[3] = { 4.0, 5.0, -3.0 };
    struct dj_graph* graph = d_tests_graph_make(D_GRAPH_FLAG_DIRECTED,
                                                0u,
                                                sizeof(double));
    bool             made  = (graph != NULL);

    // three vertices, then the three edges, while each is made
    for (int at = 0;
         ( (made) &&
           (at < 3) );
         ++at)
    {
        made = d_container_ok(d_graph_add_vertex(graph,
                                                 NULL,
                                                 &_vertices[at]));
    }

    for (int at = 0;
         ( (made) &&
           (at < 3) );
         ++at)
    {
        made = d_container_ok(d_graph_add_edge(graph,
                                               _vertices[from[at]],
                                               _vertices[to[at]],
                                               &weight[at],
                                               &_edges[at]));
    }

    // a graph half made is none
    if (!made)
    {
        d_graph_free(graph);

        return NULL;
    }

    return graph;
}

/*
d_tests_graph_path_weights
  The ready-made weights.
  Tests the following:
  - the unit weight is 1 whatever the edge
  - the double weight reads a payload at any alignment, and is NaN without
    one
*/
bool
d_tests_graph_path_weights(void)
{
    const struct dj_graph_edge_id none    = d_graph_edge_none();
    const double                  missing = d_graph_weight_double(NULL,
                                                                  none,
                                                                  NULL,
                                                                  NULL);

    D_TEST_REQUIRE(d_graph_weight_unit(NULL,
                                       none,
                                       NULL,
                                       NULL) == 1.0);
    D_TEST_REQUIRE(missing != missing);

    // a payload one byte off a double's alignment
    unsigned char bytes[sizeof(double) + 1u] = { 0u };
    const double  stored                     = 2.75;

    memcpy(&bytes[1],
           &stored,
           sizeof(double));
    D_TEST_REQUIRE(d_graph_weight_double(NULL,
                                         none,
                                         &bytes[1],
                                         NULL) == 2.75);

    return true;
}

/*
d_tests_graph_path_bfs
  Paths of fewest edges.
  Tests the following:
  - each distance is an edge count: 4 is three edges from 0, by 0 1 3 4
  - 5, alone, is not reached
*/
bool
d_tests_graph_path_bfs(void)
{
    struct dj_graph_vertex_id v[6]     = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]     = { { 0u, 0u } };
    struct dj_graph*          graph    = d_tests_graph_weighted(v,
                                                                e);
    struct dj_graph_paths*    paths    = NULL;
    struct dj_graph_vertex_id route[6] = { { 0u, 0u } };
    double                    distance = 0.0;
    size_t                    count    = 0u;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_bfs(graph,
                                                      v[0],
                                                      D_GRAPH_DIRECTION_OUT,
                                                      &paths),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_distance(paths,
                                                         v[4],
                                                         &distance)));
    D_TEST_REQUIRE(distance == 3.0);
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_vertices(paths,
                                                         v[4],
                                                         route,
                                                         6u,
                                                         &count)));
    D_TEST_REQUIRE(count == 4u);
    D_TEST_REQUIRE( (d_graph_vertex_equal(route[1],
                                          v[1])) &&
                    (d_graph_vertex_equal(route[2],
                                          v[3])) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_reached(paths,
                                                          v[5]),
                                    D_CONTAINER_STATUS_NO));
    d_graph_paths_free(paths);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_bfs(graph,
                                                      v[0],
                                                      D_GRAPH_DIRECTION_OUT,
                                                      NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_path_dijkstra
  Lightest paths, by Dijkstra's algorithm.
  Tests the following:
  - 4 is 7 from 0, by 0 2 1 3 4, along the edges; and 0 is 7 from 4 against
    them
  - of two paths equally light, the one found first is kept
  - a negative weight, a NaN, a NULL weight, a stale source and a bad
    direction are refused, with no paths made
*/
bool
d_tests_graph_path_dijkstra(void)
{
    struct dj_graph_vertex_id v[6]        = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]        = { { 0u, 0u } };
    struct dj_graph*          graph       = d_tests_graph_weighted(v,
                                                                   e);
    struct dj_graph_paths*    paths       = NULL;
    struct dj_graph_vertex_id route[6]    = { { 0u, 0u } };
    struct dj_graph_edge_id   arrival     = d_graph_edge_none();
    double                    distance    = 0.0;
    size_t                    count       = 0u;
    const size_t              expected[5] = { 0u, 2u, 1u, 3u, 4u };

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_paths_dijkstra(graph,
                                                v[0],
                                                D_GRAPH_DIRECTION_OUT,
                                                d_graph_weight_double,
                                                NULL,
                                                &paths),
                         D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_distance(paths,
                                                         v[4],
                                                         &distance)));
    D_TEST_REQUIRE(distance == 7.0);
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_vertices(paths,
                                                         v[4],
                                                         route,
                                                         6u,
                                                         &count)));
    D_TEST_REQUIRE(count == 5u);

    // each vertex of the path
    for (size_t at = 0u; at < 5u; ++at)
    {
        D_TEST_REQUIRE(d_graph_vertex_equal(route[at],
                                            v[expected[at]]));
    }

    d_graph_paths_free(paths);
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_dijkstra(graph,
                                                         v[4],
                                                         D_GRAPH_DIRECTION_IN,
                                                         d_graph_weight_double,
                                                         NULL,
                                                         &paths)));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_distance(paths,
                                                         v[0],
                                                         &distance)));
    D_TEST_REQUIRE(distance == 7.0);
    d_graph_paths_free(paths);

    // 2>3 at 3 makes 0 2 3 as light as 0 2 1 3, and it is found first
    const double three = 3.0;

    D_TEST_REQUIRE(d_container_ok(d_graph_edge_set(graph,
                                                   e[4],
                                                   &three)));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_dijkstra(graph,
                                                         v[0],
                                                         D_GRAPH_DIRECTION_OUT,
                                                         d_graph_weight_double,
                                                         NULL,
                                                         &paths)));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_edge_to(paths,
                                                        v[3],
                                                        &arrival)));
    D_TEST_REQUIRE(d_graph_edge_equal(arrival,
                                      e[4]));
    d_graph_paths_free(paths);

    // a negative weight breaks the promise
    const double below = -1.0;

    D_TEST_REQUIRE(d_container_ok(d_graph_edge_set(graph,
                                                   e[5],
                                                   &below)));
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_paths_dijkstra(graph,
                                                v[0],
                                                D_GRAPH_DIRECTION_OUT,
                                                d_graph_weight_double,
                                                NULL,
                                                &paths),
                         D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(paths == NULL);
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_paths_dijkstra(graph,
                                                v[0],
                                                D_GRAPH_DIRECTION_OUT,
                                                NULL,
                                                NULL,
                                                &paths),
                         D_CONTAINER_STATUS_NULL_ARGUMENT));
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_paths_dijkstra(graph,
                                                v[0],
                                                (enum dj_graph_direction)9,
                                                d_graph_weight_double,
                                                NULL,
                                                &paths),
                         D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[5])));
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_paths_dijkstra(graph,
                                                v[5],
                                                D_GRAPH_DIRECTION_OUT,
                                                d_graph_weight_double,
                                                NULL,
                                                &paths),
                         D_CONTAINER_STATUS_INDEX_RANGE));
    d_graph_free(graph);

    // edges without payloads weigh NaN, which is refused
    graph = d_tests_graph_make(D_GRAPH_FLAG_DIRECTED,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &v[0])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &v[1])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e[0])));
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_paths_dijkstra(graph,
                                                v[0],
                                                D_GRAPH_DIRECTION_OUT,
                                                d_graph_weight_double,
                                                NULL,
                                                &paths),
                         D_CONTAINER_STATUS_INVALID_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_path_bellman_ford
  Lightest paths with negative weights.
  Tests the following:
  - 1 is 2 from 0, through 2, along the negative edge
  - a negative cycle the source reaches is CYCLE, with no paths made
  - one it does not reach is no matter
*/
bool
d_tests_graph_path_bellman_ford(void)
{
    struct dj_graph_vertex_id v[5]     = { { 0u, 0u } };
    struct dj_graph_edge_id   e[5]     = { { 0u, 0u } };
    struct dj_graph*          graph    = d_tests_graph_path_negative(v,
                                                                     e);
    struct dj_graph_paths*    paths    = NULL;
    struct dj_graph_edge_id   arrival  = d_graph_edge_none();
    double                    distance = 0.0;
    const double              one      = 1.0;
    const double              loss     = -5.0;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_paths_bellman_ford(graph,
                                                    v[0],
                                                    D_GRAPH_DIRECTION_OUT,
                                                    d_graph_weight_double,
                                                    NULL,
                                                    &paths),
                         D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_distance(paths,
                                                         v[1],
                                                         &distance)));
    D_TEST_REQUIRE(distance == 2.0);
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_edge_to(paths,
                                                        v[1],
                                                        &arrival)));
    D_TEST_REQUIRE(d_graph_edge_equal(arrival,
                                      e[2]));
    d_graph_paths_free(paths);
    paths = NULL;

    // a negative cycle 3>4>3 the source does not reach
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &v[3])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &v[4])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[3],
                                                   v[4],
                                                   &one,
                                                   &e[3])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[4],
                                                   v[3],
                                                   &loss,
                                                   &e[4])));
    D_TEST_REQUIRE(
        d_container_ok(d_graph_paths_bellman_ford(graph,
                                                  v[0],
                                                  D_GRAPH_DIRECTION_OUT,
                                                  d_graph_weight_double,
                                                  NULL,
                                                  &paths)));
    d_graph_paths_free(paths);
    paths = NULL;

    // and one it does: 1>2 at 1 with 2>1 at -3
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[1],
                                                   v[2],
                                                   &one,
                                                   &arrival)));
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_paths_bellman_ford(graph,
                                                    v[0],
                                                    D_GRAPH_DIRECTION_OUT,
                                                    d_graph_weight_double,
                                                    NULL,
                                                    &paths),
                         D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(paths == NULL);
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_path_dag
  Lightest paths in a graph without cycles.
  Tests the following:
  - one pass gives 2 for 1 in the negative graph, and 7 for 4 in the suite's
    graph, along the edges and against them
  - a cycle the source reaches is CYCLE; both ways and an undirected graph
    are INVALID_ARGUMENT
*/
bool
d_tests_graph_path_dag(void)
{
    struct dj_graph_vertex_id v[6]     = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]     = { { 0u, 0u } };
    struct dj_graph*          graph    = d_tests_graph_path_negative(v,
                                                                     e);
    struct dj_graph_paths*    paths    = NULL;
    struct dj_graph_edge_id   back     = d_graph_edge_none();
    double                    distance = 0.0;
    const double              weight   = 1.0;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_dag(graph,
                                                      v[0],
                                                      D_GRAPH_DIRECTION_OUT,
                                                      d_graph_weight_double,
                                                      NULL,
                                                      &paths),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_distance(paths,
                                                         v[1],
                                                         &distance)));
    D_TEST_REQUIRE(distance == 2.0);
    d_graph_paths_free(paths);
    d_graph_free(graph);

    graph = d_tests_graph_weighted(v,
                                   e);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_dag(graph,
                                                    v[4],
                                                    D_GRAPH_DIRECTION_IN,
                                                    d_graph_weight_double,
                                                    NULL,
                                                    &paths)));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_distance(paths,
                                                         v[0],
                                                         &distance)));
    D_TEST_REQUIRE(distance == 7.0);
    d_graph_paths_free(paths);
    paths = NULL;
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_dag(graph,
                                                      v[0],
                                                      D_GRAPH_DIRECTION_BOTH,
                                                      d_graph_weight_double,
                                                      NULL,
                                                      &paths),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[4],
                                                   v[2],
                                                   &weight,
                                                   &back)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_dag(graph,
                                                      v[0],
                                                      D_GRAPH_DIRECTION_OUT,
                                                      d_graph_weight_double,
                                                      NULL,
                                                      &paths),
                                    D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(paths == NULL);

    // a source that reaches no cycle is fine
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_dag(graph,
                                                    v[5],
                                                    D_GRAPH_DIRECTION_OUT,
                                                    d_graph_weight_double,
                                                    NULL,
                                                    &paths)));
    d_graph_paths_free(paths);
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED,
                               0u,
                               sizeof(double));
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &v[0])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_dag(graph,
                                                      v[0],
                                                      D_GRAPH_DIRECTION_OUT,
                                                      d_graph_weight_double,
                                                      NULL,
                                                      &paths),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_path_readers
  Reading paths.
  Tests the following:
  - the source; the source is reached, at 0, by no edge
  - a vertex not reached is NO for every reader, with its out-parameter
    cleared
  - hops, the arriving edge, and the path as edges, or FULL with too little
    room
  - a vertex removed later is still read; one added later in a reused slot
    is not reached
*/
bool
d_tests_graph_path_readers(void)
{
    struct dj_graph_vertex_id v[6]     = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]     = { { 0u, 0u } };
    struct dj_graph*          graph    = d_tests_graph_weighted(v,
                                                                e);
    struct dj_graph_paths*    paths    = NULL;
    struct dj_graph_edge_id   route[6] = { { 0u, 0u } };
    struct dj_graph_edge_id   arrival  = d_graph_edge_none();
    struct dj_graph_vertex_id later    = d_graph_vertex_none();
    double                    distance = 9.0;
    size_t                    count    = 9u;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_dijkstra(graph,
                                                         v[0],
                                                         D_GRAPH_DIRECTION_OUT,
                                                         d_graph_weight_double,
                                                         NULL,
                                                         &paths)));
    D_TEST_REQUIRE(d_graph_vertex_equal(d_graph_paths_source(paths),
                                        v[0]));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_reached(paths,
                                                          v[0]),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_distance(paths,
                                                         v[0],
                                                         &distance)));
    D_TEST_REQUIRE(distance == 0.0);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_edge_to(paths,
                                                          v[0],
                                                          &arrival),
                                    D_CONTAINER_STATUS_NO));

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_distance(paths,
                                                           v[5],
                                                           &distance),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(distance == 0.0);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_hops(paths,
                                                       v[5],
                                                       &count),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(count == 0u);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_path(paths,
                                                       v[5],
                                                       route,
                                                       6u,
                                                       &count),
                                    D_CONTAINER_STATUS_NO));

    D_TEST_REQUIRE(d_container_ok(d_graph_paths_hops(paths,
                                                     v[4],
                                                     &count)));
    D_TEST_REQUIRE(count == 4u);
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_edge_to(paths,
                                                        v[4],
                                                        &arrival)));
    D_TEST_REQUIRE(d_graph_edge_equal(arrival,
                                      e[5]));
    D_TEST_REQUIRE(d_container_ok(d_graph_paths_path(paths,
                                                     v[4],
                                                     route,
                                                     6u,
                                                     &count)));
    D_TEST_REQUIRE(count == 4u);
    D_TEST_REQUIRE( (d_graph_edge_equal(route[0],
                                        e[1]))  &&
                    (d_graph_edge_equal(route[1],
                                        e[2]))  &&
                    (d_graph_edge_equal(route[2],
                                        e[3]))  &&
                    (d_graph_edge_equal(route[3],
                                        e[5])) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_path(paths,
                                                       v[4],
                                                       route,
                                                       3u,
                                                       &count),
                                    D_CONTAINER_STATUS_FULL));
    D_TEST_REQUIRE(count == 0u);

    // the paths remember the graph as it was
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[3])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &later)));
    D_TEST_REQUIRE(later.index == v[3].index);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_reached(paths,
                                                          v[3]),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_reached(paths,
                                                          later),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_paths_reached(NULL,
                                                          later),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    D_TEST_REQUIRE(d_graph_vertex_is_none(d_graph_paths_source(NULL)));
    d_graph_paths_free(paths);
    d_graph_paths_free(NULL);
    d_graph_free(graph);

    return true;
}
