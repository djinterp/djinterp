/*******************************************************************************
* djinterp [container]                                          graph_layout.hpp
*
*   Where a DGraph's vertices go in a picture: the C++ face of
* c/container/graph/graph_layout.h, which does all of the work.
*   A DGraphLayout holds the C layout itself, and reads it by a DGraph's own
* handles; its options, its nodes and its points are the C ones, so nothing is
* copied on the way in or out but the graph's edges. graph_layout.h says what
* each kind of layout is.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/graph/graph_layout.hpp"
*
*     djinterp::DGraphLayoutOptions options(D_GRAPH_LAYOUT_TREE,
*                                           D_GRAPH_LAYOUT_DOWN);
*     djinterp::DGraphLayout::result layout =
*         djinterp::graph_layout(graph, size_of, options);
*
*     if (layout.has_value())
*     {
*         dj_graph_layout_point at = layout->position(vertex);
*         ...
*     }
*
*   size_of is called with the graph and a vertex, and gives its box as a
* DGraphLayoutNode. Without one, graph_layout(graph) lays out points.
*
* OPTIONS
* -------
*   DGraphLayoutOptions, in a header of its own, graph_layout_options.hpp,
* which this one includes: dj_graph_layout_options with its defaults in place.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++98; what uses it
* links the C layouts.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/graph/graph_layout.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT IS LAID OUT
    ----------------
    1.  Nodes
         1.  DGraphLayoutNode
         2.  DGraphLayoutPoints
2.  LAYOUTS
    -------
    1.  A layout
         1.  DGraphLayout
    2.  Making one
         1.  graph_layout
*/

#ifndef DJINTERP_CONTAINER_GRAPH_LAYOUT_HPP
#define DJINTERP_CONTAINER_GRAPH_LAYOUT_HPP 1

// djinterp
#include "../../djinterp.hpp"                         // framework root
#include "../../../c/container/graph/graph_layout.h"  // dj_graph_layout
#include "./graph.hpp"                                // DGraph, the handles,
                                                      // DGraphError
#include "./graph_layout_options.hpp"                 // DGraphLayoutOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"      // re_std::uint32_t
#include "../../../../re_std/cpp/expected/expected.hpp"    // re_std::expected
#include "../../../../re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected
// std
#include <algorithm>  // std::swap, before C++11
#include <cstddef>    // std::size_t
#include <utility>    // std::swap
#include <vector>     // std::vector


NS_DJINTERP


//==============================================================================
// 1.  WHAT IS LAID OUT
//==============================================================================

// 1.1    Nodes
//------------------------------------------------------------------------------
// 1.1.1
// DGraphLayoutNode
//   struct: a node as a layout sees it: the C node, made in one expression.
struct DGraphLayoutNode : public ::dj_graph_layout_node
{
    /**
     * @brief Makes a node of a size, and what it asks for.
     *
     * @param[in] _width   its width.
     * @param[in] _height  its height.
     * @param[in] _flags   dj_graph_layout_node_flag values, OR-ed together.
     */
    explicit
    DGraphLayoutNode(
        double       _width  = 0.0,
        double       _height = 0.0,
        unsigned int _flags  = D_GRAPH_LAYOUT_NODE_PLAIN
    )
    {
        width  = _width;
        height = _height;
        flags  = _flags;
    }
};

// 1.1.2
// DGraphLayoutPoints
//   struct: the points a link bends at, as a range: the layout's own array,
// good while the layout is.
struct DGraphLayoutPoints
{
    // value_type
    //   type: a point.
    typedef ::dj_graph_layout_point value_type;

    // const_iterator
    //   type: walks the points.
    typedef const value_type* const_iterator;

    // size_type
    //   type: counts points.
    typedef std::size_t size_type;

    /**
     * @brief The first point.
     *
     * @return where the points begin.
     */
    D_NODISCARD
    const_iterator begin() const D_NOEXCEPT
    {
        return m_first;
    }

    /**
     * @brief One past the last point.
     *
     * @return where they end.
     */
    D_NODISCARD
    const_iterator end() const D_NOEXCEPT
    {
        return m_first + m_count;
    }

    /**
     * @brief How many points there are.
     *
     * @return the count.
     */
    D_NODISCARD
    size_type size() const D_NOEXCEPT
    {
        return m_count;
    }

    /**
     * @brief Whether there are none: the link runs straight.
     *
     * @return `true` if so.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return (m_count == 0u);
    }

    /**
     * @brief One of the points.
     *
     * @param[in] _at  its place, below size().
     * @return the point.
     */
    D_NODISCARD
    const value_type& operator[](
        size_type _at
    ) const D_NOEXCEPT
    {
        return m_first[_at];
    }

    const_iterator m_first;
    size_type      m_count;
};


//==============================================================================
// 2.  LAYOUTS
//==============================================================================

// 2.1    A layout
//------------------------------------------------------------------------------
// 2.1.1
// DGraphLayout
//   class: a graph laid out: the C layout, owned. An empty one, as one moved
// from is, answers as d_graph_layout_position and its kin answer NULL. A copy
// that could not be allocated is empty.
class DGraphLayout
{
public:
    // size_type
    //   type: counts, and numbers of nodes and links.
    typedef std::size_t size_type;

    // point_type
    //   type: a place in the layout.
    typedef ::dj_graph_layout_point point_type;

    // result
    //   type: a layout, or why there is none.
    typedef re_std::expected<DGraphLayout, DGraphError::value> result;

    /**
     * @brief Makes an empty layout, or takes one the C face made.
     *
     * @param[in] _layout  the layout to own; NULL for none.
     */
    explicit
    DGraphLayout(
        ::dj_graph_layout* _layout = NULL
    ) D_NOEXCEPT
        : m_layout(_layout)
    {}

    /**
     * @brief Copies a layout.
     *
     * @param[in] _other  the other layout.
     */
    DGraphLayout(
        const DGraphLayout& _other
    )
        : m_layout(NULL)
    {
        (void)::d_graph_layout_new_copy(_other.m_layout,
                                        &m_layout);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Takes another layout's, leaving it empty.
     *
     * @param[in,out] _other  the other layout.
     */
    DGraphLayout(
        DGraphLayout&& _other
    ) D_NOEXCEPT
        : m_layout(_other.m_layout)
    {
        _other.m_layout = NULL;
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Frees the layout.
     */
    ~DGraphLayout()
    {
        ::d_graph_layout_free(m_layout);
    }

    /**
     * @brief Takes another layout: a copy of it, or, where it is given up, the
     *        layout itself.
     *
     * @param[in] _other  the other layout.
     * @return this layout.
     */
    DGraphLayout& operator=(
        DGraphLayout _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two layouts.
     *
     * @param[in,out] _other  the other layout.
     */
    void swap(
        DGraphLayout& _other
    ) D_NOEXCEPT
    {
        std::swap(m_layout,
                  _other.m_layout);

        return;
    }

    /**
     * @brief Where a vertex goes: the middle of its box.
     *
     * @param[in] _vertex  the vertex.
     * @return the place; (0, 0) for one the graph did not have.
     */
    D_NODISCARD
    point_type position(
        DGraphVertexId _vertex
    ) const D_NOEXCEPT
    {
        return ::d_graph_layout_position(m_layout,
                                         _vertex.index());
    }

    /**
     * @brief The layer a vertex is in, from 0.
     *
     * @param[in] _vertex  the vertex.
     * @return the layer; 0 for one the graph did not have.
     */
    D_NODISCARD
    re_std::uint32_t layer(
        DGraphVertexId _vertex
    ) const D_NOEXCEPT
    {
        return ::d_graph_layout_layer(m_layout,
                                      _vertex.index());
    }

    /**
     * @brief The points an edge bends at, from its source to its target, its
     *        ends left out.
     *
     * @param[in] _edge  the edge.
     * @return the points; none where it runs straight.
     */
    D_NODISCARD
    DGraphLayoutPoints route(
        DGraphEdgeId _edge
    ) const D_NOEXCEPT
    {
        DGraphLayoutPoints points = { NULL, 0u };

        points.m_first = ::d_graph_layout_route(m_layout,
                                                _edge.index(),
                                                &points.m_count);

        return points;
    }

    /**
     * @brief How many layers there are.
     *
     * @return the count.
     */
    D_NODISCARD
    re_std::uint32_t layer_count() const D_NOEXCEPT
    {
        return ::d_graph_layout_layer_count(m_layout);
    }

    /**
     * @brief How many times edges cross, in layers or on a circle.
     *
     * @return the count.
     */
    D_NODISCARD
    size_type crossings() const D_NOEXCEPT
    {
        return ::d_graph_layout_crossings(m_layout);
    }

    /**
     * @brief How far the layout reaches from (0, 0).
     *
     * @return the width and the height, as a point.
     */
    D_NODISCARD
    point_type extent() const D_NOEXCEPT
    {
        return ::d_graph_layout_extent(m_layout);
    }

    /**
     * @brief Whether there is no layout: none was made, or it was moved from.
     *
     * @return `true` if so.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return (m_layout == NULL);
    }

    /**
     * @brief The C layout, for the C face's own functions.
     *
     * @return the layout, still this one's; NULL where it is empty.
     */
    D_NODISCARD
    const ::dj_graph_layout* c_layout() const D_NOEXCEPT
    {
        return m_layout;
    }

private:
    ::dj_graph_layout* m_layout;
};

NS_INTERNAL

    // DGraphLayoutPoint
    //   struct: the size graph_layout gives every vertex where it is given no
    // function: none, a point.
    struct DGraphLayoutPoint
    {
        template<typename Graph>
        DGraphLayoutNode operator()(
            const Graph& _graph,
            DGraphVertexId _vertex
        ) const
        {
            (void)_graph;
            (void)_vertex;

            return DGraphLayoutNode();
        }
    };

NS_END  // internal

// 2.2    Making one
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief Lays out a graph's vertices and edges.
 *
 * @tparam Graph   a DGraph, or what has its interface.
 * @tparam SizeOf  gives a vertex's box: called with the graph and the vertex's
 *                 handle, and returning a dj_graph_layout_node or a
 *                 DGraphLayoutNode.
 * @param[in] _graph    the graph. An undirected one is laid out as
 *                      D_GRAPH_LAYOUT_FLAG_UNDIRECTED says, whatever the
 *                      options' flags.
 * @param[in] _size_of  the vertices' boxes.
 * @param[in] _options  how.
 * @return the layout; DGraphError::invalid_argument for options
 *         d_graph_layout_new refuses, full for too large a graph, no_memory
 *         where the C core could not allocate.
 */
template<typename Graph,
         typename SizeOf>
DGraphLayout::result
graph_layout(
    const Graph&               _graph,
    SizeOf                     _size_of,
    const DGraphLayoutOptions& _options = DGraphLayoutOptions()
)
{
    // every number absent until something has it
    const ::dj_graph_layout_link none = { D_GRAPH_LAYOUT_NO_LINK,
                                          0u,
                                          0.0,
                                          0.0 };
    std::vector< ::dj_graph_layout_node> nodes(
        _graph.vertex_bound(),
        DGraphLayoutNode(0.0,
                         0.0,
                         D_GRAPH_LAYOUT_NODE_ABSENT));
    std::vector< ::dj_graph_layout_link> links(_graph.edge_bound(),
                                               none);
    DGraphLayoutOptions                  options(_options);

    options.flags |= (_graph.is_directed()) ? 0u
                                            : D_GRAPH_LAYOUT_FLAG_UNDIRECTED;

    for (typename Graph::vertex_id vertex = _graph.first_vertex();
         !vertex.is_none();
         vertex = _graph.next_vertex(vertex))
    {
        nodes[vertex.index()]        = _size_of(_graph,
                                                vertex);
        nodes[vertex.index()].flags &=
            ~static_cast<unsigned int>(D_GRAPH_LAYOUT_NODE_ABSENT);
    }

    for (typename Graph::edge_id edge = _graph.first_edge();
         !edge.is_none();
         edge = _graph.next_edge(edge))
    {
        links[edge.index()].from = _graph.source(edge).index();
        links[edge.index()].to   = _graph.target(edge).index();
    }

    ::dj_graph_layout*            made   = NULL;
    const ::dj_container_status_t status =
        ::d_graph_layout_new((nodes.empty()) ? NULL : &nodes[0],
                             nodes.size(),
                             (links.empty()) ? NULL : &links[0],
                             links.size(),
                             &options,
                             &made);

    // the C core's words for the graph's own
    switch (::d_container_code(status))
    {
        case D_CONTAINER_STATUS_OK:
            break;

        case D_CONTAINER_STATUS_OVERFLOW:
            return re_std::unexpected<DGraphError::value>(DGraphError::full);

        case D_CONTAINER_STATUS_NO_MEMORY:
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::no_memory);

        default:
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_argument);
    }

    return DGraphLayout(made);
}

/**
 * @brief Lays out a graph with every vertex a point.
 *
 * @tparam Graph  a DGraph, or what has its interface.
 * @param[in] _graph    the graph.
 * @param[in] _options  how.
 * @return as graph_layout with sizes.
 */
template<typename Graph>
DGraphLayout::result
graph_layout(
    const Graph&               _graph,
    const DGraphLayoutOptions& _options = DGraphLayoutOptions()
)
{
    return graph_layout(_graph,
                        internal::DGraphLayoutPoint(),
                        _options);
}

NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_GRAPH_LAYOUT_HPP
