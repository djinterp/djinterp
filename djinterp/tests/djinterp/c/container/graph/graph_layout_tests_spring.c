/*******************************************************************************
* djinterp [container]                               graph_layout_tests_spring.c
*
* The layout suite, block "spring": the layouts without a direction, springs,
* circles and grids.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_layout_tests_spring.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./graph_layout_tests.h"  // corresponding header

// std
#include <math.h>    // fabs, sqrt
#include <stdlib.h>  // calloc, free
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t


/**
 * @brief How far apart two nodes' middles are.
 *
 * @param[in] _layout  the layout.
 * @param[in] _a       one node.
 * @param[in] _b       the other.
 * @return the distance.
 */
static
double
d_internal_layout_between(
    const struct dj_graph_layout* _layout,
    size_t                        _a,
    size_t                        _b
)
{
    const struct dj_graph_layout_point a = d_graph_layout_position(_layout,
                                                                   _a);
    const struct dj_graph_layout_point b = d_graph_layout_position(_layout,
                                                                   _b);

    return sqrt(((a.x - b.x) * (a.x - b.x)) + ((a.y - b.y) * (a.y - b.y)));
}

/*
d_tests_layout_spring_path
  A path.
  Tests the following:
  - ten nodes in a row are laid out in a line across the page, each link as
    long as the gap and its nodes ask, within a part in a hundred
*/
bool
d_tests_layout_spring_path(void)
{
    struct dj_graph_layout_node    nodes[10];  // filled before it is read
    struct dj_graph_layout_link    links[9];   // filled before it is read
    struct dj_graph_layout_options options;    // filled before it is read
    struct dj_graph_layout*        layout = NULL;

    for (uint32_t node = 0u; node < 10u; ++node)
    {
        const struct dj_graph_layout_node box  = { 20.0, 20.0, 0u };
        const struct dj_graph_layout_link link = { node, node + 1u, 0.0, 0.0 };

        nodes[node] = box;

        if (node < 9u)
        {
            links[node] = link;
        }
    }

    d_graph_layout_options_init(&options);
    options.kind = D_GRAPH_LAYOUT_SPRING;
    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     10u,
                                                     links,
                                                     9u,
                                                     &options,
                                                     &layout)));

    for (uint32_t link = 0u; link < 9u; ++link)
    {
        D_TEST_EXPECT(fabs(d_internal_layout_between(layout,
                                                     link,
                                                     link + 1u) - 84.0) < 0.84);
    }

    D_TEST_EXPECT(fabs(d_internal_layout_between(layout,
                                                 0u,
                                                 9u) - (9.0 * 84.0)) < 7.6);
    D_TEST_EXPECT(d_graph_layout_extent(layout).x >
                  (20.0 * d_graph_layout_extent(layout).y / 2.0));
    d_graph_layout_free(layout);

    return true;
}

/**
 * @brief How far a layout's links are from the length they ask for, taken
 *        together.
 *
 * @param[in] _graph   the graph.
 * @param[in] _layout  its layout.
 * @return the mean of the squares of each link's part too long or too short.
 */
static
double
d_internal_layout_strain(
    const struct dj_tests_layout_graph* _graph,
    const struct dj_graph_layout*       _layout
)
{
    double sum = 0.0;

    for (uint32_t link = 0u; link < _graph->link_count; ++link)
    {
        const struct dj_graph_layout_node* from   =
            &_graph->nodes[_graph->links[link].from];
        const struct dj_graph_layout_node* to     =
            &_graph->nodes[_graph->links[link].to];
        const double                       length =
            64.0 +
            ((from->width + from->height + to->width + to->height) / 4.0);
        const double                       part   = (d_internal_layout_between(
            _layout,
            _graph->links[link].from,
            _graph->links[link].to) / length) - 1.0;

        sum += (part * part) / (double)_graph->link_count;
    }

    return sum;
}

/*
d_tests_layout_spring_seed
  Seeds.
  Tests the following:
  - a tree of thirty under six seeds, 0 among them: the layouts differ, and
    in each the links come out near the length they ask for
*/
bool
d_tests_layout_spring_seed(void)
{
    uint64_t                       state    = 0x9E3779B97F4A7C15ull;
    struct dj_tests_layout_graph   graph;    // filled before it is read
    struct dj_graph_layout_options options;  // filled before it is read
    double                         first[6] = { 0.0 };

    d_tests_layout_random(&state,
                          30u,
                          29u,
                          &graph);

    for (uint32_t link = 0u; link < 29u; ++link)
    {
        d_tests_layout_join(&state,
                            &graph,
                            link,
                            d_tests_layout_next(&state,
                                                link + 1u),
                            link + 1u);
        graph.nodes[link].width  = 20.0;
        graph.nodes[link].height = 20.0;
    }

    d_graph_layout_options_init(&options);
    options.kind = D_GRAPH_LAYOUT_SPRING;

    for (uint32_t seed = 0u; seed < 6u; ++seed)
    {
        options.seed = seed;

        struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                             &options);

        D_TEST_REQUIRE(layout != NULL);
        D_TEST_REQUIRE(d_tests_layout_apart(&graph,
                                            layout,
                                            0.0));
        D_TEST_EXPECT(d_internal_layout_strain(&graph,
                                               layout) < 0.05);
        first[seed] = d_graph_layout_position(layout,
                                              0u).x;
        D_TEST_EXPECT( (seed == 0u) ||
                       (first[seed] != first[seed - 1u]) );
        d_graph_layout_free(layout);
    }

    return true;
}

/*
d_tests_layout_spring_large
  A part past the pairs' limit.
  Tests the following:
  - a mesh of 40 by 40 has its corners as far apart as its shape has them,
    within a tenth: across, down and from corner to corner
*/
bool
d_tests_layout_spring_large(void)
{
    const uint32_t                 side   = 40u;
    struct dj_graph_layout_node*   nodes  =
        (struct dj_graph_layout_node*)calloc(
                                          (size_t)side * side,
                                          sizeof(struct dj_graph_layout_node));
    struct dj_graph_layout_link*   links  =
        (struct dj_graph_layout_link*)calloc(
                                          2u * (size_t)side * side,
                                          sizeof(struct dj_graph_layout_link));
    struct dj_graph_layout_options options;  // filled before it is read
    struct dj_graph_layout*        layout = NULL;
    uint32_t                       count  = 0u;

    D_TEST_REQUIRE( (nodes != NULL) &&
                    (links != NULL) );

    for (uint32_t node = 0u; node < (side * side); ++node)
    {
        const struct dj_graph_layout_link across =
            { node, node + 1u, 0.0, 0.0 };
        const struct dj_graph_layout_link down   =
            { node, node + side, 0.0, 0.0 };

        if (((node + 1u) % side) != 0u)
        {
            links[count++] = across;
        }

        if ((node + side) < (side * side))
        {
            links[count++] = down;
        }
    }

    d_graph_layout_options_init(&options);
    options.kind = D_GRAPH_LAYOUT_SPRING;
    options.gap  = 0.0;
    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     (size_t)side * side,
                                                     links,
                                                     count,
                                                     &options,
                                                     &layout)));

    const uint32_t last     = (side * side) - 1u;
    const double   top      = d_internal_layout_between(layout,
                                                        0u,
                                                        side - 1u);
    const double   left     = d_internal_layout_between(layout,
                                                        0u,
                                                        last - (side - 1u));
    const double   diagonal = d_internal_layout_between(layout,
                                                        0u,
                                                        last);
    const double   other    = d_internal_layout_between(layout,
                                                        side - 1u,
                                                        last - (side - 1u));

    D_TEST_EXPECT(fabs((top / left) - 1.0) < 0.1);
    D_TEST_EXPECT(fabs((diagonal / other) - 1.0) < 0.1);
    D_TEST_EXPECT(fabs((diagonal / (top * sqrt(2.0))) - 1.0) < 0.1);
    d_graph_layout_free(layout);
    free(nodes);
    free(links);

    return true;
}

/*
d_tests_layout_circle_ring
  A ring.
  Tests the following:
  - twelve nodes linked in a ring, numbered in no order, are put round the
    circle in the ring's, so that no two links cross
  - every node is as far from the middle, and as far from the next, as every
    other; the first is at the top
*/
bool
d_tests_layout_circle_ring(void)
{
    // node i's neighbour is i + 5 of 12, which goes round every one
    struct dj_tests_layout_graph   graph;    // filled before it is read
    struct dj_graph_layout_options options;  // filled before it is read
    uint64_t                       state = 0x9E3779B97F4A7C15ull;

    d_tests_layout_random(&state,
                          12u,
                          12u,
                          &graph);

    for (uint32_t node = 0u; node < 12u; ++node)
    {
        graph.nodes[node].width  = 20.0;
        graph.nodes[node].height = 20.0;
        graph.links[node].from   = node;
        graph.links[node].to     = (node + 5u) % 12u;
    }

    d_graph_layout_options_init(&options);
    options.kind = D_GRAPH_LAYOUT_CIRCLE;

    struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                         &options);

    D_TEST_REQUIRE(layout != NULL);

    const struct dj_graph_layout_point extent = d_graph_layout_extent(layout);
    const double                       radius = (extent.y - 20.0) / 2.0;
    const double                       chord  =
        d_internal_layout_between(layout,
                                  0u,
                                  5u);

    D_TEST_EXPECT(d_graph_layout_crossings(layout) == 0u);
    D_TEST_EXPECT(d_graph_layout_position(layout,
                                          0u).y == 10.0);

    for (uint32_t node = 0u; node < 12u; ++node)
    {
        const struct dj_graph_layout_point at = d_graph_layout_position(layout,
                                                                        node);
        const double                       x  = at.x - (extent.x / 2.0);
        const double                       y  = at.y - (extent.y / 2.0);

        D_TEST_EXPECT(fabs(sqrt((x * x) + (y * y)) - radius) < 1e-6);
        D_TEST_EXPECT(fabs(d_internal_layout_between(layout,
                                                     node,
                                                     (node + 5u) % 12u) -
                           chord) < 1e-6);
    }

    d_graph_layout_free(layout);

    return true;
}

/**
 * @brief Which side of the line from one node to another a third is on.
 *
 * @param[in] _layout  the layout.
 * @param[in] _a       the line's first node.
 * @param[in] _b       its second.
 * @param[in] _c       the third.
 * @return above 0 on one side, below 0 on the other.
 */
static
double
d_internal_layout_side(
    const struct dj_graph_layout* _layout,
    uint32_t                      _a,
    uint32_t                      _b,
    uint32_t                      _c
)
{
    const struct dj_graph_layout_point a = d_graph_layout_position(_layout,
                                                                   _a);
    const struct dj_graph_layout_point b = d_graph_layout_position(_layout,
                                                                   _b);
    const struct dj_graph_layout_point c = d_graph_layout_position(_layout,
                                                                   _c);

    return ((b.x - a.x) * (c.y - a.y)) - ((b.y - a.y) * (c.x - a.x));
}

/*
d_tests_layout_circle_crossings
  The count.
  Tests the following:
  - over 30 graphs whose links hold them together, the crossings reported are
    those of every pair of links drawn straight; links that share a node do
    not cross
*/
bool
d_tests_layout_circle_crossings(void)
{
    uint64_t                       state = 0xD1B54A32D192ED03ull;
    struct dj_tests_layout_graph   graph;    // filled before it is read
    struct dj_graph_layout_options options;  // filled before it is read

    d_graph_layout_options_init(&options);
    options.kind = D_GRAPH_LAYOUT_CIRCLE;

    for (uint32_t round = 0u; round < 30u; ++round)
    {
        const uint32_t nodes     = 4u + d_tests_layout_next(&state,
                                                            20u);
        size_t         crossings = 0u;

        d_tests_layout_random(&state,
                              nodes,
                              2u * nodes,
                              &graph);

        for (uint32_t link = 0u; link < (nodes - 1u); ++link)
        {
            d_tests_layout_join(&state,
                                &graph,
                                link,
                                d_tests_layout_next(&state,
                                                    link + 1u),
                                link + 1u);
        }

        struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                             &options);

        D_TEST_REQUIRE(layout != NULL);

        for (uint32_t one = 0u; one < graph.link_count; ++one)
        {
            for (uint32_t two = 0u; two < one; ++two)
            {
                const uint32_t a     = graph.links[one].from;
                const uint32_t b     = graph.links[one].to;
                const uint32_t c     = graph.links[two].from;
                const uint32_t d     = graph.links[two].to;
                const bool     share = ( (a == c)  ||
                                         (a == d)  ||
                                         (b == c)  ||
                                         (b == d) );

                crossings +=
                    ( (!share)                                      &&
                      ((d_internal_layout_side(layout,
                                               a,
                                               b,
                                               c) * d_internal_layout_side(
                                                        layout,
                                                        a,
                                                        b,
                                                        d)) < 0.0)  &&
                      ((d_internal_layout_side(layout,
                                               c,
                                               d,
                                               a) * d_internal_layout_side(
                                                        layout,
                                                        c,
                                                        d,
                                                        b)) < 0.0) ) ? 1u : 0u;
            }
        }

        D_TEST_REQUIRE(d_graph_layout_crossings(layout) == crossings);
        d_graph_layout_free(layout);
    }

    return true;
}

/*
d_tests_layout_grid_rows
  A grid.
  Tests the following:
  - twelve boxes of one size, four to three asked for: four columns of three
  - nodes go along the rows in order, columns and rows lined up
*/
bool
d_tests_layout_grid_rows(void)
{
    struct dj_graph_layout_node    nodes[12];  // filled before it is read
    struct dj_graph_layout_options options;    // filled before it is read
    struct dj_graph_layout*        layout = NULL;

    for (uint32_t node = 0u; node < 12u; ++node)
    {
        const struct dj_graph_layout_node box = { 30.0, 30.0, 0u };

        nodes[node] = box;
    }

    d_graph_layout_options_init(&options);
    options.kind   = D_GRAPH_LAYOUT_GRID;
    options.aspect = 4.0 / 3.0;
    options.gap    = 10.0;
    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     12u,
                                                     NULL,
                                                     0u,
                                                     &options,
                                                     &layout)));
    D_TEST_EXPECT(d_graph_layout_layer_count(layout) == 3u);
    D_TEST_EXPECT(d_graph_layout_extent(layout).x == 150.0);
    D_TEST_EXPECT(d_graph_layout_extent(layout).y == 110.0);

    for (uint32_t node = 0u; node < 12u; ++node)
    {
        D_TEST_EXPECT(d_graph_layout_position(layout,
                                              node).x ==
                      (15.0 + (40.0 * (double)(node % 4u))));
        D_TEST_EXPECT(d_graph_layout_position(layout,
                                              node).y ==
                      (15.0 + (40.0 * (double)(node / 4u))));
        D_TEST_EXPECT(d_graph_layout_layer(layout,
                                           node) == (node / 4u));
    }

    d_graph_layout_free(layout);

    return true;
}
