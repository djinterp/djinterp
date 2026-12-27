/*******************************************************************************
* djinterp [container]                                      graph_layout_tests.h
*
* The suite for graph_layout.h in DTest's C face (modules/test/c/test_suite.h):
* what every layout promises, then each kind's own.
*   What a layout claims is worked out again here by a slower way: the total
* length of its links against every layering there is, its crossings against
* every pair of links, and its boxes against each other. The graphs are drawn
* from a run of numbers that is the same on every machine.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_layout_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FIXTURE
    -------
    1.  Graphs
         1.  D_TESTS_LAYOUT_NODES
         2.  D_TESTS_LAYOUT_LINKS
         3.  dj_tests_layout_graph
         4.  d_tests_layout_next
         5.  d_tests_layout_join
         6.  d_tests_layout_random
    2.  Checks
         1.  d_tests_layout_make
         2.  d_tests_layout_apart
2.  TESTS
    -----
    1.  Every layout (graph_layout_tests_every.c)
    2.  Layers (graph_layout_tests_layered.c)
    3.  Trees (graph_layout_tests_tree.c)
    4.  Springs, circles and grids (graph_layout_tests_spring.c)
3.  SPEC
    ----
    1.  The blocks
    2.  The provider
         1.  d_tests_graph_layout_spec
*/

#ifndef DJINTERP_TESTS_C_CONTAINER_GRAPH_LAYOUT_TESTS_H
#define DJINTERP_TESTS_C_CONTAINER_GRAPH_LAYOUT_TESTS_H 1

// std
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/c/container/container_codes.h"  // codes
#include "../../../../../inc/djinterp/c/container/graph/graph.h"  // graph
#include "../../../../../inc/djinterp/c/container/graph/graph_layout.h"  // all
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  FIXTURE
//==============================================================================

// 1.1    Graphs
//------------------------------------------------------------------------------
// 1.1.1
// D_TESTS_LAYOUT_NODES
//   constant: the most nodes a test's graph has.
#define D_TESTS_LAYOUT_NODES 64u

// 1.1.2
// D_TESTS_LAYOUT_LINKS
//   constant: the most links it has.
#define D_TESTS_LAYOUT_LINKS 160u

// 1.1.3
// dj_tests_layout_graph
//   struct: a graph to lay out, as d_graph_layout_new takes it.
struct dj_tests_layout_graph
{
    struct dj_graph_layout_node nodes[D_TESTS_LAYOUT_NODES];
    struct dj_graph_layout_link links[D_TESTS_LAYOUT_LINKS];
    uint32_t                    node_count;
    uint32_t                    link_count;
};

// 1.1.4
/**
 * @brief The next of a run of numbers, the same on every machine.
 *
 * @param[in,out] _state  the run's state; not 0.
 * @param[in]     _below  what the number is below; not 0.
 * @return the number.
 */
uint32_t
d_tests_layout_next(
    uint64_t* _state,
    uint32_t  _below
);

// 1.1.5
/**
 * @brief Makes one of a graph's links join two nodes, attached anywhere on
 *        their sides.
 *
 * @param[in,out] _state  the run the places are drawn from.
 * @param[in,out] _graph  the graph, its nodes' sizes set.
 * @param[in]     _link   the link's number.
 * @param[in]     _from   its first node.
 * @param[in]     _to     its second.
 */
void
d_tests_layout_join(
    uint64_t*                     _state,
    struct dj_tests_layout_graph* _graph,
    uint32_t                      _link,
    uint32_t                      _from,
    uint32_t                      _to
);

// 1.1.6
/**
 * @brief Draws a graph: nodes of many sizes, and links from a node to a later
 *        one, attached anywhere on their sides.
 *
 * @param[in,out] _state  the run the graph is drawn from.
 * @param[in]     _nodes  how many nodes.
 * @param[in]     _links  how many links.
 * @param[out]    _graph  receives the graph.
 */
void
d_tests_layout_random(
    uint64_t*                     _state,
    uint32_t                      _nodes,
    uint32_t                      _links,
    struct dj_tests_layout_graph* _graph
);

// 1.2    Checks
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Lays a test's graph out.
 *
 * @param[in] _graph    the graph.
 * @param[in] _options  how; NULL for the defaults.
 * @return the layout, or NULL where it failed.
 */
struct dj_graph_layout*
d_tests_layout_make(
    const struct dj_tests_layout_graph*   _graph,
    const struct dj_graph_layout_options* _options
);

// 1.2.2
/**
 * @brief Whether every two boxes of a layout are a gap apart one way or the
 *        other, and every box lies within its extent.
 *
 * @param[in] _graph   the graph.
 * @param[in] _layout  its layout.
 * @param[in] _gap     the gap.
 * @return true if they are.
 */
bool
d_tests_layout_apart(
    const struct dj_tests_layout_graph* _graph,
    const struct dj_graph_layout*       _layout,
    double                              _gap
);


//==============================================================================
// 2.  TESTS
//==============================================================================

// 2.1    Every layout (graph_layout_tests_every.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests what is refused.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_every_refused(void);

/**
 * @brief Tests the smallest graphs.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_every_empty(void);

/**
 * @brief Tests that boxes stay apart.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_every_apart(void);

/**
 * @brief Tests that a layout can be made again.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_every_same(void);

/**
 * @brief Tests corners on a grid.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_every_grid(void);

/**
 * @brief Tests the directions.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_every_direction(void);

/**
 * @brief Tests a layout over a dj_graph.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_every_graph(void);

/**
 * @brief Tests numbers that name nothing, and copies.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_every_absent(void);

// 2.2    Layers (graph_layout_tests_layered.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests that links run forward.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_layered_forward(void);

/**
 * @brief Tests the links' total length.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_layered_shortest(void);

/**
 * @brief Tests a graph with cycles.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_layered_cycle(void);

/**
 * @brief Tests how few links run back.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_layered_fewest(void);

/**
 * @brief Tests nodes that ask to be first or last.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_layered_ends(void);

/**
 * @brief Tests the count of crossings.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_layered_crossings(void);

/**
 * @brief Tests links that pass a layer.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_layered_routes(void);

/**
 * @brief Tests links that attach off the middle.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_layered_ports(void);

// 2.3    Trees (graph_layout_tests_tree.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests a parent's place.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_tree_middle(void);

/**
 * @brief Tests subtrees of one shape.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_tree_alike(void);

/**
 * @brief Tests where a tree is hung from.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_tree_roots(void);

/**
 * @brief Tests a very deep tree.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_tree_deep(void);

/**
 * @brief Tests a tree wound about its root.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_tree_radial(void);

// 2.4    Springs, circles and grids (graph_layout_tests_spring.c)
//------------------------------------------------------------------------------
/**
 * @brief Tests a path.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_spring_path(void);

/**
 * @brief Tests seeds.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_spring_seed(void);

/**
 * @brief Tests a large part.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_spring_large(void);

/**
 * @brief Tests a ring.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_circle_ring(void);

/**
 * @brief Tests the count of crossings on a circle.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_circle_crossings(void);

/**
 * @brief Tests a grid.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_layout_grid_rows(void);


//==============================================================================
// 3.  SPEC
//==============================================================================

#ifdef DTEST_SPEC_MODE

// 3.1    The blocks
//------------------------------------------------------------------------------
// dj_internal_tests_layout_every_rows
//   constant: the first block's rows.
static const struct dj_test_case_spec dj_internal_tests_layout_every_rows[] =
{
    D_TEST_CASE(d_tests_layout_every_refused,
                "NULL, options and links out of range are refused by name"),
    D_TEST_CASE(d_tests_layout_every_empty,
                "no nodes, one node, a loop, and NULL read as nothing"),
    D_TEST_CASE(d_tests_layout_every_apart,
                "no two boxes meet, in any kind, over graphs of every size"),
    D_TEST_CASE(d_tests_layout_every_same,
                "the same input gives the same layout, to the bit"),
    D_TEST_CASE(d_tests_layout_every_grid,
                "every corner is on the grid asked for"),
    D_TEST_CASE(d_tests_layout_every_direction,
                "left mirrors right, and down turns it on its side"),
    D_TEST_CASE(d_tests_layout_every_graph,
                "a dj_graph's vertices and edges, by their indices"),
    D_TEST_CASE(d_tests_layout_every_absent,
                "numbers with gaps move nothing, and a copy is the same")
};

// dj_internal_tests_layout_layered_rows
//   constant: the layers' rows.
static const struct dj_test_case_spec dj_internal_tests_layout_layered_rows[] =
{
    D_TEST_CASE(d_tests_layout_layered_forward,
                "every link runs to a later layer, and right"),
    D_TEST_CASE(d_tests_layout_layered_shortest,
                "no layering makes the links shorter in total"),
    D_TEST_CASE(d_tests_layout_layered_cycle,
                "a cycle is cut once, and its nodes are still apart"),
    D_TEST_CASE(d_tests_layout_layered_fewest,
                "a link of two circles runs back, and not one of each"),
    D_TEST_CASE(d_tests_layout_layered_ends,
                "a node that asks is first or last, where its links let it"),
    D_TEST_CASE(d_tests_layout_layered_crossings,
                "the crossings counted are the ones drawn"),
    D_TEST_CASE(d_tests_layout_layered_routes,
                "a long link passes no box, and is level where it passes"),
    D_TEST_CASE(d_tests_layout_layered_ports,
                "a chain runs level between its ports, whatever the sizes")
};

// dj_internal_tests_layout_tree_rows
//   constant: the trees' rows.
static const struct dj_test_case_spec dj_internal_tests_layout_tree_rows[] =
{
    D_TEST_CASE(d_tests_layout_tree_middle,
                "a parent stands over the middle of its children, in order"),
    D_TEST_CASE(d_tests_layout_tree_alike,
                "subtrees of one shape are drawn alike"),
    D_TEST_CASE(d_tests_layout_tree_roots,
                "a root that asks, several roots, and no direction"),
    D_TEST_CASE(d_tests_layout_tree_deep,
                "a tree a hundred thousand deep"),
    D_TEST_CASE(d_tests_layout_tree_radial,
                "each level on a circle of its own, about the root")
};

// dj_internal_tests_layout_spring_rows
//   constant: the last block's rows.
static const struct dj_test_case_spec dj_internal_tests_layout_spring_rows[] =
{
    D_TEST_CASE(d_tests_layout_spring_path,
                "a path is laid out straight, each link its own length"),
    D_TEST_CASE(d_tests_layout_spring_seed,
                "another seed gives another layout, no worse"),
    D_TEST_CASE(d_tests_layout_spring_large,
                "a mesh past the pairs' limit keeps its shape"),
    D_TEST_CASE(d_tests_layout_circle_ring,
                "a ring's nodes in its order, on one circle, none crossing"),
    D_TEST_CASE(d_tests_layout_circle_crossings,
                "the crossings counted are the ones drawn"),
    D_TEST_CASE(d_tests_layout_grid_rows,
                "rows in order, columns lined up, near the shape asked for")
};

// dj_internal_tests_layout_blocks
//   constant: the suite's blocks.
static const struct dj_test_block_spec dj_internal_tests_layout_blocks[] =
{
    { "every",
      "what every layout promises",
      dj_internal_tests_layout_every_rows,
      D_ARRAY_COUNT(dj_internal_tests_layout_every_rows) },
    { "layered",
      "layers, their order, and links that pass them",
      dj_internal_tests_layout_layered_rows,
      D_ARRAY_COUNT(dj_internal_tests_layout_layered_rows) },
    { "tree",
      "tidy trees, and trees wound about their roots",
      dj_internal_tests_layout_tree_rows,
      D_ARRAY_COUNT(dj_internal_tests_layout_tree_rows) },
    { "spring",
      "springs, circles and grids",
      dj_internal_tests_layout_spring_rows,
      D_ARRAY_COUNT(dj_internal_tests_layout_spring_rows) }
};

// 3.2    The provider
//------------------------------------------------------------------------------
// dj_internal_tests_layout_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_layout_module =
{
    "graph_layout",
    "c/container/graph/graph_layout.h: where a graph's vertices go",
    dj_internal_tests_layout_blocks,
    D_ARRAY_COUNT(dj_internal_tests_layout_blocks)
};

// 3.2.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_graph_layout_spec(void)
{
    return &dj_internal_tests_layout_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_CONTAINER_GRAPH_LAYOUT_TESTS_H
