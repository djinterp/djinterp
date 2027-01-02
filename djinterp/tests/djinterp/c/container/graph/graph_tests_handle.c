/*******************************************************************************
* djinterp [container]                                      graph_tests_handle.c
*
* The graph suite, block "handle": graph.h's handles, its options and the
* graphs they make or refuse, its properties, the hooks that drop and copy
* payloads, copying, and reserving room.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_tests_handle.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.30
*******************************************************************************/

#include "./graph_tests.h"  // corresponding header
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX
// std
#include <stddef.h>  // NULL, size_t


/*
d_tests_graph_handle_none
  The handles.
  Tests the following:
  - the none handles have generation 0, and is_none says so
  - equal compares index and generation both
*/
bool
d_tests_graph_handle_none(void)
{
    const struct dj_graph_vertex_id none_vertex = d_graph_vertex_none();
    const struct dj_graph_edge_id   none_edge   = d_graph_edge_none();
    const struct dj_graph_vertex_id a           = { 3u, 1u };
    const struct dj_graph_vertex_id b           = { 3u, 2u };
    const struct dj_graph_edge_id   e           = { 0u, 7u };

    D_TEST_REQUIRE(none_vertex.generation == 0u);
    D_TEST_REQUIRE(d_graph_vertex_is_none(none_vertex));
    D_TEST_REQUIRE(d_graph_edge_is_none(none_edge));
    D_TEST_REQUIRE(!d_graph_vertex_is_none(a));
    D_TEST_REQUIRE(!d_graph_edge_is_none(e));
    D_TEST_REQUIRE(d_graph_vertex_equal(a,
                                        a));
    D_TEST_REQUIRE(!d_graph_vertex_equal(a,
                                         b));
    D_TEST_REQUIRE(d_graph_edge_equal(e,
                                      e));
    D_TEST_REQUIRE(!d_graph_edge_equal(e,
                                       none_edge));

    return true;
}

/*
d_tests_graph_handle_options
  The options and the graphs they make.
  Tests the following:
  - options_init gives a directed, simple graph without payloads or hooks
  - new refuses NULL arguments, a flag outside the mask, the contradictory
    pairs, and a payload whose block would not fit a size_t
  - on a refusal the out-parameter is NULL
*/
bool
d_tests_graph_handle_options(void)
{
    struct dj_graph_options options = { 1u, 1u, 1u, NULL, NULL, NULL, NULL,
                                        NULL };
    struct dj_graph*        graph   = NULL;

    d_graph_options_init(&options);
    D_TEST_REQUIRE(options.flags == D_GRAPH_FLAG_DIRECTED);
    D_TEST_REQUIRE( (options.vertex_size == 0u) &&
                    (options.edge_size == 0u) );
    D_TEST_REQUIRE( (!options.vertex_drop)  &&
                    (!options.edge_drop)    &&
                    (!options.vertex_copy)  &&
                    (!options.edge_copy)    &&
                    (!options.context) );
    d_graph_options_init(NULL);

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_new(NULL,
                                                &graph),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_new(&options,
                                                NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));

    options.flags = 0x10u;
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_new(&options,
                                                &graph),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(graph == NULL);

    options.flags = (D_GRAPH_FLAG_ACYCLIC | D_GRAPH_FLAG_LOOPS);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_new(&options,
                                                &graph),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));

    options.flags = (D_GRAPH_FLAG_ACYCLIC | D_GRAPH_FLAG_UNDIRECTED |
                     D_GRAPH_FLAG_PARALLEL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_new(&options,
                                                &graph),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));

    options.flags       = D_GRAPH_FLAG_DIRECTED;
    options.vertex_size = (SIZE_MAX / 2u);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_new(&options,
                                                &graph),
                                    D_CONTAINER_STATUS_OVERFLOW));
    D_TEST_REQUIRE(graph == NULL);

    // the pairs that agree are made
    options.vertex_size = 0u;
    options.flags       = (D_GRAPH_FLAG_ACYCLIC | D_GRAPH_FLAG_PARALLEL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_new(&options,
                                                &graph),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(graph != NULL);
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_handle_properties
  The properties.
  Tests the following:
  - flags, is_directed and is_empty answer for the graph's kind and state
  - counts and bounds follow adds and removals; bounds never shrink
  - sizes are the payload sizes; a NULL graph answers 0, or NULL_ARGUMENT
*/
bool
d_tests_graph_handle_properties(void)
{
    struct dj_graph*          graph =
        d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED |
                               D_GRAPH_FLAG_LOOPS,
                           sizeof(int),
                           sizeof(double));
    struct dj_graph_vertex_id a     = d_graph_vertex_none();
    struct dj_graph_vertex_id b     = d_graph_vertex_none();
    struct dj_graph_edge_id   e     = d_graph_edge_none();

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_graph_flags(graph) ==
                   (D_GRAPH_FLAG_UNDIRECTED | D_GRAPH_FLAG_LOOPS));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_directed(graph),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_empty(graph),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE( (d_graph_vertex_size(graph) == sizeof(int)) &&
                    (d_graph_edge_size(graph) == sizeof(double)) );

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
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_empty(graph),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE( (d_graph_vertex_count(graph) == 2u) &&
                    (d_graph_edge_count(graph) == 1u) );
    D_TEST_REQUIRE( (d_graph_vertex_bound(graph) == 2u) &&
                    (d_graph_edge_bound(graph) == 1u) );

    // a removal frees a slot, and the bound stays
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        a)));
    D_TEST_REQUIRE( (d_graph_vertex_count(graph) == 1u) &&
                    (d_graph_edge_count(graph) == 0u) );
    D_TEST_REQUIRE( (d_graph_vertex_bound(graph) == 2u) &&
                    (d_graph_edge_bound(graph) == 1u) );
    d_graph_free(graph);

    D_TEST_REQUIRE( (d_graph_flags(NULL) == 0u)         &&
                    (d_graph_vertex_count(NULL) == 0u)  &&
                    (d_graph_edge_count(NULL) == 0u)    &&
                    (d_graph_vertex_bound(NULL) == 0u)  &&
                    (d_graph_edge_bound(NULL) == 0u)    &&
                    (d_graph_vertex_size(NULL) == 0u)   &&
                    (d_graph_edge_size(NULL) == 0u) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_directed(NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_empty(NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));

    return true;
}

/*
d_tests_graph_handle_hooks
  The drop hooks.
  Tests the following:
  - removing a vertex drops it and each edge at it
  - setting a payload drops the old one first
  - clearing drops everything, and keeps generations, so old handles stay
    stale and new ones differ
  - freeing drops what is left; freeing NULL does nothing
*/
bool
d_tests_graph_handle_hooks(void)
{
    struct dj_tests_graph_tally tally     = { 0, 0, 0, 0 };
    struct dj_graph_options     options   = { 0u, 0u, 0u, NULL, NULL, NULL,
                                              NULL, NULL };
    struct dj_graph*            graph     = NULL;
    struct dj_graph_vertex_id   v[3]      = { { 0u, 0u } };
    struct dj_graph_edge_id     e[2]      = { { 0u, 0u } };
    const int                   values[3] = { 1, 10, 100 };
    const int                   labels[2] = { 1000, 10000 };
    const int                   updated   = 5;

    d_graph_options_init(&options);
    options.vertex_size = sizeof(int);
    options.edge_size   = sizeof(int);
    options.vertex_drop = d_tests_graph_drop;
    options.edge_drop   = d_tests_graph_drop;
    options.context     = &tally;
    D_TEST_REQUIRE(d_container_ok(d_graph_new(&options,
                                              &graph)));

    // three vertices, and two edges at the first
    for (int at = 0; at < 3; ++at)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         &values[at],
                                                         &v[at])));
    }

    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[1],
                                                   &labels[0],
                                                   &e[0])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[2],
                                                   v[0],
                                                   &labels[1],
                                                   &e[1])));

    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[0])));
    D_TEST_REQUIRE( (tally.drops == 3) &&
                    (tally.dropped == 11001) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_contains_edge(graph,
                                                          e[1]),
                                    D_CONTAINER_STATUS_NO));

    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_set(graph,
                                                     v[1],
                                                     &updated)));
    D_TEST_REQUIRE( (tally.drops == 4) &&
                    (tally.dropped == 11011) );

    D_TEST_REQUIRE(d_container_ok(d_graph_clear(graph)));
    D_TEST_REQUIRE( (tally.drops == 6) &&
                    (tally.dropped == 11116) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_contains_vertex(graph,
                                                            v[1]),
                                    D_CONTAINER_STATUS_NO));

    // a slot reused after a clear takes a new generation
    struct dj_graph_vertex_id reborn = d_graph_vertex_none();

    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     &values[0],
                                                     &reborn)));
    D_TEST_REQUIRE(!d_graph_vertex_equal(reborn,
                                         v[0]));
    D_TEST_REQUIRE(!d_graph_vertex_equal(reborn,
                                         v[1]));
    D_TEST_REQUIRE(!d_graph_vertex_equal(reborn,
                                         v[2]));

    d_graph_free(graph);
    D_TEST_REQUIRE( (tally.drops == 7) &&
                    (tally.dropped == 11117) );
    d_graph_free(NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_clear(NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));

    return true;
}

/*
d_tests_graph_handle_copy
  Copies.
  Tests the following:
  - a copy keeps the kind, every handle, the order and every payload, with
    the copy hook called once a payload
  - a copy is separate: changing it leaves the source as it was
  - a copy hook that fails gives NO_MEMORY, NULL, and drops what it copied
*/
bool
d_tests_graph_handle_copy(void)
{
    struct dj_tests_graph_tally tally   = { 0, 0, 0, 0 };
    struct dj_graph_options     options = { 0u, 0u, 0u, NULL, NULL, NULL,
                                            NULL, NULL };
    struct dj_graph*            graph   = NULL;
    struct dj_graph*            copy    = NULL;
    struct dj_graph_vertex_id   v[3]    = { { 0u, 0u } };
    struct dj_graph_edge_id     e       = d_graph_edge_none();
    struct dj_graph_vertex_id   first   = d_graph_vertex_none();
    int                         value   = 0;

    d_graph_options_init(&options);
    options.flags       = D_GRAPH_FLAG_PARALLEL;
    options.vertex_size = sizeof(int);
    options.vertex_drop = d_tests_graph_drop;
    options.vertex_copy = d_tests_graph_copy;
    options.context     = &tally;
    D_TEST_REQUIRE(d_container_ok(d_graph_new(&options,
                                              &graph)));

    // three vertices, the middle one removed, so a slot is free
    for (int at = 0; at < 3; ++at)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         &at,
                                                         &v[at])));
    }

    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[2],
                                                   v[0],
                                                   NULL,
                                                   &e)));
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[1])));

    D_TEST_REQUIRE(d_container_ok(d_graph_new_copy(graph,
                                                   &copy)));
    D_TEST_REQUIRE(tally.copies == 2);
    D_TEST_REQUIRE(d_graph_flags(copy) == D_GRAPH_FLAG_PARALLEL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_contains_vertex(copy,
                                                            v[0]),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_contains_vertex(copy,
                                                            v[1]),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_contains_edge(copy,
                                                          e),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_first(copy,
                                                       &first)));
    D_TEST_REQUIRE(d_graph_vertex_equal(first,
                                        v[0]));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_get(copy,
                                                     v[2],
                                                     &value)));
    D_TEST_REQUIRE(value == 2);

    // the copy's changes are its own
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(copy,
                                                        v[0])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_contains_vertex(graph,
                                                            v[0]),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_graph_edge_count(graph) == 1u);
    d_graph_free(copy);
    copy = NULL;

    // the second copy fails: the first is dropped, nothing is made
    tally.copies  = 0;
    tally.drops   = 0;
    tally.fail_at = 2;
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_new_copy(graph,
                                                     &copy),
                                    D_CONTAINER_STATUS_NO_MEMORY));
    D_TEST_REQUIRE(copy == NULL);
    D_TEST_REQUIRE(tally.drops == 1);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_new_copy(NULL,
                                                     &copy),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_handle_reserve
  Reserving room.
  Tests the following:
  - reserve succeeds and changes no count, bound or handle
  - a count past the limits is FULL, and NULL is NULL_ARGUMENT
*/
bool
d_tests_graph_handle_reserve(void)
{
    struct dj_graph*          graph = d_tests_graph_make(D_GRAPH_FLAG_DIRECTED,
                                                         sizeof(int),
                                                         0u);
    struct dj_graph_vertex_id a     = d_graph_vertex_none();
    void*                     data  = NULL;
    void*                     after = NULL;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &a)));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_data(graph,
                                                      a,
                                                      &data)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reserve(graph,
                                                    1000u,
                                                    1000u),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE( (d_graph_vertex_count(graph) == 1u) &&
                    (d_graph_vertex_bound(graph) == 1u) );
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_data(graph,
                                                      a,
                                                      &after)));
    D_TEST_REQUIRE(data == after);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reserve(graph,
                                                    (size_t)
                                                        D_GRAPH_VERTEX_LIMIT +
                                                        1u,
                                                    0u),
                                    D_CONTAINER_STATUS_FULL));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reserve(NULL,
                                                    1u,
                                                    1u),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}
