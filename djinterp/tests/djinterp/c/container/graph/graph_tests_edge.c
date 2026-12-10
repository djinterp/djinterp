/*******************************************************************************
* djinterp [c][container]                                     graph_tests_edge.c
*
* The graph suite, block "edge": adding edges, the self-loops, second edges
* and cycles a graph's kind refuses, finding edges, their payloads, labelled
* transitions, and moving and turning edges.
*
*
* path:      /tests/djinterp/c/container/graph/graph_tests_edge.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.09
*******************************************************************************/

#include "./graph_tests.h"  // corresponding header


/**
 * @brief Adds vertices to a graph, without payloads.
 *
 * @param[in,out] _graph     the graph.
 * @param[out]    _vertices  receives the vertices.
 * @param[in]     _count     how many.
 * @return `true` if every one was added.
 */
static
bool
d_tests_graph_edge_vertices(
    struct dj_graph*           _graph,
    struct dj_graph_vertex_id* _vertices,
    size_t                     _count
)
{
    // each vertex, in order
    for (size_t at = 0u; at < _count; ++at)
    {
        if (d_container_failed(d_graph_add_vertex(_graph,
                                                  NULL,
                                                  &_vertices[at])))
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief An edge test: whether an edge's char label is the context's.
 *
 * @param[in] _graph    the graph; unread.
 * @param[in] _edge     the edge; unread.
 * @param[in] _payload  its payload, a char.
 * @param[in] _context  the char sought.
 * @return `true` if they are equal.
 */
static
bool
d_tests_graph_edge_labelled(
    const struct dj_graph*  _graph,
    struct dj_graph_edge_id _edge,
    const void*             _payload,
    void*                   _context
)
{
    (void)_graph;
    (void)_edge;

    return (*(const char*)_payload == *(const char*)_context);
}

/*
d_tests_graph_edge_add
  Adding.
  Tests the following:
  - an edge keeps its endpoints in the order given, and its payload
  - it iterates last among the graph's edges and its source's
  - a stale endpoint is INDEX_RANGE, and _out names nothing
*/
bool
d_tests_graph_edge_add(void)
{
    struct dj_graph*          graph = d_tests_graph_make(
                                          D_GRAPH_FLAG_UNDIRECTED,
                                          0u,
                                          sizeof(double));
    struct dj_graph_vertex_id v[3]  = { { 0u, 0u } };
    struct dj_graph_vertex_id from  = d_graph_vertex_none();
    struct dj_graph_vertex_id to    = d_graph_vertex_none();
    struct dj_graph_edge_id   e     = d_graph_edge_none();
    struct dj_graph_edge_id   f     = d_graph_edge_none();
    struct dj_graph_edge_id   last  = d_graph_edge_none();
    double                    w     = 2.5;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               3u));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[2],
                                                     v[0],
                                                     &w,
                                                     &e),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_endpoints(graph,
                                                         e,
                                                         &from,
                                                         &to)));
    D_TEST_REQUIRE( (d_graph_vertex_equal(from,
                                          v[2])) &&
                    (d_graph_vertex_equal(to,
                                          v[0])) );
    w = 0.0;
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_get(graph,
                                                   e,
                                                   &w)));
    D_TEST_REQUIRE(w == 2.5);

    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[2],
                                                   v[1],
                                                   NULL,
                                                   &f)));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_last(graph,
                                                    &last)));
    D_TEST_REQUIRE(d_graph_edge_equal(last,
                                      f));

    // a stale endpoint is refused
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[1])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[0],
                                                     v[1],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    D_TEST_REQUIRE(d_graph_edge_is_none(e));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[0],
                                                     v[2],
                                                     NULL,
                                                     NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_edge_kinds
  What a graph's flags allow.
  Tests the following:
  - a self-loop is INVALID_ARGUMENT without LOOPS, and made with it
  - a simple directed graph refuses a second edge the same way, not the
    other way; a simple undirected one refuses it either way
  - PARALLEL allows the second edge
*/
bool
d_tests_graph_edge_kinds(void)
{
    struct dj_graph*          graph = d_tests_graph_make(
                                          D_GRAPH_FLAG_DIRECTED,
                                          0u,
                                          0u);
    struct dj_graph_vertex_id v[2]  = { { 0u, 0u } };
    struct dj_graph_edge_id   e     = d_graph_edge_none();

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               2u));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[0],
                                                     v[0],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[0],
                                                     v[1],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_DUPLICATE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[1],
                                                     v[0],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_OK));
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED | D_GRAPH_FLAG_LOOPS,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               2u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[0],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[1],
                                                     v[0],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_DUPLICATE));
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED |
                                   D_GRAPH_FLAG_PARALLEL,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               2u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[1],
                                                   v[0],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_graph_edge_count(graph) == 2u);
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_edge_acyclic
  Acyclic graphs.
  Tests the following:
  - a directed acyclic graph refuses an edge that closes a cycle, and a
    self-loop, as CYCLE, and takes every edge that does not
  - an undirected one stays a forest: an edge between two vertices of one
    tree is CYCLE, a second edge between two vertices DUPLICATE
*/
bool
d_tests_graph_edge_acyclic(void)
{
    struct dj_graph*          graph = d_tests_graph_make(
                                          D_GRAPH_FLAG_ACYCLIC |
                                              D_GRAPH_FLAG_PARALLEL,
                                          0u,
                                          0u);
    struct dj_graph_vertex_id v[4]  = { { 0u, 0u } };
    struct dj_graph_edge_id   e     = d_graph_edge_none();

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               4u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[1],
                                                   v[2],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[2],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[2],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[2],
                                                     v[0],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[3],
                                                     v[3],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[3],
                                                   v[0],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[2],
                                                     v[3],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(d_graph_edge_count(graph) == 5u);
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_ACYCLIC |
                                   D_GRAPH_FLAG_UNDIRECTED,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               4u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[2],
                                                   v[1],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[1],
                                                     v[0],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_DUPLICATE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_add_edge(graph,
                                                     v[0],
                                                     v[2],
                                                     NULL,
                                                     &e),
                                    D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[3],
                                                   v[2],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_graph_edge_count(graph) == 3u);
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_edge_lookup
  Finding edges.
  Tests the following:
  - find_edge gives an edge joining two vertices, the first in the list it
    walks; has_edge says whether one does, and count_edges counts the
    parallels
  - in an undirected graph either way finds them
  - opposite gives the other end, the same vertex for a self-loop, and
    INVALID_ARGUMENT for a vertex not at the edge
  - stale endpoints are NO
*/
bool
d_tests_graph_edge_lookup(void)
{
    struct dj_graph*          graph = d_tests_graph_make(
                                          D_GRAPH_FLAG_UNDIRECTED |
                                              D_GRAPH_FLAG_PARALLEL |
                                              D_GRAPH_FLAG_LOOPS,
                                          0u,
                                          0u);
    struct dj_graph_vertex_id v[3]  = { { 0u, 0u } };
    struct dj_graph_vertex_id other = d_graph_vertex_none();
    struct dj_graph_edge_id   e[3]  = { { 0u, 0u } };
    struct dj_graph_edge_id   found = d_graph_edge_none();
    size_t                    count = 0u;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               3u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e[0])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[1],
                                                   v[0],
                                                   NULL,
                                                   &e[1])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[2],
                                                   v[2],
                                                   NULL,
                                                   &e[2])));

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_edge(graph,
                                                      v[0],
                                                      v[1],
                                                      &found),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_graph_edge_equal(found,
                                      e[0]));
    D_TEST_REQUIRE(d_container_ok(d_graph_find_edge(graph,
                                                    v[1],
                                                    v[0],
                                                    &found)));
    D_TEST_REQUIRE( (d_graph_edge_equal(found,
                                        e[0])) ||
                    (d_graph_edge_equal(found,
                                        e[1])) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_has_edge(graph,
                                                     v[0],
                                                     v[2]),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_container_ok(d_graph_count_edges(graph,
                                                      v[0],
                                                      v[1],
                                                      &count)));
    D_TEST_REQUIRE(count == 2u);
    D_TEST_REQUIRE(d_container_ok(d_graph_count_edges(graph,
                                                      v[2],
                                                      v[2],
                                                      &count)));
    D_TEST_REQUIRE(count == 1u);

    D_TEST_REQUIRE(d_container_ok(d_graph_edge_opposite(graph,
                                                        e[1],
                                                        v[0],
                                                        &other)));
    D_TEST_REQUIRE(d_graph_vertex_equal(other,
                                        v[1]));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_opposite(graph,
                                                        e[2],
                                                        v[2],
                                                        &other)));
    D_TEST_REQUIRE(d_graph_vertex_equal(other,
                                        v[2]));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_edge_opposite(graph,
                                                          e[0],
                                                          v[2],
                                                          &other),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(d_graph_vertex_is_none(other));

    // a stale endpoint joins nothing
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[2])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_edge(graph,
                                                      v[0],
                                                      v[2],
                                                      &found),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_count_edges(graph,
                                                        v[2],
                                                        v[2],
                                                        &count),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(count == 0u);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_edge_opposite(graph,
                                                          e[2],
                                                          v[2],
                                                          &other),
                                    D_CONTAINER_STATUS_NO));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_edge_data
  Edge payloads.
  Tests the following:
  - data, get and set reach an edge's payload
  - removing an edge drops its payload, and its handle names nothing after
  - edge_of_index gives an edge's slot, NO when free, INDEX_RANGE past it
*/
bool
d_tests_graph_edge_data(void)
{
    struct dj_tests_graph_tally tally   = { 0, 0, 0, 0 };
    struct dj_graph_options     options = { 0u, 0u, 0u, NULL, NULL, NULL,
                                            NULL, NULL };
    struct dj_graph*            graph   = NULL;
    struct dj_graph_vertex_id   v[2]    = { { 0u, 0u } };
    struct dj_graph_edge_id     e       = d_graph_edge_none();
    struct dj_graph_edge_id     found   = d_graph_edge_none();
    void*                       data    = NULL;
    int                         label   = 6;

    d_graph_options_init(&options);
    options.edge_size = sizeof(int);
    options.edge_drop = d_tests_graph_drop;
    options.context   = &tally;
    D_TEST_REQUIRE(d_container_ok(d_graph_new(&options,
                                              &graph)));
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               2u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   &label,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_data(graph,
                                                    e,
                                                    &data)));
    *(int*)data = 60;
    label = 0;
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_get(graph,
                                                   e,
                                                   &label)));
    D_TEST_REQUIRE(label == 60);
    label = 600;
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_set(graph,
                                                   e,
                                                   &label)));
    D_TEST_REQUIRE( (tally.drops == 1) &&
                    (tally.dropped == 60) );

    D_TEST_REQUIRE(d_container_ok(d_graph_edge_of_index(graph,
                                                        (size_t)e.index,
                                                        &found)));
    D_TEST_REQUIRE(d_graph_edge_equal(found,
                                      e));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_remove_edge(graph,
                                                        e),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE( (tally.drops == 2) &&
                    (tally.dropped == 660) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_remove_edge(graph,
                                                        e),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_edge_data(graph,
                                                      e,
                                                      &data),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(data == NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_edge_of_index(graph,
                                                          (size_t)e.index,
                                                          &found),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_edge_of_index(graph,
                                                          1u,
                                                          &found),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    D_TEST_REQUIRE(d_graph_vertex_count(graph) == 2u);
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_edge_labels
  Labelled transitions, as an automaton keeps them.
  Tests the following:
  - find_out_edge gives the first edge leaving a vertex a test accepts:
    the transition a label names
  - NO where no edge leaving it is labelled so, or the vertex is stale
*/
bool
d_tests_graph_edge_labels(void)
{
    struct dj_graph*          graph     = d_tests_graph_make(
                                              D_GRAPH_FLAG_PARALLEL,
                                              0u,
                                              sizeof(char));
    struct dj_graph_vertex_id v[3]      = { { 0u, 0u } };
    struct dj_graph_vertex_id next      = d_graph_vertex_none();
    struct dj_graph_vertex_id from      = d_graph_vertex_none();
    struct dj_graph_edge_id   e         = d_graph_edge_none();
    struct dj_graph_edge_id   found     = d_graph_edge_none();
    const char                labels[3] = { 'a', 'b', 'a' };
    char                      sought    = 'b';

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               3u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   &labels[0],
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[2],
                                                   &labels[1],
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[2],
                                                   &labels[2],
                                                   &e)));

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_out_edge(
                                        graph,
                                        v[0],
                                        d_tests_graph_edge_labelled,
                                        &sought,
                                        &found),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_endpoints(graph,
                                                         found,
                                                         &from,
                                                         &next)));
    D_TEST_REQUIRE(d_graph_vertex_equal(next,
                                        v[2]));
    sought = 'a';
    D_TEST_REQUIRE(d_container_ok(d_graph_find_out_edge(
                                      graph,
                                      v[0],
                                      d_tests_graph_edge_labelled,
                                      &sought,
                                      &found)));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_endpoints(graph,
                                                         found,
                                                         &from,
                                                         &next)));
    D_TEST_REQUIRE(d_graph_vertex_equal(next,
                                        v[1]));
    sought = 'c';
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_out_edge(
                                        graph,
                                        v[0],
                                        d_tests_graph_edge_labelled,
                                        &sought,
                                        &found),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_graph_edge_is_none(found));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_out_edge(
                                        graph,
                                        v[1],
                                        d_tests_graph_edge_labelled,
                                        &sought,
                                        &found),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_find_out_edge(graph,
                                                          v[0],
                                                          NULL,
                                                          &sought,
                                                          &found),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_edge_reconnect
  Moving edges.
  Tests the following:
  - reconnect keeps the edge's handle and payload, moves it to the new
    endpoints, and makes it last among their edges
  - its own endpoints in its own order leave it as it is
  - a stale handle is INDEX_RANGE; a self-loop, a duplicate and a cycle are
    refused as add_edge refuses them, with the graph unchanged
*/
bool
d_tests_graph_edge_reconnect(void)
{
    struct dj_graph*          graph     = d_tests_graph_make(
                                              D_GRAPH_FLAG_ACYCLIC,
                                              0u,
                                              sizeof(int));
    struct dj_graph_vertex_id v[3]      = { { 0u, 0u } };
    struct dj_graph_vertex_id from      = d_graph_vertex_none();
    struct dj_graph_vertex_id to        = d_graph_vertex_none();
    struct dj_graph_edge_id   e[2]      = { { 0u, 0u } };
    struct dj_graph_edge_id   first     = d_graph_edge_none();
    const int                 labels[2] = { 7, 8 };
    int                       label     = 0;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               3u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   &labels[0],
                                                   &e[0])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[1],
                                                   v[2],
                                                   &labels[1],
                                                   &e[1])));

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reconnect_edge(graph,
                                                           e[0],
                                                           v[0],
                                                           v[2]),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_endpoints(graph,
                                                         e[0],
                                                         &from,
                                                         &to)));
    D_TEST_REQUIRE( (d_graph_vertex_equal(from,
                                          v[0])) &&
                    (d_graph_vertex_equal(to,
                                          v[2])) );
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_get(graph,
                                                   e[0],
                                                   &label)));
    D_TEST_REQUIRE(label == 7);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_in_first(graph,
                                                     v[1],
                                                     &first),
                                    D_CONTAINER_STATUS_EMPTY));
    D_TEST_REQUIRE(d_container_ok(d_graph_reconnect_edge(graph,
                                                         e[0],
                                                         v[0],
                                                         v[2])));

    // refusals leave the graph as it was
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reconnect_edge(graph,
                                                           e[0],
                                                           v[1],
                                                           v[1]),
                                    D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reconnect_edge(graph,
                                                           e[0],
                                                           v[1],
                                                           v[2]),
                                    D_CONTAINER_STATUS_DUPLICATE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reconnect_edge(graph,
                                                           e[0],
                                                           v[2],
                                                           v[1]),
                                    D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_endpoints(graph,
                                                         e[0],
                                                         &from,
                                                         &to)));
    D_TEST_REQUIRE( (d_graph_vertex_equal(from,
                                          v[0])) &&
                    (d_graph_vertex_equal(to,
                                          v[2])) );
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[1])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reconnect_edge(graph,
                                                           e[1],
                                                           v[0],
                                                           v[2]),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reconnect_edge(graph,
                                                           e[0],
                                                           v[1],
                                                           v[2]),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_edge_reverse
  Turning edges.
  Tests the following:
  - a directed edge turns around, keeping its handle
  - an undirected graph refuses as INVALID_ARGUMENT
  - a turn that makes a duplicate, or closes a cycle, is refused unchanged
*/
bool
d_tests_graph_edge_reverse(void)
{
    struct dj_graph*          graph = d_tests_graph_make(
                                          D_GRAPH_FLAG_DIRECTED,
                                          0u,
                                          0u);
    struct dj_graph_vertex_id v[3]  = { { 0u, 0u } };
    struct dj_graph_vertex_id from  = d_graph_vertex_none();
    struct dj_graph_vertex_id to    = d_graph_vertex_none();
    struct dj_graph_edge_id   e[3]  = { { 0u, 0u } };

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               2u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e[0])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reverse_edge(graph,
                                                         e[0]),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_endpoints(graph,
                                                         e[0],
                                                         &from,
                                                         &to)));
    D_TEST_REQUIRE( (d_graph_vertex_equal(from,
                                          v[1])) &&
                    (d_graph_vertex_equal(to,
                                          v[0])) );
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e[1])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reverse_edge(graph,
                                                         e[1]),
                                    D_CONTAINER_STATUS_DUPLICATE));
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_ACYCLIC,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               3u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e[0])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[1],
                                                   v[2],
                                                   NULL,
                                                   &e[1])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[2],
                                                   NULL,
                                                   &e[2])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reverse_edge(graph,
                                                         e[2]),
                                    D_CONTAINER_STATUS_CYCLE));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_endpoints(graph,
                                                         e[2],
                                                         &from,
                                                         &to)));
    D_TEST_REQUIRE(d_graph_vertex_equal(from,
                                        v[0]));
    d_graph_free(graph);

    graph = d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED,
                               0u,
                               0u);
    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_edge_vertices(graph,
                                               v,
                                               2u));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   NULL,
                                                   &e[0])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reverse_edge(graph,
                                                         e[0]),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reverse_edge(NULL,
                                                         e[0]),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}
