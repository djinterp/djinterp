/*******************************************************************************
* djinterp [container]                                    graph_tests_layout.cpp
*
* The C++ graph suite, block "layout": graph_layout.hpp, the face over the C
* layouts. The layouts themselves are the C suite's to test
* (tests/djinterp/c/container/graph/graph_layout_tests.h); here a DGraph's is
* held to be the one the C face gives for the same boxes and links.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/cpp/container/graph/graph_tests_layout.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#include "./graph_tests.hpp"  // corresponding header

// std
#include <cstddef>  // std::size_t
#include <utility>  // std::move, std::swap
// djinterp
#include "../../../../../inc/djinterp/c/container/graph/graph_layout.h"  // the C face
#include "../../../../../inc/djinterp/cpp/container/graph/graph.hpp"  // DGraph
#include "../../../../../inc/djinterp/cpp/container/graph/graph_layout.hpp"  // the face


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// DGlGraph
//   type: the block's graph: each vertex's value is its box's width.
typedef DGraph<double, int> DGlGraph;

// DGlBox
//   struct: gives a vertex's box: as wide as its value says, 20 high.
struct DGlBox
{
    /**
     * @brief The box.
     *
     * @param[in] _graph   the graph.
     * @param[in] _vertex  the vertex.
     * @return its box.
     */
    DGraphLayoutNode operator()(
        const DGlGraph& _graph,
        DGraphVertexId  _vertex
    ) const
    {
        return DGraphLayoutNode(_graph.vertex(_vertex),
                                20.0);
    }
};

/**
 * @brief Builds a > b > c > d with a > d, and an e alone, after a vertex that
 *        is taken out again.
 *
 * @param[out] _graph     receives the graph.
 * @param[out] _vertices  receives the five vertices.
 * @param[out] _long      receives the edge from a to d.
 */
static
void
layout_build(
    DGlGraph&       _graph,
    DGraphVertexId (&_vertices)[5],
    DGraphEdgeId&   _long
)
{
    const DGraphVertexId gone = *_graph.add_vertex(1.0);

    for (int at = 0; at < 5; ++at)
    {
        _vertices[at] = *_graph.add_vertex(30.0 + (10.0 * at));
    }

    _graph.remove_vertex(gone);
    (void)_graph.add_edge(_vertices[0],
                          _vertices[1],
                          0);
    (void)_graph.add_edge(_vertices[1],
                          _vertices[2],
                          0);
    (void)_graph.add_edge(_vertices[2],
                          _vertices[3],
                          0);
    _long = *_graph.add_edge(_vertices[0],
                             _vertices[3],
                             0);

    return;
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
tests_graph_layout_same
  A DGraph's layout is the C face's.
  Tests the following:
  - in every kind, each vertex is where d_graph_layout_new puts its box, past
    the slot of a vertex removed
  - the long edge's bends, the layers and the extent are the C layout's
*/
bool tests_graph_layout_same()
{
    DGlGraph       graph;
    DGraphVertexId vertices[5];
    DGraphEdgeId   long_edge;

    layout_build(graph,
                 vertices,
                 long_edge);

    ::dj_graph_layout_node       nodes[5];
    const ::dj_graph_layout_link links[4] = { { 0u, 1u, 0.0, 0.0 },
                                              { 1u, 2u, 0.0, 0.0 },
                                              { 2u, 3u, 0.0, 0.0 },
                                              { 0u, 3u, 0.0, 0.0 } };

    for (int at = 0; at < 5; ++at)
    {
        nodes[at] = DGraphLayoutNode(30.0 + (10.0 * at),
                                     20.0);
    }

    for (int kind = 0; kind < D_GRAPH_LAYOUT_KIND_COUNT; ++kind)
    {
        const DGraphLayoutOptions options(
                  static_cast< ::dj_graph_layout_kind>(kind),
                  D_GRAPH_LAYOUT_DOWN);
        const DGraphLayout::result layout = graph_layout(graph,
                                                         DGlBox(),
                                                         options);
        ::dj_graph_layout*         same   = NULL;

        D_TEST_REQUIRE(layout.has_value());
        D_TEST_REQUIRE(::d_container_ok(::d_graph_layout_new(nodes,
                                                             5u,
                                                             links,
                                                             4u,
                                                             &options,
                                                             &same)));

        for (std::size_t at = 0u; at < 5u; ++at)
        {
            const ::dj_graph_layout_point one =
                layout->position(vertices[at]);
            const ::dj_graph_layout_point two =
                ::d_graph_layout_position(same,
                                          at);

            D_TEST_EXPECT( (one.x == two.x) &&
                           (one.y == two.y) );
            D_TEST_EXPECT(layout->layer(vertices[at]) ==
                          ::d_graph_layout_layer(same,
                                                 at));
        }

        std::size_t                    count = 0u;
        const ::dj_graph_layout_point* bends = ::d_graph_layout_route(same,
                                                                      3u,
                                                                      &count);
        const DGraphLayoutPoints       route = layout->route(long_edge);

        D_TEST_EXPECT(route.size() == count);
        D_TEST_EXPECT(route.empty() == (kind != D_GRAPH_LAYOUT_LAYERED));

        for (std::size_t at = 0u; at < count; ++at)
        {
            D_TEST_EXPECT(route[at].x == bends[at].x);
        }

        D_TEST_EXPECT(layout->extent().x == ::d_graph_layout_extent(same).x);
        D_TEST_EXPECT(layout->layer_count() ==
                      ::d_graph_layout_layer_count(same));
        D_TEST_EXPECT(layout->crossings() == ::d_graph_layout_crossings(same));
        ::d_graph_layout_free(same);
    }

    return true;
}

/*
tests_graph_layout_owned
  A layout is a value.
  Tests the following:
  - a copy answers after the first is gone; assignment and swap exchange them
  - an empty one, and one moved from, answers nothing
*/
bool tests_graph_layout_owned()
{
    DGlGraph       graph;
    DGraphVertexId vertices[5];
    DGraphEdgeId   long_edge;
    DGraphLayout   kept;

    layout_build(graph,
                 vertices,
                 long_edge);
    D_TEST_EXPECT(kept.empty());
    D_TEST_EXPECT(kept.position(vertices[4]).x == 0.0);
    D_TEST_EXPECT(kept.route(long_edge).empty());

    double x = 0.0;

    {
        const DGraphLayout::result layout = graph_layout(graph,
                                                         DGlBox());

        D_TEST_REQUIRE(layout.has_value());
        x    = layout->position(vertices[3]).x;
        kept = *layout;
    }

    D_TEST_EXPECT(!kept.empty());
    D_TEST_EXPECT(kept.position(vertices[3]).x == x);
    D_TEST_EXPECT(kept.route(long_edge).size() == 4u);

    DGraphLayout copy(kept);
    DGraphLayout other;

    other.swap(copy);
    D_TEST_EXPECT(copy.empty());
    D_TEST_EXPECT(other.position(vertices[3]).x == x);
    D_TEST_EXPECT(other.c_layout() != kept.c_layout());

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    const ::dj_graph_layout* const held = kept.c_layout();
    DGraphLayout                   taken(std::move(kept));

    D_TEST_EXPECT(taken.c_layout() == held);
    D_TEST_EXPECT(kept.empty());
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    return true;
}

/*
tests_graph_layout_options
  What is asked for.
  Tests the following:
  - the options' defaults are the C face's; a bad one is refused by name
  - with no function every vertex is a point
  - an undirected graph's tree hangs from the middle of its path
*/
bool tests_graph_layout_options()
{
    ::dj_graph_layout_options defaults;
    DGraphLayoutOptions       options;

    ::d_graph_layout_options_init(&defaults);
    D_TEST_EXPECT(options.gap == defaults.gap);
    D_TEST_EXPECT(options.kind == defaults.kind);
    options.gap = -1.0;

    DGlGraph       path(DGraphFlag::undirected);
    DGraphVertexId vertices[5];

    for (int at = 0; at < 5; ++at)
    {
        vertices[at] = *path.add_vertex(10.0);

        if (at > 0)
        {
            (void)path.add_edge(vertices[at - 1],
                                vertices[at],
                                0);
        }
    }

    const DGraphLayout::result refused = graph_layout(path,
                                                      options);

    D_TEST_REQUIRE(!refused.has_value());
    D_TEST_EXPECT(refused.error() == DGraphError::invalid_argument);

    const DGraphLayout::result tree =
        graph_layout(path,
                     DGraphLayoutOptions(D_GRAPH_LAYOUT_TREE));

    D_TEST_REQUIRE(tree.has_value());
    D_TEST_EXPECT(tree->layer(vertices[2]) == 0u);
    D_TEST_EXPECT(tree->layer_count() == 3u);
    D_TEST_EXPECT(tree->extent().x == (2.0 * defaults.layer_gap));

    return true;
}

NS_END  // testing
NS_END  // djinterp
