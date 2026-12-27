/*******************************************************************************
* djinterp [container]                                 graph_layout_tests_tree.c
*
* The layout suite, block "tree": tidy trees, and trees wound about their
* roots.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_layout_tests_tree.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./graph_layout_tests.h"  // corresponding header

// std
#include <math.h>    // fabs, sqrt
#include <stdlib.h>  // calloc, free


/**
 * @brief Draws a tree: each node but the first linked to from an earlier one.
 *
 * @param[in,out] _state  the run the tree is drawn from.
 * @param[in]     _nodes  how many nodes.
 * @param[out]    _graph  receives the tree.
 */
static
void
d_internal_layout_tree(
    uint64_t*                     _state,
    uint32_t                      _nodes,
    struct dj_tests_layout_graph* _graph
)
{
    d_tests_layout_random(_state,
                          _nodes,
                          _nodes - 1u,
                          _graph);

    for (uint32_t link = 0u; link < _graph->link_count; ++link)
    {
        d_tests_layout_join(_state,
                            _graph,
                            link,
                            d_tests_layout_next(_state,
                                                link + 1u),
                            link + 1u);
    }

    return;
}

/*
d_tests_layout_tree_middle
  A parent's place.
  Tests the following:
  - over 30 trees drawn downward, a parent's middle is half way between its
    first child's and its last's
  - children stand from left to right in their links' order, one level below
*/
bool
d_tests_layout_tree_middle(void)
{
    uint64_t                       state = 0x9E3779B97F4A7C15ull;
    struct dj_tests_layout_graph   graph;    // filled before it is read
    struct dj_graph_layout_options options;  // filled before it is read

    d_graph_layout_options_init(&options);
    options.kind      = D_GRAPH_LAYOUT_TREE;
    options.direction = D_GRAPH_LAYOUT_DOWN;

    for (uint32_t round = 0u; round < 30u; ++round)
    {
        d_internal_layout_tree(&state,
                               2u + (2u * round),
                               &graph);

        struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                             &options);

        D_TEST_REQUIRE(layout != NULL);

        for (uint32_t node = 0u; node < graph.node_count; ++node)
        {
            const struct dj_graph_layout_point at       =
                d_graph_layout_position(layout,
                                        node);
            double                             first    = 0.0;
            double                             last     = 0.0;
            uint32_t                           children = 0u;

            for (uint32_t link = 0u; link < graph.link_count; ++link)
            {
                if (graph.links[link].from == node)
                {
                    const uint32_t                     to    =
                        graph.links[link].to;
                    const uint32_t                     layer =
                        d_graph_layout_layer(layout,
                                             node);
                    const struct dj_graph_layout_point child =
                        d_graph_layout_position(layout,
                                                to);

                    D_TEST_REQUIRE( (children == 0u) ||
                                    (child.x > last) );
                    D_TEST_REQUIRE(d_graph_layout_layer(layout,
                                                        to) == (layer + 1u));
                    D_TEST_REQUIRE(child.y > at.y);
                    first     = (children == 0u) ? child.x : first;
                    last      = child.x;
                    children += 1u;
                }
            }

            D_TEST_REQUIRE( (children == 0u) ||
                            (fabs(((first + last) / 2.0) - at.x) < 1e-6) );
        }

        d_graph_layout_free(layout);
    }

    return true;
}

/*
d_tests_layout_tree_alike
  Subtrees of one shape.
  Tests the following:
  - two copies of a subtree, under different parents and beside different
    siblings, put every node at the same place from their own root
*/
bool
d_tests_layout_tree_alike(void)
{
    // each copy: a > b c, b > d e f; at 2 and at 11, under 0 and under 9
    static const uint32_t          shape[5][2] =
        { { 0u, 1u }, { 0u, 2u }, { 1u, 3u }, { 1u, 4u }, { 1u, 5u } };
    static const uint32_t          rest[6][2] =
        { { 0u, 1u }, { 0u, 2u }, { 0u, 9u }, { 9u, 8u }, { 9u, 10u },
          { 9u, 11u } };
    struct dj_graph_layout_node    nodes[17];  // filled before they are read
    struct dj_graph_layout_link    links[16];  // filled before they are read
    struct dj_graph_layout_options options;    // filled before it is read
    struct dj_graph_layout*        layout = NULL;
    uint32_t                       count  = 0u;

    for (uint32_t node = 0u; node < 17u; ++node)
    {
        const struct dj_graph_layout_node box =
            { (node == 10u) ? 90.0 : 30.0, 20.0, 0u };

        nodes[node] = box;
    }

    for (uint32_t link = 0u; link < 16u; ++link)
    {
        const uint32_t  base = (link < 11u) ? 2u : 11u;
        const uint32_t* pair =
            (link < 6u) ? rest[link] : shape[(link - 6u) % 5u];
        const struct dj_graph_layout_link made =
            { ((link < 6u)
               ? 0u
               : base) + pair[0], ((link < 6u)
               ? 0u
               : base) + pair[1], 0.0, 0.0 };

        links[count++] = made;
    }

    d_graph_layout_options_init(&options);
    options.kind      = D_GRAPH_LAYOUT_TREE;
    options.direction = D_GRAPH_LAYOUT_DOWN;
    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     17u,
                                                     links,
                                                     count,
                                                     &options,
                                                     &layout)));

    const struct dj_graph_layout_point first  = d_graph_layout_position(layout,
                                                                        2u);
    const struct dj_graph_layout_point second = d_graph_layout_position(layout,
                                                                        11u);

    for (uint32_t node = 1u; node < 6u; ++node)
    {
        const struct dj_graph_layout_point one   = d_graph_layout_position(
                                                       layout,
                                                       2u + node);
        const struct dj_graph_layout_point other = d_graph_layout_position(
                                                       layout,
                                                       11u + node);

        D_TEST_EXPECT(fabs((one.x - first.x) - (other.x - second.x)) < 1e-9);
        D_TEST_EXPECT(fabs((one.y - first.y) - (other.y - second.y)) < 1e-9);
    }

    d_graph_layout_free(layout);

    return true;
}

/*
d_tests_layout_tree_roots
  Where a tree is hung from.
  Tests the following:
  - the node no link leads to; every such node, side by side, where there are
    several
  - the node that asks, its links followed backward
  - a ring, which has no such node, from its first
  - without a direction, the middle of the longest path
*/
bool
d_tests_layout_tree_roots(void)
{
    struct dj_graph_layout_node       nodes[5] =
        { { 9.0, 9.0, 0u }, { 9.0, 9.0, 0u }, { 9.0, 9.0, 0u },
          { 9.0, 9.0, 0u }, { 9.0, 9.0, 0u } };
    const struct dj_graph_layout_link path[4] =
        { { 4u, 3u, 0.0, 0.0 }, { 3u, 2u, 0.0, 0.0 }, { 2u, 1u, 0.0, 0.0 },
          { 1u, 0u, 0.0, 0.0 } };
    const struct dj_graph_layout_link two[3] =
        { { 0u, 2u, 0.0, 0.0 }, { 1u, 2u, 0.0, 0.0 }, { 1u, 3u, 0.0, 0.0 } };
    const struct dj_graph_layout_link ring[3] =
        { { 0u, 1u, 0.0, 0.0 }, { 1u, 2u, 0.0, 0.0 }, { 2u, 0u, 0.0, 0.0 } };
    struct dj_graph_layout_options options;  // filled before it is read
    struct dj_graph_layout*        layout = NULL;

    d_graph_layout_options_init(&options);
    options.kind = D_GRAPH_LAYOUT_TREE;

    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     5u,
                                                     path,
                                                     4u,
                                                     &options,
                                                     &layout)));
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       4u) == 0u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       0u) == 4u);
    d_graph_layout_free(layout);

    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     4u,
                                                     two,
                                                     3u,
                                                     &options,
                                                     &layout)));
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       0u) == 0u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       1u) == 0u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       2u) == 1u);
    D_TEST_EXPECT(d_graph_layout_layer_count(layout) == 2u);
    D_TEST_EXPECT(d_graph_layout_position(layout,
                                          0u).x == d_graph_layout_position(
                                                       layout,
                                                       1u).x);
    d_graph_layout_free(layout);

    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     3u,
                                                     ring,
                                                     3u,
                                                     &options,
                                                     &layout)));
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       0u) == 0u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       2u) == 2u);
    d_graph_layout_free(layout);

    options.flags = D_GRAPH_LAYOUT_FLAG_UNDIRECTED;
    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     5u,
                                                     path,
                                                     4u,
                                                     &options,
                                                     &layout)));
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       2u) == 0u);
    D_TEST_EXPECT(d_graph_layout_layer_count(layout) == 3u);
    d_graph_layout_free(layout);

    options.flags  = D_GRAPH_LAYOUT_FLAG_NONE;
    nodes[1].flags = D_GRAPH_LAYOUT_NODE_FIRST;
    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     5u,
                                                     path,
                                                     4u,
                                                     &options,
                                                     &layout)));
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       1u) == 0u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       0u) == 1u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       4u) == 3u);
    d_graph_layout_free(layout);

    return true;
}

/*
d_tests_layout_tree_deep
  A deep tree.
  Tests the following:
  - a chain of 100000 nodes, tidy and wound: no call goes deeper for a deeper
    tree
*/
bool
d_tests_layout_tree_deep(void)
{
    const uint32_t                 count = 100000u;
    struct dj_graph_layout_node*   nodes = (struct dj_graph_layout_node*)calloc(
        count,
        sizeof(struct dj_graph_layout_node));
    struct dj_graph_layout_link*   links = (struct dj_graph_layout_link*)calloc(
        count,
        sizeof(struct dj_graph_layout_link));
    struct dj_graph_layout_options options;  // filled before it is read

    D_TEST_REQUIRE( (nodes != NULL) &&
                    (links != NULL) );
    d_graph_layout_options_init(&options);
    options.layer_gap = 1.0;

    for (uint32_t link = 0u; (link + 1u) < count; ++link)
    {
        links[link].from = link;
        links[link].to   = link + 1u;
    }

    for (int kind = D_GRAPH_LAYOUT_TREE; kind <= D_GRAPH_LAYOUT_RADIAL; ++kind)
    {
        struct dj_graph_layout* layout = NULL;

        options.kind = (enum dj_graph_layout_kind)kind;
        D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                         count,
                                                         links,
                                                         count - 1u,
                                                         &options,
                                                         &layout)));
        D_TEST_EXPECT(d_graph_layout_layer(layout,
                                           count - 1u) == (count - 1u));
        d_graph_layout_free(layout);
    }

    free(nodes);
    free(links);

    return true;
}

/*
d_tests_layout_tree_radial
  A tree wound about its root.
  Tests the following:
  - over 20 trees, nodes of one level are as far from the root as each other,
    and each level farther than the last
  - the root's first child is straight above it
*/
bool
d_tests_layout_tree_radial(void)
{
    uint64_t                       state = 0xD1B54A32D192ED03ull;
    struct dj_tests_layout_graph   graph;    // filled before it is read
    struct dj_graph_layout_options options;  // filled before it is read

    d_graph_layout_options_init(&options);
    options.kind = D_GRAPH_LAYOUT_RADIAL;

    for (uint32_t round = 0u; round < 20u; ++round)
    {
        double radius[D_TESTS_LAYOUT_NODES] = { 0.0 };

        d_internal_layout_tree(&state,
                               3u + (3u * round),
                               &graph);

        struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                             &options);

        D_TEST_REQUIRE(layout != NULL);

        const struct dj_graph_layout_point root  = d_graph_layout_position(
                                                       layout,
                                                       0u);
        const struct dj_graph_layout_point child = d_graph_layout_position(
                                                       layout,
                                                       1u);

        D_TEST_REQUIRE(fabs(child.x - root.x) < 1e-6);
        D_TEST_REQUIRE(child.y < root.y);

        for (uint32_t node = 1u; node < graph.node_count; ++node)
        {
            const struct dj_graph_layout_point at       =
                d_graph_layout_position(layout,
                                        node);
            const uint32_t                     level    = d_graph_layout_layer(
                                                              layout,
                                                              node);
            const double                       distance =
                sqrt(((at.x - root.x) * (at.x - root.x)) +
                     ((at.y - root.y) * (at.y - root.y)));

            radius[level] = (radius[level] > 0.0) ? radius[level] : distance;
            D_TEST_REQUIRE(fabs(radius[level] - distance) < 1e-6);
        }

        for (uint32_t level = 1u;
             level < d_graph_layout_layer_count(layout);
             ++level)
        {
            D_TEST_REQUIRE(radius[level] > radius[level - 1u]);
        }

        d_graph_layout_free(layout);
    }

    return true;
}
