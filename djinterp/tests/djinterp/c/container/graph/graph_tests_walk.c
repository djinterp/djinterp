/*******************************************************************************
* djinterp [container]                                        graph_tests_walk.c
*
* The graph suite, block "walk": iteration over a graph's vertices and edges
* in the order they were added, and over a vertex's edges, directed and
* undirected.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_tests_walk.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.30
*******************************************************************************/

#include "./graph_tests.h"  // corresponding header
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t
// std
#include <stddef.h>  // size_t, NULL


/**
 * @brief Walks a vertex's out-edges, recording each edge's slot.
 *
 * @param[in]  _graph   the graph.
 * @param[in]  _vertex  the vertex.
 * @param[out] _slots   receives the edges' slots, at most 8.
 * @return how many edges the walk gave; 99 if it gave more than 8.
 */
static
size_t
d_tests_graph_walk_out(
    const struct dj_graph*    _graph,
    struct dj_graph_vertex_id _vertex,
    uint32_t                  _slots[8]
)
{
    struct dj_graph_edge_id edge  = d_graph_edge_none();
    size_t                  count = 0u;

    // each edge the walk gives, until it ends
    if (d_container_failed(d_graph_out_first(_graph,
                                             _vertex,
                                             &edge)))
    {
        return 0u;
    }

    while (!d_graph_edge_is_none(edge))
    {
        if (count == 8u)
        {
            return 99u;
        }

        _slots[count] = edge.index;
        count        += 1u;

        if (!d_tests_graph_is(d_graph_out_next(_graph,
                                               _vertex,
                                               edge,
                                               &edge),
                              D_CONTAINER_STATUS_OK))
        {
            break;
        }
    }

    return count;
}

/*
d_tests_graph_walk_vertices
  The vertices in order.
  Tests the following:
  - first, next, last and prev follow the order added, past a removal
  - the ends are EMPTY; a stale handle is INDEX_RANGE; an empty graph has
    no first
*/
bool
d_tests_graph_walk_vertices(void)
{
    struct dj_graph*          graph = d_tests_graph_make(D_GRAPH_FLAG_DIRECTED,
                                                         0u,
                                                         0u);
    struct dj_graph_vertex_id v[4]  = { { 0u, 0u } };
    struct dj_graph_vertex_id at    = d_graph_vertex_none();

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_first(graph,
                                                         &at),
                                    D_CONTAINER_STATUS_EMPTY));

    // four vertices, the second removed
    for (size_t slot = 0u; slot < 4u; ++slot)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         NULL,
                                                         &v[slot])));
    }

    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[1])));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_first(graph,
                                                       &at)));
    D_TEST_REQUIRE(d_graph_vertex_equal(at,
                                        v[0]));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_next(graph,
                                                      at,
                                                      &at)));
    D_TEST_REQUIRE(d_graph_vertex_equal(at,
                                        v[2]));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_next(graph,
                                                      at,
                                                      &at)));
    D_TEST_REQUIRE(d_graph_vertex_equal(at,
                                        v[3]));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_next(graph,
                                                        at,
                                                        &at),
                                    D_CONTAINER_STATUS_EMPTY));
    D_TEST_REQUIRE(d_graph_vertex_is_none(at));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_last(graph,
                                                      &at)));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_prev(graph,
                                                      at,
                                                      &at)));
    D_TEST_REQUIRE(d_graph_vertex_equal(at,
                                        v[2]));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_prev(graph,
                                                      at,
                                                      &at)));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_prev(graph,
                                                        at,
                                                        &at),
                                    D_CONTAINER_STATUS_EMPTY));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_next(graph,
                                                        v[1],
                                                        &at),
                                    D_CONTAINER_STATUS_INDEX_RANGE));

    // a vertex added into the freed slot still comes last
    struct dj_graph_vertex_id reused = d_graph_vertex_none();

    D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                     NULL,
                                                     &reused)));
    D_TEST_REQUIRE(d_container_ok(d_graph_vertex_last(graph,
                                                      &at)));
    D_TEST_REQUIRE(d_graph_vertex_equal(at,
                                        reused));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_vertex_first(graph,
                                                         NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_walk_edges
  The edges in order.
  Tests the following:
  - first, next, last and prev follow the order added, past a removal
  - the ends are EMPTY; a stale handle is INDEX_RANGE
*/
bool
d_tests_graph_walk_edges(void)
{
    struct dj_graph_vertex_id v[6]  = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]  = { { 0u, 0u } };
    struct dj_graph*          graph = d_tests_graph_weighted(v,
                                                             e);
    struct dj_graph_edge_id   at    = d_graph_edge_none();

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_edge(graph,
                                                      e[1])));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_first(graph,
                                                     &at)));
    D_TEST_REQUIRE(d_graph_edge_equal(at,
                                      e[0]));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_next(graph,
                                                    at,
                                                    &at)));
    D_TEST_REQUIRE(d_graph_edge_equal(at,
                                      e[2]));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_last(graph,
                                                    &at)));
    D_TEST_REQUIRE(d_graph_edge_equal(at,
                                      e[5]));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_edge_next(graph,
                                                      at,
                                                      &at),
                                    D_CONTAINER_STATUS_EMPTY));
    D_TEST_REQUIRE(d_container_ok(d_graph_edge_prev(graph,
                                                    e[2],
                                                    &at)));
    D_TEST_REQUIRE(d_graph_edge_equal(at,
                                      e[0]));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_edge_prev(graph,
                                                      at,
                                                      &at),
                                    D_CONTAINER_STATUS_EMPTY));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_edge_next(graph,
                                                      e[1],
                                                      &at),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_walk_directed
  A directed graph's walks.
  Tests the following:
  - out_first and out_next give the edges a vertex is the source of, in
    order; in_first and in_next those it is the target of
  - a vertex without them is EMPTY at once
  - out_next from an edge that does not leave the vertex is INVALID_ARGUMENT,
    and a stale vertex INDEX_RANGE
*/
bool
d_tests_graph_walk_directed(void)
{
    struct dj_graph_vertex_id v[6]     = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]     = { { 0u, 0u } };
    struct dj_graph*          graph    = d_tests_graph_weighted(v,
                                                                e);
    struct dj_graph_edge_id   at       = d_graph_edge_none();
    uint32_t                  slots[8] = { 0u };

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_walk_out(graph,
                                          v[2],
                                          slots) == 2u);
    D_TEST_REQUIRE( (slots[0] == e[2].index) &&
                    (slots[1] == e[4].index) );
    D_TEST_REQUIRE(d_container_ok(d_graph_in_first(graph,
                                                   v[1],
                                                   &at)));
    D_TEST_REQUIRE(d_graph_edge_equal(at,
                                      e[0]));
    D_TEST_REQUIRE(d_container_ok(d_graph_in_next(graph,
                                                  v[1],
                                                  at,
                                                  &at)));
    D_TEST_REQUIRE(d_graph_edge_equal(at,
                                      e[2]));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_in_next(graph,
                                                    v[1],
                                                    at,
                                                    &at),
                                    D_CONTAINER_STATUS_EMPTY));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_out_first(graph,
                                                      v[4],
                                                      &at),
                                    D_CONTAINER_STATUS_EMPTY));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_in_first(graph,
                                                     v[5],
                                                     &at),
                                    D_CONTAINER_STATUS_EMPTY));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_out_next(graph,
                                                     v[0],
                                                     e[3],
                                                     &at),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[5])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_out_first(graph,
                                                      v[5],
                                                      &at),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_walk_undirected
  An undirected graph's walks.
  Tests the following:
  - out- and in-walks both give every edge at a vertex once: those it was
    given first, then the rest, a self-loop once and both parallels
*/
bool
d_tests_graph_walk_undirected(void)
{
    struct dj_graph*          graph    =
        d_tests_graph_make(D_GRAPH_FLAG_UNDIRECTED |
                               D_GRAPH_FLAG_PARALLEL |
                               D_GRAPH_FLAG_LOOPS,
                           0u,
                           0u);
    struct dj_graph_vertex_id v[3]     = { { 0u, 0u } };
    struct dj_graph_edge_id   e[4]     = { { 0u, 0u } };
    struct dj_graph_edge_id   at       = d_graph_edge_none();
    uint32_t                  slots[8] = { 0u };

    D_TEST_REQUIRE(graph != NULL);

    // three vertices
    for (size_t slot = 0u; slot < 3u; ++slot)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         NULL,
                                                         &v[slot])));
    }

    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[1],
                                                   v[0],
                                                   NULL,
                                                   &e[0])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[0],
                                                   NULL,
                                                   &e[1])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[2],
                                                   NULL,
                                                   &e[2])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[2],
                                                   v[0],
                                                   NULL,
                                                   &e[3])));

    D_TEST_REQUIRE(d_tests_graph_walk_out(graph,
                                          v[0],
                                          slots) == 4u);
    D_TEST_REQUIRE( (slots[0] == e[1].index)  &&
                    (slots[1] == e[2].index)  &&
                    (slots[2] == e[0].index)  &&
                    (slots[3] == e[3].index) );

    // the in-walk is the same walk
    D_TEST_REQUIRE(d_container_ok(d_graph_in_first(graph,
                                                   v[0],
                                                   &at)));
    D_TEST_REQUIRE(d_graph_edge_equal(at,
                                      e[1]));
    D_TEST_REQUIRE(d_tests_graph_walk_out(graph,
                                          v[2],
                                          slots) == 2u);
    D_TEST_REQUIRE( (slots[0] == e[3].index) &&
                    (slots[1] == e[2].index) );
    d_graph_free(graph);

    return true;
}
