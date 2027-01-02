/*******************************************************************************
* djinterp [container]                              graph_layout_tests_layered.c
*
* The layout suite, block "layered": layers that every link runs forward
* through, as short as can be in total; the crossings; and the links that pass
* a layer.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_layout_tests_layered.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.31
*******************************************************************************/
#include "./graph_layout_tests.h"  // corresponding header

// std
#include <math.h>    // fabs
#include <stddef.h>  // NULL, size_t
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint64_t, uint32_t,
                                                          // UINT32_MAX


/*
d_tests_layout_layered_forward
  Links run forward.
  Tests the following:
  - over 40 graphs without cycles, each link's second node is in a later
    layer, and wholly to the right of its first
*/
bool
d_tests_layout_layered_forward(void)
{
    uint64_t                     state = 0x9E3779B97F4A7C15ull;
    struct dj_tests_layout_graph graph;  // filled before it is read

    for (uint32_t round = 0u; round < 40u; ++round)
    {
        d_tests_layout_random(&state,
                              2u + d_tests_layout_next(&state,
                                                       50u),
                              1u + d_tests_layout_next(&state,
                                                       100u),
                              &graph);

        struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                             NULL);

        D_TEST_REQUIRE(layout != NULL);

        for (uint32_t link = 0u; link < graph.link_count; ++link)
        {
            const uint32_t from  = graph.links[link].from;
            const uint32_t to    = graph.links[link].to;
            const double   left  =
                d_graph_layout_position(layout,
                                        from).x +
                (graph.nodes[from].width / 2.0);
            const double   right =
                d_graph_layout_position(layout,
                                        to).x - (graph.nodes[to].width / 2.0);

            D_TEST_REQUIRE(
                d_graph_layout_layer(layout,
                                     to) > d_graph_layout_layer(layout,
                                                                from));
            D_TEST_REQUIRE((right - left) >= (64.0 - 1e-9));
        }

        d_graph_layout_free(layout);
    }

    return true;
}

/**
 * @brief The least total length any layering gives a graph's links, found by
 *        trying every one.
 *
 * @param[in] _graph  the graph; few nodes.
 * @return the total.
 */
static
uint32_t
d_internal_layout_least(
    const struct dj_tests_layout_graph* _graph
)
{
    uint32_t layer[8] = { 0u };
    uint32_t least    = UINT32_MAX;
    uint32_t at       = 0u;

    // a count in base node_count, a digit a node
    while (at < _graph->node_count)
    {
        uint32_t total = 0u;
        bool     sound = true;

        for (uint32_t link = 0u; link < _graph->link_count; ++link)
        {
            const uint32_t from = layer[_graph->links[link].from];
            const uint32_t to   = layer[_graph->links[link].to];

            sound  = ( (sound) &&
                       (to > from) );
            total += (sound) ? (to - from) : 0u;
        }

        least = ( (sound) &&
                  (total < least) ) ? total : least;

        for (at = 0u; at < _graph->node_count; ++at)
        {
            layer[at] += 1u;

            if (layer[at] < _graph->node_count)
            {
                break;
            }

            layer[at] = 0u;
        }
    }

    return least;
}

/*
d_tests_layout_layered_shortest
  The links' total length.
  Tests the following:
  - over 60 graphs of 2 to 6 nodes, the layers' total is the least that every
    layering there is gives
*/
bool
d_tests_layout_layered_shortest(void)
{
    uint64_t                     state = 0xD1B54A32D192ED03ull;
    struct dj_tests_layout_graph graph;  // filled before it is read

    for (uint32_t round = 0u; round < 60u; ++round)
    {
        d_tests_layout_random(&state,
                              2u + (round % 5u),
                              1u + d_tests_layout_next(&state,
                                                       9u),
                              &graph);

        struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                             NULL);
        uint32_t                total  = 0u;

        D_TEST_REQUIRE(layout != NULL);

        for (uint32_t link = 0u; link < graph.link_count; ++link)
        {
            total +=
                d_graph_layout_layer(layout,
                                     graph.links[link].to) -
                d_graph_layout_layer(layout,
                                     graph.links[link].from);
        }

        D_TEST_REQUIRE(total == d_internal_layout_least(&graph));
        d_graph_layout_free(layout);
    }

    return true;
}

/*
d_tests_layout_layered_cycle
  Cycles.
  Tests the following:
  - a ring of five takes five layers: one link runs back
  - two nodes that link to each other stand side by side
  - over 20 graphs with links both ways, boxes stay apart
*/
bool
d_tests_layout_layered_cycle(void)
{
    uint64_t                     state = 0x2545F4914F6CDD1Dull;
    struct dj_tests_layout_graph graph;  // filled before it is read
    uint32_t                     back  = 0u;

    d_tests_layout_random(&state,
                          5u,
                          5u,
                          &graph);

    for (uint32_t link = 0u; link < 5u; ++link)
    {
        graph.links[link].from = link;
        graph.links[link].to   = (link + 1u) % 5u;
    }

    struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                         NULL);

    D_TEST_REQUIRE(layout != NULL);

    for (uint32_t link = 0u; link < 5u; ++link)
    {
        back +=
            (d_graph_layout_layer(layout,
                                  graph.links[link].to) < d_graph_layout_layer(
                                      layout,
                                      graph.links[link].from)) ? 1u : 0u;
    }

    D_TEST_EXPECT(d_graph_layout_layer_count(layout) == 5u);
    D_TEST_EXPECT(back == 1u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       0u) == 0u);
    d_graph_layout_free(layout);

    graph.node_count    = 2u;
    graph.link_count    = 2u;
    graph.links[1].from = 1u;
    graph.links[1].to   = 0u;
    layout              = d_tests_layout_make(&graph,
                                              NULL);
    D_TEST_REQUIRE(layout != NULL);
    D_TEST_EXPECT(d_graph_layout_layer_count(layout) == 2u);
    d_graph_layout_free(layout);

    for (uint32_t round = 0u; round < 20u; ++round)
    {
        d_tests_layout_random(&state,
                              20u,
                              40u,
                              &graph);

        // every third link turned round
        for (uint32_t link = 0u; link < graph.link_count; link += 3u)
        {
            d_tests_layout_join(&state,
                                &graph,
                                link,
                                graph.links[link].to,
                                graph.links[link].from);
        }

        layout = d_tests_layout_make(&graph,
                                     NULL);
        D_TEST_REQUIRE(layout != NULL);
        D_TEST_REQUIRE(d_tests_layout_apart(&graph,
                                            layout,
                                            24.0));
        d_graph_layout_free(layout);
    }

    return true;
}

/**
 * @brief The fewest links of a graph that can run back, found over every set of
 *        its nodes: which of them goes last, and what then leads out of it.
 *
 * @param[in] _graph  the graph; eight nodes at the most.
 * @return how many.
 */
static
uint32_t
d_internal_layout_fewest(
    const struct dj_tests_layout_graph* _graph
)
{
    uint32_t       fewest[256];
    const uint32_t sets = (uint32_t)1u << _graph->node_count;

    fewest[0] = 0u;

    for (uint32_t set = 1u; set < sets; ++set)
    {
        fewest[set] = UINT32_MAX;

        for (uint32_t last = 0u; last < _graph->node_count; ++last)
        {
            const uint32_t rest = set & ~((uint32_t)1u << last);
            uint32_t       back = 0u;

            if (rest == set)
            {
                continue;
            }

            for (uint32_t link = 0u; link < _graph->link_count; ++link)
            {
                back +=
                    ( (_graph->links[link].from == last) &&
                      (((rest >> _graph->links[link].to) & 1u) != 0u) )
                    ? 1u
                    : 0u;
            }

            fewest[set] =
                ((fewest[rest] + back) < fewest[set])
                ? (fewest[rest] + back)
                : fewest[set];
        }
    }

    return fewest[sets - 1u];
}

/**
 * @brief How many links of a layout run back.
 *
 * @param[in] _graph   the graph.
 * @param[in] _layout  its layout.
 * @return how many.
 */
static
uint32_t
d_internal_layout_back(
    const struct dj_tests_layout_graph* _graph,
    const struct dj_graph_layout*       _layout
)
{
    uint32_t back = 0u;

    for (uint32_t link = 0u; link < _graph->link_count; ++link)
    {
        back +=
            (d_graph_layout_layer(_layout,
                                  _graph->links[link].to) <
             d_graph_layout_layer(_layout,
                                  _graph->links[link].from)) ? 1u : 0u;
    }

    return back;
}

/*
d_tests_layout_layered_fewest
  Which links run back.
  Tests the following:
  - a link that is in two circles runs back, and not one of each
  - a link that is in no circle does not, wherever there are some
  - over 300 graphs of 3 to 8 nodes, as few run back as can in nine of ten that
    have circles, and in all of them together no more than one in twenty over
*/
bool
d_tests_layout_layered_fewest(void)
{
    // 0 > 1, then by 2 and by 3 back to 0; and 1 > 4 > 5 > 4
    static const uint32_t ENDS[8][2] =
        { { 0u, 1u }, { 1u, 2u }, { 2u, 0u }, { 1u, 3u }, { 3u, 0u },
          { 1u, 4u }, { 4u, 5u }, { 5u, 4u } };
    uint64_t                     state   = 0xA0761D6478BD642Full;
    struct dj_tests_layout_graph graph;  // filled before it is read
    uint32_t                     circled = 0u;
    uint32_t                     least   = 0u;
    uint32_t                     total   = 0u;
    uint32_t                     reached = 0u;

    d_tests_layout_random(&state,
                          6u,
                          8u,
                          &graph);

    for (uint32_t link = 0u; link < 8u; ++link)
    {
        d_tests_layout_join(&state,
                            &graph,
                            link,
                            ENDS[link][0],
                            ENDS[link][1]);
    }

    struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                         NULL);

    D_TEST_REQUIRE(layout != NULL);
    D_TEST_EXPECT(d_internal_layout_back(&graph,
                                         layout) == 2u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       1u) < d_graph_layout_layer(layout,
                                                                  0u));
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       1u) < d_graph_layout_layer(layout,
                                                                  4u));
    d_graph_layout_free(layout);

    for (uint32_t round = 0u; round < 300u; ++round)
    {
        const uint32_t nodes = 3u + d_tests_layout_next(&state,
                                                        6u);

        d_tests_layout_random(&state,
                              nodes,
                              nodes + d_tests_layout_next(&state,
                                                          nodes * 2u),
                              &graph);

        for (uint32_t link = 0u; link < graph.link_count; ++link)
        {
            const uint32_t from = d_tests_layout_next(&state,
                                                      nodes);

            d_tests_layout_join(
                &state,
                &graph,
                link,
                from,
                (from + 1u + d_tests_layout_next(&state,
                                                 nodes - 1u)) % nodes);
        }

        layout = d_tests_layout_make(&graph,
                                     NULL);
        D_TEST_REQUIRE(layout != NULL);

        const uint32_t fewest = d_internal_layout_fewest(&graph);
        const uint32_t back   = d_internal_layout_back(&graph,
                                                       layout);

        D_TEST_REQUIRE(back >= fewest);
        circled += (fewest > 0u) ? 1u : 0u;
        reached += ( (fewest > 0u) &&
                     (back == fewest) ) ? 1u : 0u;
        least   += fewest;
        total   += back;
        d_graph_layout_free(layout);
    }

    D_TEST_EXPECT(circled > 100u);
    D_TEST_EXPECT((reached * 10u) >= (circled * 9u));
    D_TEST_EXPECT((total * 20u) <= (least * 21u));

    return true;
}

/*
d_tests_layout_layered_ends
  Nodes that ask.
  Tests the following:
  - a node nothing leads to, and one nothing leaves, stand beside what they
    are linked to until they ask for the first layer and the last
  - one that asks, but has a link against it, stays where the link puts it
*/
bool
d_tests_layout_layered_ends(void)
{
    // 0 > 1 > 2 > 3, with 4 > 3 and 0 > 5
    struct dj_graph_layout_node       nodes[6] =
        { { 9.0, 9.0, 0u }, { 9.0, 9.0, 0u }, { 9.0, 9.0, 0u },
          { 9.0, 9.0, 0u }, { 9.0, 9.0, 0u }, { 9.0, 9.0, 0u } };
    const struct dj_graph_layout_link links[5] =
        { { 0u, 1u, 0.0, 0.0 }, { 1u, 2u, 0.0, 0.0 }, { 2u, 3u, 0.0, 0.0 },
          { 4u, 3u, 0.0, 0.0 }, { 0u, 5u, 0.0, 0.0 } };
    struct dj_graph_layout* layout = NULL;

    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     6u,
                                                     links,
                                                     5u,
                                                     NULL,
                                                     &layout)));
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       4u) == 2u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       5u) == 1u);
    d_graph_layout_free(layout);

    nodes[1].flags = D_GRAPH_LAYOUT_NODE_LAST;
    nodes[4].flags = D_GRAPH_LAYOUT_NODE_FIRST;
    nodes[5].flags = D_GRAPH_LAYOUT_NODE_LAST;
    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(nodes,
                                                     6u,
                                                     links,
                                                     5u,
                                                     NULL,
                                                     &layout)));
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       4u) == 0u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       5u) == 3u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       1u) == 1u);
    d_graph_layout_free(layout);

    return true;
}

/**
 * @brief How far down a link is where it meets a layer between its ends, or
 *        at one of them.
 *
 * @param[in] _graph   the graph.
 * @param[in] _layout  its layout.
 * @param[in] _link    the link.
 * @param[in] _layer   the layer.
 * @return how far down.
 */
static
double
d_internal_layout_meets(
    const struct dj_tests_layout_graph* _graph,
    const struct dj_graph_layout*       _layout,
    uint32_t                            _link,
    uint32_t                            _layer
)
{
    const struct dj_graph_layout_link*  link  = &_graph->links[_link];
    const uint32_t                      first =
        d_graph_layout_layer(_layout,
                             link->from);
    size_t                              count = 0u;
    const struct dj_graph_layout_point* bends = d_graph_layout_route(_layout,
                                                                     _link,
                                                                     &count);

    // kept in memory, so that two sums of the same two numbers are equal
    // where the processor holds more than a double
    volatile double down = 0.0;

    // at one of its ends, or at the bend between them
    if (_layer == first)
    {
        down = d_graph_layout_position(_layout,
                                       link->from).y + link->from_at;
    }
    else if (_layer == d_graph_layout_layer(_layout,
                                            link->to))
    {
        down = d_graph_layout_position(_layout,
                                       link->to).y + link->to_at;
    }
    else
    {
        down = bends[2u * (_layer - first - 1u)].y;
    }

    return down;
}

/*
d_tests_layout_layered_crossings
  The count.
  Tests the following:
  - over 40 graphs whose links hold them together, the crossings reported are
    those of every pair of links between every two layers, seen in the places
    given
  - two crossed pairs are uncrossed: none is left
*/
bool
d_tests_layout_layered_crossings(void)
{
    uint64_t                     state = 0x853C49E6748FEA9Bull;
    struct dj_tests_layout_graph graph;  // filled before it is read

    for (uint32_t round = 0u; round < 40u; ++round)
    {
        const uint32_t nodes     = 5u + d_tests_layout_next(&state,
                                                            25u);
        size_t         crossings = 0u;

        d_tests_layout_random(&state,
                              nodes,
                              (2u * nodes) - 1u,
                              &graph);

        // one part: each node linked to from the one before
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
                                                             NULL);

        D_TEST_REQUIRE(layout != NULL);

        for (uint32_t a = 0u; a < graph.link_count; ++a)
        {
            for (uint32_t b = 0u; b < a; ++b)
            {
                const uint32_t from_a =
                    d_graph_layout_layer(layout,
                                         graph.links[a].from);
                const uint32_t from_b =
                    d_graph_layout_layer(layout,
                                         graph.links[b].from);
                const uint32_t to_a   = d_graph_layout_layer(layout,
                                                             graph.links[a].to);
                const uint32_t to_b   = d_graph_layout_layer(layout,
                                                             graph.links[b].to);

                // the layers both run between
                for (uint32_t layer = (from_a > from_b) ? from_a : from_b;
                     layer < ((to_a < to_b) ? to_a : to_b);
                     ++layer)
                {
                    const double before =
                        d_internal_layout_meets(&graph,
                                                layout,
                                                a,
                                                layer) -
                        d_internal_layout_meets(&graph,
                                                layout,
                                                b,
                                                layer);
                    const double after  =
                        d_internal_layout_meets(&graph,
                                                layout,
                                                a,
                                                layer + 1u) -
                        d_internal_layout_meets(&graph,
                                                layout,
                                                b,
                                                layer + 1u);

                    crossings += ( ( (before < 0.0) &&
                                     (after > 0.0) ) ||
                                   ( (before > 0.0) &&
                                     (after < 0.0) ) ) ? 1u : 0u;
                }
            }
        }

        D_TEST_REQUIRE(d_graph_layout_crossings(layout) == crossings);
        d_graph_layout_free(layout);
    }

    // 0 and 1 above 2 and 3, joined crosswise, and held together by 4
    const struct dj_graph_layout_node node = { 9.0, 9.0, 0u };
    const struct dj_graph_layout_node five[5]    =
        { node, node, node, node, node };
    const struct dj_graph_layout_link crossed[4] =
        { { 4u, 0u, 0.0, 0.0 }, { 4u, 1u, 0.0, 0.0 }, { 0u, 3u, 0.0, 0.0 },
          { 1u, 2u, 0.0, 0.0 } };
    struct dj_graph_layout* layout = NULL;

    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(five,
                                                     5u,
                                                     crossed,
                                                     4u,
                                                     NULL,
                                                     &layout)));
    D_TEST_EXPECT(d_graph_layout_crossings(layout) == 0u);
    d_graph_layout_free(layout);

    return true;
}

/*
d_tests_layout_layered_routes
  Links that pass a layer.
  Tests the following:
  - over 30 graphs, a link bends twice in each layer it passes, level with
    itself, and at least the link's gap from every box in the layer
  - the bends run from the link's first node to its second, turned round or
    not
*/
bool
d_tests_layout_layered_routes(void)
{
    uint64_t                     state = 0xDA3E39CB94B95BDBull;
    struct dj_tests_layout_graph graph;  // filled before it is read

    for (uint32_t round = 0u; round < 30u; ++round)
    {
        d_tests_layout_random(&state,
                              25u,
                              40u,
                              &graph);

        // a few links turned round, to close cycles
        for (uint32_t link = 0u;
             ( (round >= 15u) &&
               (link < graph.link_count) );
             link += 7u)
        {
            d_tests_layout_join(&state,
                                &graph,
                                link,
                                graph.links[link].to,
                                graph.links[link].from);
        }

        struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                             NULL);

        D_TEST_REQUIRE(layout != NULL);

        for (uint32_t link = 0u; link < graph.link_count; ++link)
        {
            const double                        from  = d_graph_layout_position(
                layout,
                graph.links[link].from).x;
            const double                        to    = d_graph_layout_position(
                layout,
                graph.links[link].to).x;
            const double                        sign  =
                (to > from) ? 1.0 : -1.0;
            size_t                              count = 0u;
            const struct dj_graph_layout_point* bends =
                d_graph_layout_route(layout,
                                     link,
                                     &count);
            double                              last  = from;

            D_TEST_REQUIRE((count % 2u) == 0u);

            for (size_t at = 0u; at < count; at += 2u)
            {
                D_TEST_REQUIRE((sign * (bends[at].x - last)) > 0.0);
                D_TEST_REQUIRE((sign * (bends[at + 1u].x - bends[at].x)) > 0.0);
                D_TEST_REQUIRE(bends[at].y == bends[at + 1u].y);
                last = bends[at + 1u].x;

                for (uint32_t node = 0u; node < graph.node_count; ++node)
                {
                    const struct dj_graph_layout_point box       =
                        d_graph_layout_position(layout,
                                                node);
                    const double                       near_side =
                        (sign > 0.0) ? bends[at].x : bends[at + 1u].x;
                    const double                       far_side  =
                        (sign > 0.0) ? bends[at + 1u].x : bends[at].x;

                    // a box in the layer passed
                    if ( (box.x > near_side) &&
                         (box.x < far_side) )
                    {
                        D_TEST_REQUIRE((fabs(box.y - bends[at].y) -
                                        (graph.nodes[node].height / 2.0)) >=
                                       (12.0 - 1e-6));
                    }
                }
            }

            D_TEST_REQUIRE( (count == 0u) ||
                            ((sign * (to - last)) > 0.0) );
        }

        d_graph_layout_free(layout);
    }

    return true;
}

/*
d_tests_layout_layered_ports
  Links that attach off the middle.
  Tests the following:
  - a chain of boxes of any height, each linked to the next at places of its
    own, has every link level from port to port
*/
bool
d_tests_layout_layered_ports(void)
{
    uint64_t                     state = 0x9E3779B97F4A7C15ull;
    struct dj_tests_layout_graph graph;  // filled before it is read

    d_tests_layout_random(&state,
                          12u,
                          11u,
                          &graph);

    for (uint32_t link = 0u; link < 11u; ++link)
    {
        graph.links[link].from    = link;
        graph.links[link].to      = link + 1u;
        graph.links[link].from_at = (graph.nodes[link].height / 2.0) - 6.0;
        graph.links[link].to_at   = 6.0 - (graph.nodes[link + 1u].height / 2.0);
    }

    struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                         NULL);

    D_TEST_REQUIRE(layout != NULL);

    for (uint32_t link = 0u; link < 11u; ++link)
    {
        const double from =
            d_graph_layout_position(layout,
                                    link).y + graph.links[link].from_at;
        const double to   =
            d_graph_layout_position(layout,
                                    link + 1u).y + graph.links[link].to_at;

        D_TEST_EXPECT(fabs(from - to) < 1e-9);
    }

    d_graph_layout_free(layout);

    return true;
}
