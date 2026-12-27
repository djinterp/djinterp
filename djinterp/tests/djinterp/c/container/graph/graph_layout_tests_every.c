/*******************************************************************************
* djinterp [container]                                graph_layout_tests_every.c
*
* The layout suite, block "every": what every layout promises, whatever its
* kind; and the fixture the other blocks share.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/graph/graph_layout_tests_every.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./graph_layout_tests.h"  // corresponding header

// std
#include <math.h>  // fabs, floor, HUGE_VAL


/*
d_tests_layout_next
  Marsaglia's xorshift: a spread wide enough for a test.
*/
uint32_t
d_tests_layout_next(
    uint64_t* _state,
    uint32_t  _below
)
{
    *_state ^= *_state << 13;
    *_state ^= *_state >> 7;
    *_state ^= *_state << 17;

    return (uint32_t)((*_state >> 11) % _below);
}

/*
d_tests_layout_join
  Each end anywhere from one end of its node's side to the other.
*/
void
d_tests_layout_join(
    uint64_t*                     _state,
    struct dj_tests_layout_graph* _graph,
    uint32_t                      _link,
    uint32_t                      _from,
    uint32_t                      _to
)
{
    const double                 from_at =
        (double)d_tests_layout_next(_state,
                                    101u) / 100.0;
    const double                 to_at   =
        (double)d_tests_layout_next(_state,
                                    101u) / 100.0;
    struct dj_graph_layout_link* link    = &_graph->links[_link];

    link->from    = _from;
    link->to      = _to;
    link->from_at = (from_at - 0.5) * _graph->nodes[_from].height;
    link->to_at   = (to_at - 0.5) * _graph->nodes[_to].height;

    return;
}

/*
d_tests_layout_random
  A link's nodes are drawn apart and put in order, so that no cycle can form.
*/
void
d_tests_layout_random(
    uint64_t*                     _state,
    uint32_t                      _nodes,
    uint32_t                      _links,
    struct dj_tests_layout_graph* _graph
)
{
    _graph->node_count = _nodes;
    _graph->link_count = (_nodes > 1u) ? _links : 0u;

    for (uint32_t node = 0u; node < _nodes; ++node)
    {
        _graph->nodes[node].width  = 10.0 + (double)d_tests_layout_next(_state,
                                                                        120u);
        _graph->nodes[node].height = 10.0 + (double)d_tests_layout_next(_state,
                                                                        90u);
        _graph->nodes[node].flags  = D_GRAPH_LAYOUT_NODE_PLAIN;
    }

    for (uint32_t link = 0u; link < _graph->link_count; ++link)
    {
        const uint32_t to = 1u + d_tests_layout_next(_state,
                                                     _nodes - 1u);

        d_tests_layout_join(_state,
                            _graph,
                            link,
                            d_tests_layout_next(_state,
                                                to),
                            to);
    }

    return;
}

/*
d_tests_layout_make
  The status is lost where it is not OK; the refusals have a test of their own.
*/
struct dj_graph_layout*
d_tests_layout_make(
    const struct dj_tests_layout_graph*   _graph,
    const struct dj_graph_layout_options* _options
)
{
    struct dj_graph_layout* layout = NULL;

    (void)d_graph_layout_new(_graph->nodes,
                             _graph->node_count,
                             _graph->links,
                             _graph->link_count,
                             _options,
                             &layout);

    return layout;
}

/*
d_tests_layout_apart
  Every pair of boxes, and every box against the whole.
*/
bool
d_tests_layout_apart(
    const struct dj_tests_layout_graph* _graph,
    const struct dj_graph_layout*       _layout,
    double                              _gap
)
{
    const struct dj_graph_layout_point extent = d_graph_layout_extent(_layout);

    for (uint32_t a = 0u; a < _graph->node_count; ++a)
    {
        const struct dj_graph_layout_point at     = d_graph_layout_position(
                                                        _layout,
                                                        a);
        const double                       width  =
            _graph->nodes[a].width / 2.0;
        const double                       height =
            _graph->nodes[a].height / 2.0;

        // within the whole; NaN is within nothing
        if ( (!((at.x - width) >= -1e-6))              ||
             (!((at.y - height) >= -1e-6))             ||
             (!((at.x + width) <= (extent.x + 1e-6)))  ||
             (!((at.y + height) <= (extent.y + 1e-6))) )
        {
            return false;
        }

        for (uint32_t b = 0u; b < a; ++b)
        {
            const struct dj_graph_layout_point other = d_graph_layout_position(
                                                           _layout,
                                                           b);
            const double                       x     =
                fabs(at.x - other.x) - width - (_graph->nodes[b].width / 2.0);
            const double                       y     =
                fabs(at.y - other.y) - height - (_graph->nodes[b].height / 2.0);

            if ( (x < (_gap - 1e-6)) &&
                 (y < (_gap - 1e-6)) )
            {
                return false;
            }
        }
    }

    return true;
}

/**
 * @brief The code a layout of a small graph is refused with.
 *
 * @param[in] _options  the options.
 * @return the code.
 */
static
enum dj_container_status
d_internal_layout_code(
    const struct dj_graph_layout_options* _options
)
{
    static const struct dj_graph_layout_node nodes[2] =
        { { 10.0, 10.0, 0u }, { 10.0, 10.0, 0u } };
    static const struct dj_graph_layout_link link   = { 0u, 1u, 0.0, 0.0 };
    struct dj_graph_layout*                  layout = NULL;
    const dj_container_status_t              status = d_graph_layout_new(
                                                          nodes,
                                                          2u,
                                                          &link,
                                                          1u,
                                                          _options,
                                                          &layout);

    // a failure leaves nothing to free
    if ( (d_container_failed(status)) &&
         (layout != NULL) )
    {
        return D_CONTAINER_STATUS_IO;
    }

    d_graph_layout_free(layout);

    return d_container_code(status);
}

/*
d_tests_layout_every_refused
  What is refused, and by which code.
  Tests the following:
  - NULL where a pointer is needed
  - a kind, a direction, a flag, a length and an align out of range
  - a link past the nodes
*/
bool
d_tests_layout_every_refused(void)
{
    const struct dj_graph_layout_node node   = { 10.0, 10.0, 0u };
    const struct dj_graph_layout_link link   = { 0u, 1u, 0.0, 0.0 };
    struct dj_graph_layout*           layout = NULL;
    struct dj_graph_layout_options    options;  // filled before it is read

    D_TEST_EXPECT(d_container_code(d_graph_layout_new(&node,
                                                      1u,
                                                      NULL,
                                                      0u,
                                                      NULL,
                                                      NULL)) ==
                  D_CONTAINER_STATUS_NULL_ARGUMENT);
    D_TEST_EXPECT(d_container_code(d_graph_layout_new(NULL,
                                                      1u,
                                                      NULL,
                                                      0u,
                                                      NULL,
                                                      &layout)) ==
                  D_CONTAINER_STATUS_NULL_ARGUMENT);
    D_TEST_EXPECT(d_container_code(d_graph_layout_new(&node,
                                                      1u,
                                                      NULL,
                                                      1u,
                                                      NULL,
                                                      &layout)) ==
                  D_CONTAINER_STATUS_NULL_ARGUMENT);
    D_TEST_EXPECT(d_container_code(d_graph_layout_new(&node,
                                                      1u,
                                                      &link,
                                                      1u,
                                                      NULL,
                                                      &layout)) ==
                  D_CONTAINER_STATUS_INDEX_RANGE);
    D_TEST_EXPECT(d_container_code(d_graph_layout_of(NULL,
                                                     NULL,
                                                     NULL,
                                                     &layout)) ==
                  D_CONTAINER_STATUS_NULL_ARGUMENT);
    D_TEST_EXPECT(layout == NULL);

    d_graph_layout_options_init(&options);
    D_TEST_EXPECT(d_internal_layout_code(&options) == D_CONTAINER_STATUS_OK);
    options.kind = (enum dj_graph_layout_kind)D_GRAPH_LAYOUT_KIND_COUNT;
    D_TEST_EXPECT(d_internal_layout_code(&options) ==
                  D_CONTAINER_STATUS_INVALID_ARGUMENT);

    d_graph_layout_options_init(&options);
    options.direction =
        (enum dj_graph_layout_direction)D_GRAPH_LAYOUT_DIRECTION_COUNT;
    D_TEST_EXPECT(d_internal_layout_code(&options) ==
                  D_CONTAINER_STATUS_INVALID_ARGUMENT);

    d_graph_layout_options_init(&options);
    options.flags = 0x80u;
    D_TEST_EXPECT(d_internal_layout_code(&options) ==
                  D_CONTAINER_STATUS_INVALID_ARGUMENT);

    d_graph_layout_options_init(&options);
    options.gap = -1.0;
    D_TEST_EXPECT(d_internal_layout_code(&options) ==
                  D_CONTAINER_STATUS_INVALID_ARGUMENT);

    d_graph_layout_options_init(&options);
    options.grid = HUGE_VAL;
    D_TEST_EXPECT(d_internal_layout_code(&options) ==
                  D_CONTAINER_STATUS_INVALID_ARGUMENT);

    d_graph_layout_options_init(&options);
    options.align = 1.5;
    D_TEST_EXPECT(d_internal_layout_code(&options) ==
                  D_CONTAINER_STATUS_INVALID_ARGUMENT);

    // nothing to fill is no error
    d_graph_layout_options_init(NULL);

    return true;
}

/*
d_tests_layout_every_empty
  The smallest graphs, in every kind.
  Tests the following:
  - no nodes: an extent of nothing
  - one node, alone and linked to itself: its box at the corner
  - sizes that are no sizes count as 0
  - NULL reads as nothing
*/
bool
d_tests_layout_every_empty(void)
{
    const struct dj_graph_layout_node node  = { 40.0, 20.0, 0u };
    const struct dj_graph_layout_node odd   = { -5.0, (double)NAN, 0u };
    const struct dj_graph_layout_link loop  = { 0u, 0u, 0.0, 0.0 };
    size_t                            count = 7u;

    for (int kind = 0; kind < D_GRAPH_LAYOUT_KIND_COUNT; ++kind)
    {
        struct dj_graph_layout_options options;  // filled before it is read
        struct dj_graph_layout*        layout = NULL;

        d_graph_layout_options_init(&options);
        options.kind = (enum dj_graph_layout_kind)kind;

        D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(NULL,
                                                         0u,
                                                         NULL,
                                                         0u,
                                                         &options,
                                                         &layout)));
        D_TEST_EXPECT(d_graph_layout_node_count(layout) == 0u);
        D_TEST_EXPECT(d_graph_layout_extent(layout).x == 0.0);
        d_graph_layout_free(layout);

        D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(&node,
                                                         1u,
                                                         &loop,
                                                         1u,
                                                         &options,
                                                         &layout)));
        D_TEST_EXPECT(d_graph_layout_position(layout,
                                              0u).x == 20.0);
        D_TEST_EXPECT(d_graph_layout_position(layout,
                                              0u).y == 10.0);
        D_TEST_EXPECT(d_graph_layout_extent(layout).x == 40.0);
        D_TEST_EXPECT(d_graph_layout_extent(layout).y == 20.0);
        D_TEST_EXPECT(d_graph_layout_layer_count(layout) == 1u);
        D_TEST_EXPECT(d_graph_layout_route(layout,
                                           0u,
                                           &count) == NULL);
        D_TEST_EXPECT(count == 0u);
        d_graph_layout_free(layout);

        D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(&odd,
                                                         1u,
                                                         NULL,
                                                         0u,
                                                         &options,
                                                         &layout)));
        D_TEST_EXPECT(d_graph_layout_position(layout,
                                              0u).x == 0.0);
        D_TEST_EXPECT(d_graph_layout_extent(layout).y == 0.0);
        d_graph_layout_free(layout);
    }

    D_TEST_EXPECT(d_graph_layout_position(NULL,
                                          0u).x == 0.0);
    D_TEST_EXPECT(d_graph_layout_layer(NULL,
                                       0u) == 0u);
    D_TEST_EXPECT(d_graph_layout_layer_count(NULL) == 0u);
    D_TEST_EXPECT(d_graph_layout_link_count(NULL) == 0u);
    D_TEST_EXPECT(d_graph_layout_crossings(NULL) == 0u);
    D_TEST_EXPECT(d_graph_layout_route(NULL,
                                       0u,
                                       &count) == NULL);
    d_graph_layout_free(NULL);

    return true;
}

/*
d_tests_layout_every_apart
  Boxes that never meet.
  Tests the following:
  - in every kind, over 60 graphs of 1 to 40 nodes, sparse and dense, every
    two boxes are apart and every box is inside the extent
  - layers, trees and grids keep the whole gap
  - points on points: sizes of 0, and gaps of 0, give finite places
*/
bool
d_tests_layout_every_apart(void)
{
    uint64_t                     state = 0x9E3779B97F4A7C15ull;
    struct dj_tests_layout_graph graph;  // filled before it is read

    for (uint32_t round = 0u; round < 60u; ++round)
    {
        const uint32_t nodes = 1u + d_tests_layout_next(&state,
                                                        40u);

        d_tests_layout_random(&state,
                              nodes,
                              d_tests_layout_next(&state,
                                                  3u * nodes),
                              &graph);

        for (int kind = 0; kind < D_GRAPH_LAYOUT_KIND_COUNT; ++kind)
        {
            struct dj_graph_layout_options options;  // filled before it is read

            d_graph_layout_options_init(&options);
            options.kind = (enum dj_graph_layout_kind)kind;

            const bool              whole  =
                ( (kind == D_GRAPH_LAYOUT_LAYERED)  ||
                  (kind == D_GRAPH_LAYOUT_TREE)     ||
                  (kind == D_GRAPH_LAYOUT_GRID) );
            struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                                 &options);

            D_TEST_REQUIRE(layout != NULL);
            D_TEST_REQUIRE(d_tests_layout_apart(&graph,
                                                layout,
                                                (whole) ? options.gap : 0.0));
            d_graph_layout_free(layout);

            options.gap       = 0.0;
            options.layer_gap = 0.0;
            options.link_gap  = 0.0;
            options.part_gap  = 0.0;
            options.aspect    = 0.0;
            options.sweeps    = 0u;
            options.rounds    = 0u;
            layout            = d_tests_layout_make(&graph,
                                                    &options);
            D_TEST_REQUIRE(layout != NULL);
            D_TEST_REQUIRE(isfinite(d_graph_layout_extent(layout).x));
            D_TEST_REQUIRE(d_graph_layout_position(layout,
                                                   nodes - 1u).x >= 0.0);
            d_graph_layout_free(layout);
        }
    }

    // every node a point, on every gap there is and on none
    for (uint32_t node = 0u; node < graph.node_count; ++node)
    {
        graph.nodes[node].width  = 0.0;
        graph.nodes[node].height = 0.0;
    }

    for (int kind = 0; kind < (2 * D_GRAPH_LAYOUT_KIND_COUNT); ++kind)
    {
        struct dj_graph_layout_options options;  // filled before it is read

        d_graph_layout_options_init(&options);
        options.kind      =
            (enum dj_graph_layout_kind)(kind % D_GRAPH_LAYOUT_KIND_COUNT);
        options.gap       =
            (kind < D_GRAPH_LAYOUT_KIND_COUNT) ? options.gap : 0.0;
        options.layer_gap =
            (kind < D_GRAPH_LAYOUT_KIND_COUNT) ? options.layer_gap : 0.0;

        struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                             &options);

        D_TEST_REQUIRE(layout != NULL);

        for (uint32_t node = 0u; node < graph.node_count; ++node)
        {
            D_TEST_REQUIRE(isfinite(d_graph_layout_position(layout,
                                                            node).x));
            D_TEST_REQUIRE(isfinite(d_graph_layout_position(layout,
                                                            node).y));
        }

        d_graph_layout_free(layout);
    }

    return true;
}

/*
d_tests_layout_every_same
  A layout made again.
  Tests the following:
  - in every kind, two layouts of one graph put every node, and every bend,
    at the same doubles
*/
bool
d_tests_layout_every_same(void)
{
    uint64_t                     state = 0xD1B54A32D192ED03ull;
    struct dj_tests_layout_graph graph;  // filled before it is read

    d_tests_layout_random(&state,
                          40u,
                          60u,
                          &graph);

    for (int kind = 0; kind < D_GRAPH_LAYOUT_KIND_COUNT; ++kind)
    {
        struct dj_graph_layout_options options;  // filled before it is read

        d_graph_layout_options_init(&options);
        options.kind = (enum dj_graph_layout_kind)kind;

        struct dj_graph_layout* first  = d_tests_layout_make(&graph,
                                                             &options);
        struct dj_graph_layout* second = d_tests_layout_make(&graph,
                                                             &options);

        D_TEST_REQUIRE( (first != NULL) &&
                        (second != NULL) );

        for (uint32_t node = 0u; node < graph.node_count; ++node)
        {
            const struct dj_graph_layout_point a = d_graph_layout_position(
                                                       first,
                                                       node);
            const struct dj_graph_layout_point b = d_graph_layout_position(
                                                       second,
                                                       node);

            D_TEST_REQUIRE( (a.x == b.x) &&
                            (a.y == b.y) );
        }

        for (uint32_t link = 0u; link < graph.link_count; ++link)
        {
            size_t                              of_first  = 0u;
            size_t                              of_second = 0u;
            const struct dj_graph_layout_point* a         =
                d_graph_layout_route(first,
                                     link,
                                     &of_first);
            const struct dj_graph_layout_point* b         =
                d_graph_layout_route(second,
                                     link,
                                     &of_second);

            D_TEST_REQUIRE(of_first == of_second);

            for (size_t at = 0u; at < of_first; ++at)
            {
                D_TEST_REQUIRE( (a[at].x == b[at].x) &&
                                (a[at].y == b[at].y) );
            }
        }

        d_graph_layout_free(first);
        d_graph_layout_free(second);
    }

    return true;
}

/*
d_tests_layout_every_grid
  Corners on a grid.
  Tests the following:
  - in every kind, both ways a layout may run, each box's corner is a multiple
    of the grid
*/
bool
d_tests_layout_every_grid(void)
{
    uint64_t                     state = 0x2545F4914F6CDD1Dull;
    struct dj_tests_layout_graph graph;  // filled before it is read

    d_tests_layout_random(&state,
                          30u,
                          36u,
                          &graph);

    for (int each = 0; each < (2 * D_GRAPH_LAYOUT_KIND_COUNT); ++each)
    {
        struct dj_graph_layout_options options;  // filled before it is read

        d_graph_layout_options_init(&options);
        options.kind      = (enum dj_graph_layout_kind)(each / 2);
        options.direction =
            ((each % 2) == 0) ? D_GRAPH_LAYOUT_RIGHT : D_GRAPH_LAYOUT_UP;
        options.grid      = 20.0;

        struct dj_graph_layout* layout = d_tests_layout_make(&graph,
                                                             &options);

        D_TEST_REQUIRE(layout != NULL);

        for (uint32_t node = 0u; node < graph.node_count; ++node)
        {
            const struct dj_graph_layout_point at = d_graph_layout_position(
                                                        layout,
                                                        node);
            const double                       x  =
                (at.x - (graph.nodes[node].width / 2.0)) / 20.0;
            const double                       y  =
                (at.y - (graph.nodes[node].height / 2.0)) / 20.0;

            D_TEST_REQUIRE(fabs(x - floor(x + 0.5)) < 1e-9);
            D_TEST_REQUIRE(fabs(y - floor(y + 0.5)) < 1e-9);
        }

        d_graph_layout_free(layout);
    }

    return true;
}

/*
d_tests_layout_every_direction
  The four ways.
  Tests the following:
  - to the left is to the right seen in a mirror, bends too
  - down is to the right turned on its side, for boxes turned the same way
*/
bool
d_tests_layout_every_direction(void)
{
    uint64_t                     state = 0x853C49E6748FEA9Bull;
    struct dj_tests_layout_graph graph;   // filled before it is read
    struct dj_tests_layout_graph turned;  // filled before it is read

    d_tests_layout_random(&state,
                          24u,
                          30u,
                          &graph);
    turned = graph;

    for (uint32_t node = 0u; node < graph.node_count; ++node)
    {
        turned.nodes[node].width  = graph.nodes[node].height;
        turned.nodes[node].height = graph.nodes[node].width;
    }

    for (int kind = 0; kind < 2; ++kind)
    {
        struct dj_graph_layout_options options;  // filled before it is read

        d_graph_layout_options_init(&options);
        options.kind = (enum dj_graph_layout_kind)kind;

        struct dj_graph_layout* right = d_tests_layout_make(&graph,
                                                            &options);

        options.direction = D_GRAPH_LAYOUT_LEFT;

        struct dj_graph_layout* left = d_tests_layout_make(&graph,
                                                           &options);

        options.direction = D_GRAPH_LAYOUT_DOWN;
        options.aspect    = 1.0 / options.aspect;

        struct dj_graph_layout* down = d_tests_layout_make(&turned,
                                                           &options);

        D_TEST_REQUIRE( (right != NULL)  &&
                        (left != NULL)   &&
                        (down != NULL) );

        const double width = d_graph_layout_extent(right).x;

        for (uint32_t node = 0u; node < graph.node_count; ++node)
        {
            const struct dj_graph_layout_point at = d_graph_layout_position(
                                                        right,
                                                        node);

            D_TEST_REQUIRE(fabs((width - d_graph_layout_position(left,
                                                                 node).x) -
                                at.x) < 1e-9);
            D_TEST_REQUIRE(fabs(d_graph_layout_position(left,
                                                        node).y - at.y) < 1e-9);
            D_TEST_REQUIRE(fabs(d_graph_layout_position(down,
                                                        node).y - at.x) < 1e-9);
            D_TEST_REQUIRE(fabs(d_graph_layout_position(down,
                                                        node).x - at.y) < 1e-9);
        }

        for (uint32_t link = 0u; link < graph.link_count; ++link)
        {
            size_t                              count    = 0u;
            size_t                              others   = 0u;
            const struct dj_graph_layout_point* bends    = d_graph_layout_route(
                                                               right,
                                                               link,
                                                               &count);
            const struct dj_graph_layout_point* mirrored = d_graph_layout_route(
                                                               left,
                                                               link,
                                                               &others);

            D_TEST_REQUIRE(count == others);

            for (size_t at = 0u; at < count; ++at)
            {
                D_TEST_REQUIRE(fabs((width - mirrored[at].x) - bends[at].x) <
                               1e-9);
            }
        }

        d_graph_layout_free(right);
        d_graph_layout_free(left);
        d_graph_layout_free(down);
    }

    return true;
}

/*
d_tests_layout_every_graph
  A layout over a dj_graph.
  Tests the following:
  - nodes and links are numbered by their handles' indices, past a vertex
    removed; the removed one's place is the corner
  - it is the layout the same arrays give
  - with no sizes every vertex is a point
  - an undirected graph's tree hangs from its middle
*/
bool
d_tests_layout_every_graph(void)
{
    struct dj_graph*            graph  = NULL;
    struct dj_graph_options     kind;      // filled before it is read
    struct dj_graph_vertex_id   v[6];      // filled before they are read
    struct dj_graph_edge_id     e[4];      // filled before they are read
    struct dj_graph_layout_node nodes[6];  // filled before they are read
    struct dj_graph_layout*     layout = NULL;
    struct dj_graph_layout*     same   = NULL;

    d_graph_options_init(&kind);
    D_TEST_REQUIRE(d_container_ok(d_graph_new(&kind,
                                              &graph)));

    for (uint32_t at = 0u; at < 6u; ++at)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         NULL,
                                                         &v[at])));
        nodes[at].width  = 30.0 + (double)at;
        nodes[at].height = 20.0;
        nodes[at].flags  = D_GRAPH_LAYOUT_NODE_PLAIN;
    }

    // 0 > 2 > 3 > 4 and 0 > 4, with 5 alone and 1 taken out
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[2],
                                                   NULL,
                                                   &e[0])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[2],
                                                   v[3],
                                                   NULL,
                                                   &e[1])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[3],
                                                   v[4],
                                                   NULL,
                                                   &e[2])));
    D_TEST_REQUIRE(d_container_ok(d_graph_add_edge(graph,
                                                   v[0],
                                                   v[4],
                                                   NULL,
                                                   &e[3])));
    D_TEST_REQUIRE(d_container_ok(d_graph_remove_vertex(graph,
                                                        v[1])));
    D_TEST_REQUIRE(d_container_ok(d_graph_layout_of(graph,
                                                    nodes,
                                                    NULL,
                                                    &layout)));

    const struct dj_graph_layout_node dense[5] =
        { nodes[0], nodes[2], nodes[3], nodes[4], nodes[5] };
    const struct dj_graph_layout_link links[4] =
        { { 0u, 1u, 0.0, 0.0 }, { 1u, 2u, 0.0, 0.0 }, { 2u, 3u, 0.0, 0.0 },
          { 0u, 3u, 0.0, 0.0 } };
    const uint32_t index[5] = { 0u, 2u, 3u, 4u, 5u };
    size_t         count    = 0u;

    D_TEST_REQUIRE(d_container_ok(d_graph_layout_new(dense,
                                                     5u,
                                                     links,
                                                     4u,
                                                     NULL,
                                                     &same)));
    D_TEST_EXPECT(d_graph_layout_node_count(layout) == 6u);
    D_TEST_EXPECT(d_graph_layout_position(layout,
                                          1u).x == 0.0);

    for (uint32_t at = 0u; at < 5u; ++at)
    {
        D_TEST_EXPECT(d_graph_layout_position(layout,
                                              index[at]).x ==
                      d_graph_layout_position(
                                                                  same,
                                                                  at).x);
        D_TEST_EXPECT(d_graph_layout_position(layout,
                                              index[at]).y ==
                      d_graph_layout_position(
                                                                  same,
                                                                  at).y);
        D_TEST_EXPECT(d_graph_layout_layer(layout,
                                           index[at]) == d_graph_layout_layer(
                                                             same,
                                                             at));
    }

    D_TEST_EXPECT(d_graph_layout_route(layout,
                                       e[3].index,
                                       &count) != NULL);
    D_TEST_EXPECT(count == 4u);
    d_graph_layout_free(layout);
    d_graph_layout_free(same);

    D_TEST_REQUIRE(d_container_ok(d_graph_layout_of(graph,
                                                    NULL,
                                                    NULL,
                                                    &layout)));
    D_TEST_EXPECT(d_graph_layout_position(layout,
                                          2u).x == 64.0);
    d_graph_layout_free(layout);
    d_graph_free(graph);

    // a path of five, hung from its third
    struct dj_graph_layout_options options;  // filled before it is read

    d_graph_layout_options_init(&options);
    options.kind = D_GRAPH_LAYOUT_TREE;
    kind.flags   = D_GRAPH_FLAG_UNDIRECTED;
    D_TEST_REQUIRE(d_container_ok(d_graph_new(&kind,
                                              &graph)));

    for (uint32_t at = 0u; at < 5u; ++at)
    {
        D_TEST_REQUIRE(d_container_ok(d_graph_add_vertex(graph,
                                                         NULL,
                                                         &v[at])));
        D_TEST_REQUIRE( (at == 0u) ||
                        (d_container_ok(d_graph_add_edge(graph,
                                                         v[at - 1u],
                                                         v[at],
                                                         NULL,
                                                         &e[0]))) );
    }

    D_TEST_REQUIRE(d_container_ok(d_graph_layout_of(graph,
                                                    nodes,
                                                    &options,
                                                    &layout)));
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       2u) == 0u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       0u) == 2u);
    D_TEST_EXPECT(d_graph_layout_layer(layout,
                                       4u) == 2u);
    d_graph_layout_free(layout);
    d_graph_free(graph);

    return true;
}

/*
d_tests_layout_every_absent
  Numbers that name nothing, and copies.
  Tests the following:
  - in every kind, a graph whose numbers have gaps is laid out as the same one
    without them, and a gap's place is the corner
  - a link to a gap is refused; a graph of gaps alone has no extent
  - a copy answers as its layout does, bends too, after that is freed
*/
bool
d_tests_layout_every_absent(void)
{
    uint64_t                     state  = 0x9E3779B97F4A7C15ull;
    struct dj_tests_layout_graph graph;  // filled before it is read
    struct dj_tests_layout_graph gaps;   // filled before it is read
    struct dj_graph_layout*      layout = NULL;
    struct dj_graph_layout*      copy   = NULL;

    d_tests_layout_random(&state,
                          20u,
                          30u,
                          &graph);
    gaps            = graph;
    gaps.node_count = 40u;
    gaps.link_count = 60u;

    // node n is 2n + 1, and link l is 2l; between them, nothing
    for (uint32_t node = 0u; node < 20u; ++node)
    {
        gaps.nodes[(2u * node) + 1u] = graph.nodes[node];
        gaps.nodes[2u * node].flags  = D_GRAPH_LAYOUT_NODE_ABSENT;
    }

    for (uint32_t link = 0u; link < 30u; ++link)
    {
        gaps.links[2u * link]             = graph.links[link];
        gaps.links[2u * link].from        = (2u * graph.links[link].from) + 1u;
        gaps.links[2u * link].to          = (2u * graph.links[link].to) + 1u;
        gaps.links[(2u * link) + 1u].from = D_GRAPH_LAYOUT_NO_LINK;
    }

    for (int kind = 0; kind < D_GRAPH_LAYOUT_KIND_COUNT; ++kind)
    {
        struct dj_graph_layout_options options;  // filled before it is read

        d_graph_layout_options_init(&options);
        options.kind = (enum dj_graph_layout_kind)kind;
        layout       = d_tests_layout_make(&graph,
                                           &options);

        struct dj_graph_layout* other = d_tests_layout_make(&gaps,
                                                            &options);

        D_TEST_REQUIRE( (layout != NULL) &&
                        (other != NULL) );
        D_TEST_REQUIRE(d_container_ok(d_graph_layout_new_copy(layout,
                                                              &copy)));
        D_TEST_EXPECT(d_graph_layout_extent(copy).x ==
                      d_graph_layout_extent(layout).x);
        d_graph_layout_free(layout);

        for (uint32_t node = 0u; node < 20u; ++node)
        {
            const struct dj_graph_layout_point one = d_graph_layout_position(
                                                         copy,
                                                         node);
            const struct dj_graph_layout_point two = d_graph_layout_position(
                                                         other,
                                                         (2u * node) + 1u);

            D_TEST_REQUIRE( (one.x == two.x) &&
                            (one.y == two.y) );
            D_TEST_REQUIRE(d_graph_layout_position(other,
                                                   2u * node).x == 0.0);
        }

        for (uint32_t link = 0u; link < 30u; ++link)
        {
            size_t                              of_copy  = 0u;
            size_t                              of_other = 0u;
            const struct dj_graph_layout_point* one      = d_graph_layout_route(
                                                               copy,
                                                               link,
                                                               &of_copy);
            const struct dj_graph_layout_point* two      = d_graph_layout_route(
                                                               other,
                                                               2u * link,
                                                               &of_other);

            D_TEST_REQUIRE(of_copy == of_other);
            D_TEST_REQUIRE( (of_copy == 0u) ||
                            (one[0].y == two[0].y) );
        }

        d_graph_layout_free(copy);
        d_graph_layout_free(other);
    }

    gaps.links[0].to = 4u;
    layout           = d_tests_layout_make(&gaps,
                                           NULL);
    D_TEST_EXPECT(layout == NULL);

    for (uint32_t node = 0u; node < 40u; ++node)
    {
        gaps.nodes[node].flags = D_GRAPH_LAYOUT_NODE_ABSENT;
    }

    for (int kind = 0; kind < D_GRAPH_LAYOUT_KIND_COUNT; ++kind)
    {
        struct dj_graph_layout_options options;  // filled before it is read

        d_graph_layout_options_init(&options);
        options.kind    = (enum dj_graph_layout_kind)kind;
        gaps.link_count = 0u;
        layout          = d_tests_layout_make(&gaps,
                                              &options);
        D_TEST_REQUIRE(layout != NULL);
        D_TEST_EXPECT(d_graph_layout_extent(layout).x == 0.0);
        D_TEST_EXPECT(d_graph_layout_layer_count(layout) == 0u);
        d_graph_layout_free(layout);
    }

    D_TEST_EXPECT(d_container_ok(d_graph_layout_new_copy(NULL,
                                                         &copy)));
    D_TEST_EXPECT(copy == NULL);
    D_TEST_EXPECT(d_container_failed(d_graph_layout_new_copy(NULL,
                                                             NULL)));

    return true;
}
