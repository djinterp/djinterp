/*******************************************************************************
* djinterp [container]                                        graph_tests_algo.c
*
* The graph suite, block "algo": graph_algo.h's topological order, its
* cycle tests and finder, and its connected and strong components, over the
* suite's graph and graphs made for each case.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_tests_algo.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.30
*******************************************************************************/

#include "./graph_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL


/**
 * @brief Adds an edge, without a payload, closing the suite graph's cycle
 *        1>3>4>2>1: 4>2.
 *
 * @param[in,out] _graph     the suite's graph.
 * @param[in]     _vertices  its vertices.
 * @param[out]    _edge      receives the edge.
 * @return `true` if it was added.
 */
static
bool
d_tests_graph_algo_close(
    struct dj_graph*                _graph,
    const struct dj_graph_vertex_id _vertices[6],
    struct dj_graph_edge_id*        _edge
)
{
    const double weight = -10.0;

    return d_container_ok(d_graph_add_edge(_graph,
                                           _vertices[4],
                                           _vertices[2],
                                           &weight,
                                           _edge));
}

/*
d_tests_graph_algo_order
  Topological order.
  Tests the following:
  - the suite's graph orders as 0 5 2 1 3 4: the vertices free soonest
    first, in the order added
  - too little room is FULL, an undirected graph INVALID_ARGUMENT, a cycle
    CYCLE, each with a count of 0
  - an empty graph has an empty order
*/
bool
d_tests_graph_algo_order(void)
{
    struct dj_graph_vertex_id v[6]        = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]        = { { 0u, 0u } };
    struct dj_graph*          graph       = d_tests_graph_weighted(v,
                                                                   e);
    struct dj_graph_vertex_id order[6]    = { { 0u, 0u } };
    struct dj_graph_edge_id   back        = d_graph_edge_none();
    size_t                    count       = 99u;
    const size_t              expected[6] = { 0u, 5u, 2u, 1u, 3u, 4u };

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_topological_sort(graph,
                                                             order,
                                                             6u,
                                                             &count),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(count == 6u);

    // each place of the order
    for (size_t at = 0u; at < 6u; ++at)
    {
        D_TEST_REQUIRE(d_graph_vertex_equal(order[at],
                                            v[expected[at]]));
    }

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_topological_sort(graph,
                                                             order,
                                                             5u,
                                                             &count),
                                    D_CONTAINER_STATUS_FULL));
    D_TEST_REQUIRE(count == 0u);
    D_TEST_REQUIRE(d_tests_graph_algo_close(graph,
                                            v,
                                            &back));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_topological_sort(graph,
                                                             order,
                                                             6u,
                                                             &count),
                                    D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(count == 0u);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_topological_sort(graph,
                                                             order,
                                                             6u,
                                                             NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_topological_sort(graph,
                                                             order,
                                                             6u,
                                                             &count),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_DIRECTED,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_topological_sort(graph,
                                                             NULL,
                                                             0u,
                                                             &count),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(count == 0u);
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_algo_acyclic
  Cycle tests.
  Tests the following:
  - the suite's graph has no cycle, and has one once 4>2 is added
  - an undirected path has none; closing it, a self-loop, or two parallel
    edges each make one
*/
bool
d_tests_graph_algo_acyclic(void)
{
    struct dj_graph_vertex_id v[6]  = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]  = { { 0u, 0u } };
    struct dj_graph*          graph = d_tests_graph_weighted(v,
                                                             e);
    struct dj_graph_edge_id   extra = d_graph_edge_none();

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_acyclic(graph),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_tests_graph_algo_close(graph,
                                            v,
                                            &extra));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_acyclic(graph),
                                    D_CONTAINER_STATUS_NO));
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED |
                                   D_GRAPH_FLAG_PARALLEL |
                                   D_GRAPH_FLAG_LOOPS,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);

    // three vertices joined as a path
    for (size_t at = 0u; at < 3u; ++at)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         NULL,
                                                         &v[at])));
    }

    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &extra)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[2],
                                                   v[1],
                                                   NULL,
                                                   &extra)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_acyclic(graph),
                                    D_CONTAINER_STATUS_OK));

    // a parallel edge is a cycle of two
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[1],
                                                   v[2],
                                                   NULL,
                                                   &extra)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_acyclic(graph),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_edge(graph,
                                                      extra)));

    // a self-loop is a cycle of one
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[0],
                                                   NULL,
                                                   &extra)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_acyclic(graph),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_edge(graph,
                                                      extra)));

    // closing the path is a cycle of three
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[2],
                                                   v[0],
                                                   NULL,
                                                   &extra)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_acyclic(graph),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_acyclic(NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_algo_cycle
  Finding a cycle.
  Tests the following:
  - an acyclic graph is NO, with a count of 0
  - with 4>2 added the cycle is 1>3, 3>4, 4>2, 2>1: the tree edges from the
    ancestor down, then the back edge
  - too little room is FULL; a self-loop is a cycle of one edge
*/
bool
d_tests_graph_algo_cycle(void)
{
    struct dj_graph_vertex_id v[6]     = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]     = { { 0u, 0u } };
    struct dj_graph*          graph    = d_tests_graph_weighted(v,
                                                                e);
    struct dj_graph_edge_id   back     = d_graph_edge_none();
    struct dj_graph_edge_id   cycle[6] = { { 0u, 0u } };
    size_t                    count    = 99u;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_cycle(graph,
                                                       cycle,
                                                       6u,
                                                       &count),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(count == 0u);
    D_TEST_REQUIRE(d_tests_graph_algo_close(graph,
                                            v,
                                            &back));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_cycle(graph,
                                                       cycle,
                                                       6u,
                                                       &count),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(count == 4u);
    D_TEST_REQUIRE( (d_graph_edge_equal(cycle[0],
                                        e[3]))  &&
                    (d_graph_edge_equal(cycle[1],
                                        e[5]))  &&
                    (d_graph_edge_equal(cycle[2],
                                        back))  &&
                    (d_graph_edge_equal(cycle[3],
                                        e[2])) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_cycle(graph,
                                                       cycle,
                                                       3u,
                                                       &count),
                                    D_CONTAINER_STATUS_FULL));
    D_TEST_REQUIRE(count == 0u);
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_LOOPS,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &v[0])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[0],
                                                   NULL,
                                                   &back)));
    D_TEST_REQUIRE(d_container_ok(d_graph_find_cycle(graph,
                                                     cycle,
                                                     6u,
                                                     &count)));
    D_TEST_REQUIRE(count == 1u);
    D_TEST_REQUIRE(d_graph_edge_equal(cycle[0],
                                      back));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_algo_components
  Connected components.
  Tests the following:
  - the suite's graph is two: 0 to 4, numbered 0, and 5, numbered 1
  - each component's size and members, in the order added; a number past
    the count is INDEX_RANGE, too little room FULL
  - a vertex removed later keeps its component; one added later in a reused
    slot has none
*/
bool
d_tests_graph_algo_components(void)
{
    struct dj_graph_vertex_id  v[6]       = { { 0u, 0u } };
    struct dj_graph_edge_id    e[6]       = { { 0u, 0u } };
    struct dj_graph*           graph      = d_tests_graph_weighted(v,
                                                                   e);
    struct dj_graph_partition* partition  = NULL;
    struct dj_graph_vertex_id  members[6] = { { 0u, 0u } };
    struct dj_graph_vertex_id  later      = d_graph_vertex_none();
    size_t                     number     = 99u;
    size_t                     count      = 99u;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_connected_components(graph,
                                                                 &partition),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_graph_partition_count(partition) == 2u);
    D_TEST_REQUIRE(d_container_ok(d_graph_partition_of(partition,
                                                       v[3],
                                                       &number)));
    D_TEST_REQUIRE(number == 0u);
    D_TEST_REQUIRE(d_container_ok(d_graph_partition_of(partition,
                                                       v[5],
                                                       &number)));
    D_TEST_REQUIRE(number == 1u);
    D_TEST_REQUIRE(d_container_ok(d_graph_partition_size(partition,
                                                         0u,
                                                         &count)));
    D_TEST_REQUIRE(count == 5u);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_partition_size(partition,
                                                           2u,
                                                           &count),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    D_TEST_REQUIRE(count == 0u);
    D_TEST_REQUIRE(d_container_ok(d_graph_partition_members(partition,
                                                            0u,
                                                            members,
                                                            6u,
                                                            &count)));
    D_TEST_REQUIRE(count == 5u);

    // each member, in the order added
    for (size_t at = 0u; at < 5u; ++at)
    {
        D_TEST_REQUIRE(d_graph_vertex_equal(members[at],
                                            v[at]));
    }

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_partition_members(partition,
                                                              0u,
                                                              members,
                                                              4u,
                                                              &count),
                                    D_CONTAINER_STATUS_FULL));
    D_TEST_REQUIRE(count == 0u);

    // the partition remembers the graph as it was
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[5])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &later)));
    D_TEST_REQUIRE(later.index == v[5].index);
    D_TEST_REQUIRE(d_container_ok(d_graph_partition_of(partition,
                                                       v[5],
                                                       &number)));
    D_TEST_REQUIRE(number == 1u);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_partition_of(partition,
                                                         later,
                                                         &number),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_partition_of(NULL,
                                                         later,
                                                         &number),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_partition_free(partition);
    d_graph_partition_free(NULL);
    D_TEST_REQUIRE(d_graph_partition_count(NULL) == 0u);
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_algo_strong
  Strong components.
  Tests the following:
  - with 4>2 added the suite's graph has three: 5, then 0, then 1 to 4,
    numbered so that every edge between two leads to the higher
  - in an undirected graph the strong components are the connected ones
*/
bool
d_tests_graph_algo_strong(void)
{
    struct dj_graph_vertex_id  v[6]      = { { 0u, 0u } };
    struct dj_graph_edge_id    e[6]      = { { 0u, 0u } };
    struct dj_graph*           graph     = d_tests_graph_weighted(v,
                                                                  e);
    struct dj_graph_partition* partition = NULL;
    struct dj_graph_edge_id    back      = d_graph_edge_none();
    size_t                     number[6] = { 9u, 9u, 9u, 9u, 9u, 9u };

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_algo_close(graph,
                                            v,
                                            &back));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_strong_components(graph,
                                                              &partition),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_graph_partition_count(partition) == 3u);

    // each vertex's component
    for (size_t at = 0u; at < 6u; ++at)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_partition_of(partition,
                                                           v[at],
                                                           &number[at])));
    }

    D_TEST_REQUIRE( (number[5] == 0u) &&
                    (number[0] == 1u) );
    D_TEST_REQUIRE( (number[1] == 2u)  &&
                    (number[2] == 2u)  &&
                    (number[3] == 2u)  &&
                    (number[4] == 2u) );
    d_graph_partition_free(partition);
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);

    // three vertices, the first two joined
    for (size_t at = 0u; at < 3u; ++at)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         NULL,
                                                         &v[at])));
    }

    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[1],
                                                   v[0],
                                                   NULL,
                                                   &back)));
    D_TEST_REQUIRE(d_container_ok(d_graph_strong_components(graph,
                                                            &partition)));
    D_TEST_REQUIRE(d_graph_partition_count(partition) == 2u);
    D_TEST_REQUIRE(d_container_ok(d_graph_partition_of(partition,
                                                       v[0],
                                                       &number[0])));
    D_TEST_REQUIRE(d_container_ok(d_graph_partition_of(partition,
                                                       v[1],
                                                       &number[1])));
    D_TEST_REQUIRE(number[0] == number[1]);
    d_graph_partition_free(partition);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_strong_components(NULL,
                                                              &partition),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    D_TEST_REQUIRE(partition == NULL);
    d_graph_free(graph);

    return true;
}
