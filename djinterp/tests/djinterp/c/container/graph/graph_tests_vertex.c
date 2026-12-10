/*******************************************************************************
* djinterp [c][container]                                   graph_tests_vertex.c
*
* The graph suite, block "vertex": adding and removing vertices, their
* payloads, their slots, their degrees, and finding one by a test.
*
*
* path:      /tests/djinterp/c/container/graph/graph_tests_vertex.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.09
*******************************************************************************/

#include "./graph_tests.h"  // corresponding header


/**
 * @brief A vertex test: whether a vertex's int payload equals the context's.
 *
 * @param[in] _graph    the graph; unread.
 * @param[in] _vertex   the vertex; unread.
 * @param[in] _payload  its payload, an int.
 * @param[in] _context  the int sought.
 * @return `true` if they are equal.
 */
static
bool
d_tests_graph_vertex_is(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    const void*               _payload,
    void*                     _context
)
{
    (void)_graph;
    (void)_vertex;

    return (*(const int*)_payload == *(const int*)_context);
}

/*
d_tests_graph_vertex_add
  Adding.
  Tests the following:
  - a payload is copied in; NULL fills it with zero bytes
  - a new vertex iterates last
  - NULL arguments are refused, and _out then names nothing
*/
bool
d_tests_graph_vertex_add(void)
{
    struct dj_graph*          graph = d_tests_graph_make(
                                          D_GRAPH_FLAG_DIRECTED,
                                          sizeof(int),
                                          0u);
    struct dj_graph_vertex_id a     = d_graph_vertex_none();
    struct dj_graph_vertex_id b     = d_graph_vertex_none();
    struct dj_graph_vertex_id last  = d_graph_vertex_none();
    int                       value = 42;
    int                       read  = -1;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_vertex(graph,
                                                       &value,
                                                       &a),
                                    D_CONTAINER_STATUS_OK));
    value = 7;
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_get(graph,
                                                     a,
                                                     &read)));
    D_TEST_REQUIRE(read == 42);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &b)));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_get(graph,
                                                     b,
                                                     &read)));
    D_TEST_REQUIRE(read == 0);
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_last(graph,
                                                      &last)));
    D_TEST_REQUIRE(d_graph_vertex_equal(last,
                                        b));

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_vertex(graph,
                                                       NULL,
                                                       NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_vertex(NULL,
                                                       NULL,
                                                       &a),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    D_TEST_REQUIRE(d_graph_vertex_is_none(a));
    D_TEST_REQUIRE(d_graph_vertex_count(graph) == 2u);
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_vertex_remove
  Removing.
  Tests the following:
  - a removed vertex takes every edge at it, either way
  - its handle names nothing after, even once its slot is reused, and a
    second removal is NO
*/
bool
d_tests_graph_vertex_remove(void)
{
    struct dj_graph*          graph  = d_tests_graph_make(
                                           D_GRAPH_FLAG_DIRECTED |
                                               D_GRAPH_FLAG_LOOPS,
                                           0u,
                                           0u);
    struct dj_graph_vertex_id a      = d_graph_vertex_none();
    struct dj_graph_vertex_id b      = d_graph_vertex_none();
    struct dj_graph_vertex_id reused = d_graph_vertex_none();
    struct dj_graph_edge_id   e      = d_graph_edge_none();

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &a)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &b)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   a,
                                                   b,
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   b,
                                                   a,
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   a,
                                                   a,
                                                   NULL,
                                                   &e)));

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_remove_vertex(graph,
                                                          a),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE( (d_graph_vertex_count(graph) == 1u) &&
                    (d_graph_edge_count(graph) == 0u) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_remove_vertex(graph,
                                                          a),
                                    D_CONTAINER_STATUS_NO));

    // the freed slot is reused, under a new generation
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &reused)));
    D_TEST_REQUIRE(reused.index == a.index);
    D_TEST_REQUIRE(reused.generation != a.generation);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_contains_vertex(graph,
                                                            a),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_contains_vertex(graph,
                                                            reused),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_contains_vertex(
                                        graph,
                                        d_graph_vertex_none()),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_remove_vertex(NULL,
                                                          b),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_vertex_data
  Payloads.
  Tests the following:
  - data gives a pointer to the payload, which writes through, and holds
    still while hundreds more vertices are added
  - get and set copy out and in; a stale handle is NO, with NULL out
*/
bool
d_tests_graph_vertex_data(void)
{
    struct dj_graph*          graph   = d_tests_graph_make(
                                            D_GRAPH_FLAG_DIRECTED,
                                            sizeof(int),
                                            0u);
    struct dj_graph_vertex_id first   = d_graph_vertex_none();
    struct dj_graph_vertex_id other   = d_graph_vertex_none();
    void*                     data    = NULL;
    const void*               reading = NULL;
    int                       value   = 3;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     &value,
                                                     &first)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_data(graph,
                                                        first,
                                                        &data),
                                    D_CONTAINER_STATUS_OK));
    *(int*)data = 9;

    // hundreds more vertices, across many blocks
    for (int at = 0; at < 300; ++at)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         &at,
                                                         &other)));
    }

    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_data_const(graph,
                                                            first,
                                                            &reading)));
    D_TEST_REQUIRE(reading == data);
    D_TEST_REQUIRE(*(const int*)reading == 9);

    value = 11;
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_set(graph,
                                                     other,
                                                     &value)));
    value = 0;
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_get(graph,
                                                     other,
                                                     &value)));
    D_TEST_REQUIRE(value == 11);

    // a stale handle reads nothing
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        other)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_data(graph,
                                                        other,
                                                        &data),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(data == NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_get(graph,
                                                       other,
                                                       &value),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_set(graph,
                                                       other,
                                                       &value),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_data(graph,
                                                        first,
                                                        NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_vertex_index
  Slots.
  Tests the following:
  - vertex_of_index gives the vertex a slot holds
  - a free slot is NO, a slot past the bound INDEX_RANGE
*/
bool
d_tests_graph_vertex_index(void)
{
    struct dj_graph*          graph = d_tests_graph_make(
                                          D_GRAPH_FLAG_DIRECTED,
                                          0u,
                                          0u);
    struct dj_graph_vertex_id a     = d_graph_vertex_none();
    struct dj_graph_vertex_id b     = d_graph_vertex_none();
    struct dj_graph_vertex_id found = d_graph_vertex_none();

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &a)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &b)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_of_index(graph,
                                                            (size_t)b.index,
                                                            &found),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_graph_vertex_equal(found,
                                        b));
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        a)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_of_index(graph,
                                                            (size_t)a.index,
                                                            &found),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_graph_vertex_is_none(found));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_of_index(graph,
                                                            2u,
                                                            &found),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_of_index(graph,
                                                            0u,
                                                            NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_vertex_degree
  Degrees.
  Tests the following:
  - directed: out- and in-degree each way, a self-loop once in each, and
    twice in the degree
  - undirected: out- and in-degree are the degree
  - a stale handle is NO, with 0 out
*/
bool
d_tests_graph_vertex_degree(void)
{
    struct dj_graph*          graph  = d_tests_graph_make(
                                           D_GRAPH_FLAG_DIRECTED |
                                               D_GRAPH_FLAG_LOOPS,
                                           0u,
                                           0u);
    struct dj_graph_vertex_id a      = d_graph_vertex_none();
    struct dj_graph_vertex_id b      = d_graph_vertex_none();
    struct dj_graph_edge_id   e      = d_graph_edge_none();
    size_t                    degree = 99u;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &a)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &b)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   a,
                                                   b,
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   a,
                                                   a,
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_out_degree(graph,
                                                     a,
                                                     &degree)));
    D_TEST_REQUIRE(degree == 2u);
    D_TEST_REQUIRE(d_container_ok(d_graph_in_degree(graph,
                                                    a,
                                                    &degree)));
    D_TEST_REQUIRE(degree == 1u);
    D_TEST_REQUIRE(d_container_ok(d_graph_degree(graph,
                                                 a,
                                                 &degree)));
    D_TEST_REQUIRE(degree == 3u);
    D_TEST_REQUIRE(d_container_ok(d_graph_in_degree(graph,
                                                    b,
                                                    &degree)));
    D_TEST_REQUIRE(degree == 1u);
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED | D_GRAPH_FLAG_LOOPS,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &a)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &b)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   b,
                                                   a,
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   a,
                                                   a,
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_out_degree(graph,
                                                     a,
                                                     &degree)));
    D_TEST_REQUIRE(degree == 3u);
    D_TEST_REQUIRE(d_container_ok(d_graph_in_degree(graph,
                                                    a,
                                                    &degree)));
    D_TEST_REQUIRE(degree == 3u);

    // a stale handle has no degree
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        b)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_degree(graph,
                                                   b,
                                                   &degree),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(degree == 0u);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_degree(graph,
                                                   a,
                                                   NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_vertex_find
  Finding.
  Tests the following:
  - find_vertex gives the first vertex, in the order added, a test accepts
  - NO where it accepts none; NULL arguments are refused
*/
bool
d_tests_graph_vertex_find(void)
{
    struct dj_graph*          graph     = d_tests_graph_make(
                                              D_GRAPH_FLAG_DIRECTED,
                                              sizeof(int),
                                              0u);
    struct dj_graph_vertex_id v[4]      = { { 0u, 0u } };
    struct dj_graph_vertex_id found     = d_graph_vertex_none();
    const int                 values[4] = { 5, 8, 8, 1 };
    int                       sought    = 8;

    D_TEST_REQUIRE(graph != NULL);

    // four vertices, two carrying 8
    for (int at = 0; at < 4; ++at)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         &values[at],
                                                         &v[at])));
    }

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_vertex(
                                        graph,
                                        d_tests_graph_vertex_is,
                                        &sought,
                                        &found),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_graph_vertex_equal(found,
                                        v[1]));
    sought = 4;
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_vertex(
                                        graph,
                                        d_tests_graph_vertex_is,
                                        &sought,
                                        &found),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_graph_vertex_is_none(found));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_vertex(graph,
                                                        NULL,
                                                        &sought,
                                                        &found),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}
