/*******************************************************************************
* djinterp [container]                                    graph_tests_traverse.c
*
* The graph suite, block "traverse": graph_traverse.h's searches, each run
* over the suite's graph with a logging visitor and its log compared with the
* one worked out by hand, and its reachability questions.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_tests_traverse.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.30
*******************************************************************************/

#include "./graph_tests.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t


/*
d_tests_graph_traverse_bfs
  Breadth-first, along the edges.
  Tests the following:
  - each vertex is discovered at its depth, in the order the queue gives
  - an edge to a vertex reached before is a non-tree edge
  - a vertex finishes once its edges are met
*/
bool
d_tests_graph_traverse_bfs(void)
{
    struct dj_graph_vertex_id     v[6]    = { { 0u, 0u } };
    struct dj_graph_edge_id       e[6]    = { { 0u, 0u } };
    struct dj_graph*              graph   = d_tests_graph_weighted(v,
                                                                   e);
    struct dj_tests_graph_log     log     = { { '\0' }, 0u, 0u, 0u };
    const struct dj_graph_visitor visitor = d_tests_graph_log_visitor(&log);

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_bfs(graph,
                                                v[0],
                                                D_GRAPH_DIRECTION_OUT,
                                                &visitor),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE_TEXT(d_test_text_cstr(log.text),
                        d_test_text_cstr("+0@0 T0>1 +1@1 T0>2 +2@1 -0 T1>3 "
                                         "+3@2 -1 N2>1 N2>3 -2 T3>4 +4@3 -3 "
                                         "-4"));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_traverse_dfs
  Depth-first, along the edges and against them.
  Tests the following:
  - along: tree edges, then the cross edges of the second branch
  - against, from 4: a cross edge into a finished branch, and a forward
    edge to a finished descendant
*/
bool
d_tests_graph_traverse_dfs(void)
{
    struct dj_graph_vertex_id v[6]    = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]    = { { 0u, 0u } };
    struct dj_graph*          graph   = d_tests_graph_weighted(v,
                                                               e);
    struct dj_tests_graph_log log     = { { '\0' }, 0u, 0u, 0u };
    struct dj_graph_visitor   visitor = d_tests_graph_log_visitor(&log);

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_dfs(graph,
                                                v[0],
                                                D_GRAPH_DIRECTION_OUT,
                                                &visitor),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE_TEXT(d_test_text_cstr(log.text),
                        d_test_text_cstr("+0@0 T0>1 +1@1 T1>3 +3@2 T3>4 "
                                         "+4@3 -4 -3 -1 T0>2 +2@1 C2>1 C2>3 "
                                         "-2 -0"));

    visitor = d_tests_graph_log_visitor(&log);
    D_TEST_REQUIRE(d_container_ok(d_graph_dfs(graph,
                                              v[4],
                                              D_GRAPH_DIRECTION_IN,
                                              &visitor)));
    D_TEST_REQUIRE_TEXT(d_test_text_cstr(log.text),
                        d_test_text_cstr("+4@0 T4>3 +3@1 T3>1 +1@2 T1>0 "
                                         "+0@3 -0 T1>2 +2@3 C2>0 -2 -1 F3>2 "
                                         "-3 -4"));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_traverse_both
  Searching both ways.
  Tests the following:
  - depth-first meets each edge once: tree edges and back edges only, the
    edge that reached a vertex skipped from it
  - breadth-first meets each edge once: tree edges and non-tree edges
*/
bool
d_tests_graph_traverse_both(void)
{
    struct dj_graph_vertex_id v[6]    = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]    = { { 0u, 0u } };
    struct dj_graph*          graph   = d_tests_graph_weighted(v,
                                                               e);
    struct dj_tests_graph_log log     = { { '\0' }, 0u, 0u, 0u };
    struct dj_graph_visitor   visitor = d_tests_graph_log_visitor(&log);

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_dfs(graph,
                                              v[0],
                                              D_GRAPH_DIRECTION_BOTH,
                                              &visitor)));
    D_TEST_REQUIRE_TEXT(d_test_text_cstr(log.text),
                        d_test_text_cstr("+0@0 T0>1 +1@1 T1>3 +3@2 T3>4 "
                                         "+4@3 -4 T3>2 +2@3 B2>1 B2>0 -2 -3 "
                                         "-1 -0"));

    visitor = d_tests_graph_log_visitor(&log);
    D_TEST_REQUIRE(d_container_ok(d_graph_bfs(graph,
                                              v[0],
                                              D_GRAPH_DIRECTION_BOTH,
                                              &visitor)));
    D_TEST_REQUIRE_TEXT(d_test_text_cstr(log.text),
                        d_test_text_cstr("+0@0 T0>1 +1@1 T0>2 +2@1 -0 T1>3 "
                                         "+3@2 N1>2 -1 N2>3 -2 T3>4 +4@3 -3 "
                                         "-4"));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_traverse_all
  The whole graph, and a search stopped.
  Tests the following:
  - dfs_all and bfs_all root a search at each vertex not yet reached, in
    the order added, at depth 0
  - a visitor's call returning false ends the search there, which is still
    OK
*/
bool
d_tests_graph_traverse_all(void)
{
    struct dj_graph_vertex_id v[6]    = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]    = { { 0u, 0u } };
    struct dj_graph*          graph   = d_tests_graph_weighted(v,
                                                               e);
    struct dj_tests_graph_log log     = { { '\0' }, 0u, 0u, 0u };
    struct dj_graph_visitor   visitor = d_tests_graph_log_visitor(&log);

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_container_ok(d_graph_dfs_all(graph,
                                                  D_GRAPH_DIRECTION_OUT,
                                                  &visitor)));
    D_TEST_REQUIRE_TEXT(d_test_text_cstr(log.text),
                        d_test_text_cstr("+0@0 T0>1 +1@1 T1>3 +3@2 T3>4 "
                                         "+4@3 -4 -3 -1 T0>2 +2@1 C2>1 C2>3 "
                                         "-2 -0 +5@0 -5"));

    visitor = d_tests_graph_log_visitor(&log);
    D_TEST_REQUIRE(d_container_ok(d_graph_bfs_all(graph,
                                                  D_GRAPH_DIRECTION_IN,
                                                  &visitor)));
    D_TEST_REQUIRE_TEXT(d_test_text_cstr(log.text),
                        d_test_text_cstr("+0@0 -0 +1@0 N1>0 T1>2 +2@1 -1 "
                                         "N2>0 -2 +3@0 N3>1 N3>2 -3 +4@0 "
                                         "N4>3 -4 +5@0 -5"));

    // the third call ends the search
    log.stop_after = 3u;
    visitor        = d_tests_graph_log_visitor(&log);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_dfs_all(graph,
                                                    D_GRAPH_DIRECTION_OUT,
                                                    &visitor),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE_TEXT(d_test_text_cstr(log.text),
                        d_test_text_cstr("+0@0 T0>1 +1@1"));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_traverse_errors
  What a search refuses.
  Tests the following:
  - a NULL graph or visitor is NULL_ARGUMENT, a stale source INDEX_RANGE,
    and a direction the enum does not name INVALID_ARGUMENT
  - a visitor without callbacks is a search that only reaches
*/
bool
d_tests_graph_traverse_errors(void)
{
    struct dj_graph_vertex_id     v[6]   = { { 0u, 0u } };
    struct dj_graph_edge_id       e[6]   = { { 0u, 0u } };
    struct dj_graph*              graph  = d_tests_graph_weighted(v,
                                                                  e);
    const struct dj_graph_visitor silent = { NULL, NULL, NULL, NULL };
    const enum dj_graph_direction askew  = (enum dj_graph_direction)7;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_bfs(NULL,
                                                v[0],
                                                D_GRAPH_DIRECTION_OUT,
                                                &silent),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_dfs(graph,
                                                v[0],
                                                D_GRAPH_DIRECTION_OUT,
                                                NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_bfs(graph,
                                                v[0],
                                                askew,
                                                &silent),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_dfs_all(graph,
                                                    askew,
                                                    &silent),
                                    D_CONTAINER_STATUS_INVALID_ARGUMENT));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_bfs_all(graph,
                                                    D_GRAPH_DIRECTION_BOTH,
                                                    &silent),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[3])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_dfs(graph,
                                                v[3],
                                                D_GRAPH_DIRECTION_OUT,
                                                &silent),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_bfs(graph,
                                                v[3],
                                                D_GRAPH_DIRECTION_OUT,
                                                &silent),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    d_graph_free(graph);

    return true;
}

/*
d_tests_graph_traverse_reach
  Reachability.
  Tests the following:
  - is_reachable along, against and both ways; a vertex reaches itself
  - reachable gives the vertices in the order reached, the start first, or
    FULL with a count of 0 where they do not fit
  - stale vertices are INDEX_RANGE
*/
bool
d_tests_graph_traverse_reach(void)
{
    struct dj_graph_vertex_id v[6]   = { { 0u, 0u } };
    struct dj_graph_edge_id   e[6]   = { { 0u, 0u } };
    struct dj_graph*          graph  = d_tests_graph_weighted(v,
                                                              e);
    struct dj_graph_vertex_id out[6] = { { 0u, 0u } };
    size_t                    count  = 99u;

    D_TEST_REQUIRE(graph != NULL);
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_reachable(graph,
                                                         v[0],
                                                         v[4],
                                                         D_GRAPH_DIRECTION_OUT),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_reachable(graph,
                                                         v[4],
                                                         v[0],
                                                         D_GRAPH_DIRECTION_OUT),
                                    D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_reachable(graph,
                                                         v[4],
                                                         v[0],
                                                         D_GRAPH_DIRECTION_IN),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_is_reachable(graph,
                                              v[1],
                                              v[2],
                                              D_GRAPH_DIRECTION_BOTH),
                         D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(
        d_tests_graph_is(d_graph_is_reachable(graph,
                                              v[5],
                                              v[0],
                                              D_GRAPH_DIRECTION_BOTH),
                         D_CONTAINER_STATUS_NO));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_reachable(graph,
                                                         v[5],
                                                         v[5],
                                                         D_GRAPH_DIRECTION_OUT),
                                    D_CONTAINER_STATUS_OK));

    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reachable(graph,
                                                      v[2],
                                                      D_GRAPH_DIRECTION_OUT,
                                                      out,
                                                      6u,
                                                      &count),
                                    D_CONTAINER_STATUS_OK));
    D_TEST_REQUIRE(count == 4u);
    D_TEST_REQUIRE( (d_graph_vertex_equal(out[0],
                                          v[2]))  &&
                    (d_graph_vertex_equal(out[1],
                                          v[1]))  &&
                    (d_graph_vertex_equal(out[2],
                                          v[3]))  &&
                    (d_graph_vertex_equal(out[3],
                                          v[4])) );
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reachable(graph,
                                                      v[2],
                                                      D_GRAPH_DIRECTION_OUT,
                                                      out,
                                                      3u,
                                                      &count),
                                    D_CONTAINER_STATUS_FULL));
    D_TEST_REQUIRE(count == 0u);

    // a stale vertex is no place to start or to seek
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[5])));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reachable(graph,
                                                      v[5],
                                                      D_GRAPH_DIRECTION_OUT,
                                                      out,
                                                      6u,
                                                      &count),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_is_reachable(graph,
                                                         v[0],
                                                         v[5],
                                                         D_GRAPH_DIRECTION_OUT),
                                    D_CONTAINER_STATUS_INDEX_RANGE));
    D_TEST_REQUIRE(d_tests_graph_is(d_graph_reachable(graph,
                                                      v[0],
                                                      D_GRAPH_DIRECTION_OUT,
                                                      out,
                                                      6u,
                                                      NULL),
                                    D_CONTAINER_STATUS_NULL_ARGUMENT));
    d_graph_free(graph);

    return true;
}
