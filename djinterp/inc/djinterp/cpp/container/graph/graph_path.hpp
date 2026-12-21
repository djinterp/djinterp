/*******************************************************************************
* djinterp [container]                                            graph_path.hpp
*
*   Shortest paths over a DGraph (graph.hpp), from one vertex to every vertex
* it reaches: by edge count, and by weight, with Dijkstra's algorithm for
* weights that are never negative, Bellman-Ford's for weights of either sign,
* and one pass in topological order for a graph without cycles. They are the
* C graph's (c/container/graph/graph_path.h), made templates over the graph
* interface graph_traverse.hpp names and over the type of a distance.
*   A weight is a function of an edge: an object called as
* `_weight(_graph, _edge)`, giving a value a Distance is made from. Two are
* ready-made: DGraphUnitWeight, which weighs every edge 1, and
* DGraphValueWeight, which weighs an edge by its value. A weight must be
* finite, and a weight that is not (NaN, or an infinity) ends the search with
* DGraphError::invalid_weight.
*   A search's result is a DGraphPaths: for each vertex the graph had, whether
* it was reached, its distance, and the edge its path arrives by, from which
* the whole path is read back. Where there are several shortest paths, the one
* kept is the one the search found first, so the same graph always gives the
* same paths.
*
* HOW TO USE
* ----------
*     typedef djinterp::DGraph<std::string, double> roads_type;
*
*     re_std::expected<djinterp::DGraphPaths<double>,
*                      djinterp::DGraphError::value> paths =
*         djinterp::graph_paths_dijkstra<double>(
*             roads, ames, djinterp::DGraphDirection::out,
*             djinterp::DGraphValueWeight<double>());
*
*     if ( (paths.has_value()) &&
*          (paths->reached(boone)) )
*     {
*         std::vector<roads_type::edge_id> route;
*
*         paths->path(boone, std::back_inserter(route));
*     }
*
* OPTIONS
* -------
*   Each search's direction and weight.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++98. Built with
* -ffinite-math-only or its kin, no weight is refused as infinite or NaN.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/graph/graph_path.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WEIGHTS AND PATHS
    -----------------
    1.  Ready-made weights
         1.  DGraphUnitWeight
         2.  DGraphValueWeight
    2.  What a search makes
         1.  DGraphPathsData
    3.  DGraphPaths
         1.  DGraphPaths
2.  INTERNALS
    ---------
    1.  Weighing and relaxing
         1.  graph_finite
         2.  graph_paths_check
         3.  graph_weigh
         4.  graph_bellman_round
         5.  graph_relax_from
    2.  Dijkstra's queue
         1.  DGraphHeapEntry
         2.  DGraphHeapOrder
         3.  DGraphDijkstra
    3.  Topological order
         1.  graph_dag_order
3.  SEARCHES
    --------
    1.  By edge count
         1.  graph_paths_bfs
    2.  By weight
         1.  graph_paths_dijkstra
         2.  graph_paths_bellman_ford
         3.  graph_paths_dag
*/

#ifndef DJINTERP_CONTAINER_GRAPH_PATH_HPP
#define DJINTERP_CONTAINER_GRAPH_PATH_HPP 1

// djinterp
#include "../../djinterp.hpp"    // framework root
#include "./graph.hpp"           // DGraph, the handles, DGraphError
#include "./graph_traverse.hpp"  // DGraphDirection, the searches' internals
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"      // re_std::uint32_t
#include "../../../../re_std/cpp/expected/expected.hpp"    // re_std::expected
#include "../../../../re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected
// std
#include <algorithm>  // std::push_heap, std::pop_heap, std::swap
#include <cstddef>    // std::size_t
#include <utility>    // std::swap
#include <vector>     // std::vector


NS_DJINTERP


//==============================================================================
// 1.  WEIGHTS AND PATHS
//==============================================================================

// 1.1    Ready-made weights
//------------------------------------------------------------------------------
// 1.1.1
// DGraphUnitWeight
//   struct: weighs every edge 1, so that a path's weight is its edge count.
template<typename Distance>
struct DGraphUnitWeight
{
    /**
     * @brief An edge's weight: 1.
     *
     * @param[in] _graph  the graph; unread.
     * @param[in] _edge   the edge; unread.
     * @return Distance(1).
     */
    template<typename Graph>
    Distance operator()(
        const Graph&            _graph,
        typename Graph::edge_id _edge
    ) const
    {
        (void)_graph;
        (void)_edge;

        return Distance(1);
    }
};

// 1.1.2
// DGraphValueWeight
//   struct: weighs an edge by its value, made a Distance.
template<typename Distance>
struct DGraphValueWeight
{
    /**
     * @brief An edge's weight: its value.
     *
     * @param[in] _graph  the graph.
     * @param[in] _edge   the edge, which lives.
     * @return the edge's value, as a Distance.
     */
    template<typename Graph>
    Distance operator()(
        const Graph&            _graph,
        typename Graph::edge_id _edge
    ) const
    {
        return static_cast<Distance>(_graph.edge(_edge));
    }
};

// 1.2    What a search makes
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.2.1
    // DGraphPathsData
    //   struct: shortest paths as the searches below fill them: for each slot
    // the graph had made, whether its vertex is reached, its distance, the
    // edge its path arrives by, the vertex before it, and the vertex's
    // generation then (0 where the slot held none).
    template<typename Distance>
    struct DGraphPathsData
    {
        /**
         * @brief Readies paths over a graph from a source: nothing reached but
         *        the source, at distance Distance().
         *
         * @param[in] _graph   the graph.
         * @param[in] _source  the source, which lives.
         */
        template<typename Graph>
        DGraphPathsData(
            const Graph&              _graph,
            typename Graph::vertex_id _source
        )
            : m_source(_source),
              m_reached(_graph.vertex_bound(),
                        0u),
              m_distance(_graph.vertex_bound(),
                         Distance()),
              m_edge(_graph.vertex_bound()),
              m_parent(_graph.vertex_bound(),
                       GRAPH_NIL),
              m_generation(_graph.vertex_bound(),
                           0u)
        {
            // each live slot keeps its vertex's generation
            for (typename Graph::vertex_id vertex = _graph.first_vertex();
                 !vertex.is_none();
                 vertex = _graph.next_vertex(vertex))
            {
                m_generation[vertex.index()] = vertex.generation();
            }

            m_reached[_source.index()] = 1u;
        }

        /**
         * @brief Records that a vertex is reached, or reached more cheaply, by
         *        an edge from another.
         *
         * @param[in] _vertex    the vertex's slot.
         * @param[in] _distance  its new distance.
         * @param[in] _edge      the edge it now arrives by.
         * @param[in] _parent    the slot of the vertex the edge leaves.
         */
        void reach(
            re_std::uint32_t _vertex,
            const Distance&  _distance,
            DGraphEdgeId     _edge,
            re_std::uint32_t _parent
        )
        {
            m_reached[_vertex]  = 1u;
            m_distance[_vertex] = _distance;
            m_edge[_vertex]     = _edge;
            m_parent[_vertex]   = _parent;

            return;
        }

        /**
         * @brief Relaxes an edge one way: where its near end is reached and
         *        its far end is reached more cheaply through it, the far end
         *        takes it.
         *
         * @param[in] _edge    the edge.
         * @param[in] _near    the slot of the end it is taken from.
         * @param[in] _far     the slot of the end it leads to.
         * @param[in] _weight  its weight.
         * @return `true` if the far end's path changed.
         */
        bool relax(
            DGraphEdgeId     _edge,
            re_std::uint32_t _near,
            re_std::uint32_t _far,
            const Distance&  _weight
        )
        {
            // only a reached vertex extends a path
            if (m_reached[_near] == 0u)
            {
                return false;
            }

            const Distance distance = m_distance[_near] + _weight;

            // a vertex not yet reached, or reached at a greater distance
            if ( (m_reached[_far] == 0u) ||
                 (distance < m_distance[_far]) )
            {
                reach(_far,
                      distance,
                      _edge,
                      _near);

                return true;
            }

            return false;
        }

        DGraphVertexId                m_source;
        std::vector<unsigned char>    m_reached;
        std::vector<Distance>         m_distance;
        std::vector<DGraphEdgeId>     m_edge;
        std::vector<re_std::uint32_t> m_parent;
        std::vector<re_std::uint32_t> m_generation;
    };

NS_END  // internal

// 1.3    DGraphPaths
//------------------------------------------------------------------------------
// 1.3.1
// DGraphPaths
//   class: the shortest paths from one vertex: for each vertex the graph had
// when they were found, whether it is reached, at what distance, and by what
// path. A handle is matched by its generation too, so a vertex added later in
// a reused slot is not taken for the one measured.
template<typename Distance>
class DGraphPaths
{
public:
    // distance_type
    //   type: a distance.
    typedef Distance distance_type;

    // size_type
    //   type: counts.
    typedef std::size_t size_type;

    // distance_result
    //   type: a distance, or why there is none.
    typedef re_std::expected<Distance, DGraphError::value> distance_result;

    // count_result
    //   type: a count, or why there is none.
    typedef re_std::expected<size_type, DGraphError::value> count_result;

    // check_result
    //   type: whether a vertex has a path, or why not.
    typedef re_std::expected<void, DGraphError::value> check_result;

    /**
     * @brief Makes paths from nowhere, reaching nothing.
     */
    DGraphPaths()
        : m_source(),
          m_reached(),
          m_distance(),
          m_edge(),
          m_parent(),
          m_generation()
    {}

    /**
     * @brief Makes paths from what a search filled, taking its arrays.
     *
     * @param[in,out] _data  the filled data; left empty.
     */
    explicit
    DGraphPaths(
        internal::DGraphPathsData<Distance>& _data
    )
        : m_source(_data.m_source),
          m_reached(),
          m_distance(),
          m_edge(),
          m_parent(),
          m_generation()
    {
        m_reached.swap(_data.m_reached);
        m_distance.swap(_data.m_distance);
        m_edge.swap(_data.m_edge);
        m_parent.swap(_data.m_parent);
        m_generation.swap(_data.m_generation);
    }

    /**
     * @brief The vertex the paths start at.
     *
     * @return its handle; the handle that names nothing for paths from
     *         nowhere.
     */
    D_NODISCARD
    DGraphVertexId source() const D_NOEXCEPT
    {
        return m_source;
    }

    /**
     * @brief Whether a handle names a vertex the graph had when the paths
     *        were found.
     *
     * @param[in] _vertex  the handle.
     * @return `true` if it does.
     */
    D_NODISCARD
    bool contains(
        DGraphVertexId _vertex
    ) const D_NOEXCEPT
    {
        return ( (_vertex.index() < m_generation.size())  &&
                 (!_vertex.is_none())                     &&
                 (m_generation[_vertex.index()] == _vertex.generation()) );
    }

    /**
     * @brief Whether a vertex is reached from the source.
     *
     * @param[in] _vertex  the vertex.
     * @return `true` if it is a vertex the graph had, and reached; the source
     *         is.
     */
    D_NODISCARD
    bool reached(
        DGraphVertexId _vertex
    ) const D_NOEXCEPT
    {
        return ( (contains(_vertex)) &&
                 (m_reached[_vertex.index()] != 0u) );
    }

    /**
     * @brief A vertex's distance from the source: the weight of its shortest
     *        path.
     *
     * @param[in] _vertex  the vertex.
     * @return the distance, Distance() for the source; else
     *         DGraphError::invalid_handle if _vertex names no vertex the graph
     *         had, or ::unreached if it is not reached.
     */
    D_NODISCARD
    distance_result distance(
        DGraphVertexId _vertex
    ) const
    {
        const check_result checked = check(_vertex);

        // only a reached vertex has a distance
        if (!checked.has_value())
        {
            return re_std::unexpected<DGraphError::value>(checked.error());
        }

        return m_distance[_vertex.index()];
    }

    /**
     * @brief The number of edges on a vertex's path.
     *
     * @param[in] _vertex  the vertex.
     * @return the count, 0 for the source; else DGraphError::invalid_handle or
     *         ::unreached, as distance gives them.
     */
    D_NODISCARD
    count_result hops(
        DGraphVertexId _vertex
    ) const
    {
        const check_result checked = check(_vertex);

        // only a reached vertex has a path
        if (!checked.has_value())
        {
            return re_std::unexpected<DGraphError::value>(checked.error());
        }

        return m_length(_vertex.index());
    }

    /**
     * @brief The edge a vertex's path arrives by: its last.
     *
     * @param[in] _vertex  the vertex.
     * @return the edge's handle; the handle that names nothing for the
     *         source, or a vertex not reached.
     */
    D_NODISCARD
    DGraphEdgeId edge_to(
        DGraphVertexId _vertex
    ) const D_NOEXCEPT
    {
        return (reached(_vertex)) ? m_edge[_vertex.index()]
                                  : DGraphEdgeId();
    }

    /**
     * @brief The vertex before another on its path.
     *
     * @param[in] _vertex  the vertex.
     * @return the previous vertex's handle; the handle that names nothing for
     *         the source, or a vertex not reached.
     */
    D_NODISCARD
    DGraphVertexId previous(
        DGraphVertexId _vertex
    ) const D_NOEXCEPT
    {
        // the source, and anything not reached, has no vertex before it
        if ( (!reached(_vertex)) ||
             (m_parent[_vertex.index()] == internal::GRAPH_NIL) )
        {
            return DGraphVertexId();
        }

        const re_std::uint32_t parent = m_parent[_vertex.index()];

        return DGraphVertexId(parent,
                              m_generation[parent]);
    }

    /**
     * @brief A vertex's path, as its edges, from the source.
     *
     * @param[in]  _vertex  the vertex.
     * @param[out] _out     receives each edge's handle, in order.
     * @return how many were written, 0 for the source; else
     *         DGraphError::invalid_handle or ::unreached, as distance gives
     *         them, with nothing written.
     */
    template<typename OutputIterator>
    count_result path(
        DGraphVertexId _vertex,
        OutputIterator _out
    ) const
    {
        const check_result checked = check(_vertex);

        // only a reached vertex has a path
        if (!checked.has_value())
        {
            return re_std::unexpected<DGraphError::value>(checked.error());
        }

        std::vector<DGraphEdgeId> edges;
        re_std::uint32_t          at = _vertex.index();

        // back to the source, one parent at a time
        while (m_parent[at] != internal::GRAPH_NIL)
        {
            edges.push_back(m_edge[at]);
            at = m_parent[at];
        }

        // from the source forward
        for (size_type left = edges.size(); left > 0u; --left)
        {
            *_out = edges[left - 1u];
            ++_out;
        }

        return edges.size();
    }

    /**
     * @brief A vertex's path, as its vertices, from the source to the vertex.
     *
     * @param[in]  _vertex  the vertex.
     * @param[out] _out     receives each vertex's handle, in order.
     * @return how many were written, 1 for the source; else
     *         DGraphError::invalid_handle or ::unreached, as distance gives
     *         them, with nothing written.
     */
    template<typename OutputIterator>
    count_result vertices(
        DGraphVertexId _vertex,
        OutputIterator _out
    ) const
    {
        const check_result checked = check(_vertex);

        // only a reached vertex has a path
        if (!checked.has_value())
        {
            return re_std::unexpected<DGraphError::value>(checked.error());
        }

        std::vector<re_std::uint32_t> slots(1u,
                                            _vertex.index());

        // back to the source, one parent at a time
        while (m_parent[slots.back()] != internal::GRAPH_NIL)
        {
            slots.push_back(m_parent[slots.back()]);
        }

        // from the source forward
        for (size_type left = slots.size(); left > 0u; --left)
        {
            const re_std::uint32_t slot = slots[left - 1u];

            *_out = DGraphVertexId(slot,
                                   m_generation[slot]);
            ++_out;
        }

        return slots.size();
    }

    /**
     * @brief Whether a vertex has a path, and if not, why.
     *
     * @param[in] _vertex  the vertex.
     * @return done if it is reached; else DGraphError::invalid_handle if
     *         _vertex names no vertex the graph had, or ::unreached if it is
     *         not reached.
     */
    D_NODISCARD
    check_result check(
        DGraphVertexId _vertex
    ) const
    {
        // a vertex the graph did not have
        if (!contains(_vertex))
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_handle);
        }

        // one the search did not reach
        if (m_reached[_vertex.index()] == 0u)
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::unreached);
        }

        return check_result();
    }

    /**
     * @brief Exchanges two sets of paths.
     *
     * @param[in,out] _other  the other paths.
     */
    void swap(
        DGraphPaths& _other
    ) D_NOEXCEPT
    {
        std::swap(m_source,
                  _other.m_source);
        m_reached.swap(_other.m_reached);
        m_distance.swap(_other.m_distance);
        m_edge.swap(_other.m_edge);
        m_parent.swap(_other.m_parent);
        m_generation.swap(_other.m_generation);

        return;
    }

private:

    /**
     * @brief The edges on a reached vertex's path, counted back to the
     *        source.
     *
     * @param[in] _slot  the vertex's slot.
     * @return the count.
     */
    size_type m_length(
        re_std::uint32_t _slot
    ) const D_NOEXCEPT
    {
        size_type        length = 0u;
        re_std::uint32_t at     = _slot;

        // one parent at a time, back to the source, which has none
        while (m_parent[at] != internal::GRAPH_NIL)
        {
            at      = m_parent[at];
            length += 1u;
        }

        return length;
    }

    DGraphVertexId                m_source;
    std::vector<unsigned char>    m_reached;
    std::vector<Distance>         m_distance;
    std::vector<DGraphEdgeId>     m_edge;
    std::vector<re_std::uint32_t> m_parent;
    std::vector<re_std::uint32_t> m_generation;
};


//==============================================================================
// 2.  INTERNALS
//==============================================================================
//   What the searches below share. None of it is part of the interface.

// 2.1    Weighing and relaxing
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    /**
     * @brief Whether a distance is finite: neither NaN nor an infinity.
     *
     * @note A finite value less itself is zero, which equals itself; an
     *       infinity less itself, and NaN, give NaN, which equals nothing. An
     *       integer is always finite.
     *
     * @param[in] _value  the value.
     * @return `true` if it is finite.
     */
    template<typename Distance>
    bool
    graph_finite(
        const Distance& _value
    )
    {
        return ((_value - _value) == (_value - _value));
    }

    // 2.1.2
    /**
     * @brief The checks every path search makes before it allocates.
     *
     * @param[in] _graph      the graph.
     * @param[in] _source     the source.
     * @param[in] _direction  the way to follow edges.
     * @return done if they pass; else DGraphError::invalid_argument for a
     *         direction DGraphDirection does not name, or ::invalid_handle if
     *         _source names no vertex of the graph.
     */
    template<typename Graph>
    re_std::expected<void, DGraphError::value>
    graph_paths_check(
        const Graph&              _graph,
        typename Graph::vertex_id _source,
        DGraphDirection::value    _direction
    )
    {
        // a direction the search knows
        if (!graph_valid_direction(_direction))
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_argument);
        }

        // the paths start at a live vertex
        if (!_graph.contains(_source))
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_handle);
        }

        return re_std::expected<void, DGraphError::value>();
    }

    // 2.1.3
    /**
     * @brief An edge's weight, checked.
     *
     * @param[in]  _graph    the graph.
     * @param[in]  _weight   the weight.
     * @param[in]  _edge     the edge.
     * @param[out] _out      receives the weight.
     * @return `true` if it is finite.
     */
    template<typename Distance,
             typename Graph,
             typename Weight>
    bool
    graph_weigh(
        const Graph&            _graph,
        const Weight&           _weight,
        typename Graph::edge_id _edge,
        Distance&               _out
    )
    {
        _out = static_cast<Distance>(_weight(_graph,
                                             _edge));

        return graph_finite(_out);
    }

    // 2.1.4
    /**
     * @brief One Bellman-Ford round: every edge relaxed each way the search
     *        takes it.
     *
     * @param[in]     _graph      the graph.
     * @param[in]     _weight     the weight.
     * @param[in]     _direction  the way to follow edges, valid.
     * @param[in,out] _data       the paths.
     * @param[out]    _changed    receives whether any path changed.
     * @return `true`; `false` for a weight that is NaN or infinite.
     */
    template<typename Distance,
             typename Graph,
             typename Weight>
    bool
    graph_bellman_round(
        const Graph&               _graph,
        const Weight&              _weight,
        DGraphDirection::value     _direction,
        DGraphPathsData<Distance>& _data,
        bool&                      _changed
    )
    {
        const bool along   = ( (_direction != DGraphDirection::in) ||
                               (!_graph.is_directed()) );
        const bool against = ( (_direction != DGraphDirection::out) ||
                               (!_graph.is_directed()) );

        _changed = false;

        // each edge in the graph, once
        for (typename Graph::edge_id current = _graph.first_edge();
             !current.is_none();
             current = _graph.next_edge(current))
        {
            Distance weight = Distance();

            if (!graph_weigh(_graph,
                             _weight,
                             current,
                             weight))
            {
                return false;
            }

            const re_std::uint32_t from = _graph.source(current).index();
            const re_std::uint32_t to   = _graph.target(current).index();

            // along it, where the search goes that way
            if ( (along) &&
                 (_data.relax(current,
                              from,
                              to,
                              weight)) )
            {
                _changed = true;
            }

            // against it, where the search goes that way
            if ( (against) &&
                 (_data.relax(current,
                              to,
                              from,
                              weight)) )
            {
                _changed = true;
            }
        }

        return true;
    }

    // 2.1.5
    /**
     * @brief Relaxes every edge a direction's walk gives at one vertex, each
     *        weighed: what one step of a pass in topological order does.
     *
     * @param[in]     _graph      the graph.
     * @param[in]     _weight     the weight.
     * @param[in]     _direction  the way to follow edges, valid.
     * @param[in]     _here       the vertex, final.
     * @param[in,out] _data       the paths.
     * @return `true`; `false` for a weight that is NaN or infinite.
     */
    template<typename Distance,
             typename Graph,
             typename Weight>
    bool
    graph_relax_from(
        const Graph&               _graph,
        const Weight&              _weight,
        DGraphDirection::value     _direction,
        typename Graph::vertex_id  _here,
        DGraphPathsData<Distance>& _data
    )
    {
        // each edge from it, weighed, may shorten its other end's path
        for (typename Graph::edge_id current = graph_first_edge(_graph,
                                                                _here,
                                                                _direction);
             !current.is_none();
             current = graph_next_edge(_graph,
                                       _here,
                                       current,
                                       _direction))
        {
            Distance weight = Distance();

            if (!graph_weigh(_graph,
                             _weight,
                             current,
                             weight))
            {
                return false;
            }

            (void)_data.relax(current,
                              _here.index(),
                              _graph.opposite(current,
                                              _here).index(),
                              weight);
        }

        return true;
    }

NS_END  // internal

// 2.2    Dijkstra's queue
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    // DGraphHeapEntry
    //   struct: a vertex waiting in Dijkstra's queue, at the distance it was
    // queued with, and when it was queued.
    template<typename Distance>
    struct DGraphHeapEntry
    {
        Distance         m_key;
        std::size_t      m_order;
        re_std::uint32_t m_vertex;
    };

    // 2.2.2
    // DGraphHeapOrder
    //   struct: the queue's order, for std::push_heap and std::pop_heap: an
    // entry comes after another with a smaller key, or with an equal key
    // queued earlier, so the heap's top is the nearest, the earliest among
    // equals, and every order of pushes pops the same way.
    template<typename Distance>
    struct DGraphHeapOrder
    {
        /**
         * @brief Whether one entry comes after another.
         *
         * @param[in] _first   one entry.
         * @param[in] _second  the other.
         * @return `true` if _first comes after _second.
         */
        bool operator()(
            const DGraphHeapEntry<Distance>& _first,
            const DGraphHeapEntry<Distance>& _second
        ) const
        {
            return ( (_second.m_key < _first.m_key) ||
                     ( (!(_first.m_key < _second.m_key)) &&
                       (_second.m_order < _first.m_order) ) );
        }
    };

    // 2.2.3
    // DGraphDijkstra
    //   class: Dijkstra's search: the paths it fills, each vertex's whether
    // settled, and its queue, which holds a vertex once for each time its
    // distance fell.
    template<typename Distance>
    class DGraphDijkstra
    {
    private:
        typedef DGraphHeapEntry<Distance> entry_type;

    public:
        /**
         * @brief Readies the search from a source, queued at Distance().
         *
         * @param[in] _graph   the graph.
         * @param[in] _source  the source, which lives.
         */
        template<typename Graph>
        DGraphDijkstra(
            const Graph&              _graph,
            typename Graph::vertex_id _source
        )
            : m_data(_graph,
                     _source),
              m_settled(_graph.vertex_bound(),
                        0u),
              m_heap(),
              m_pushed(0u)
        {
            m_push(_source.index(),
                   Distance());
        }

        /**
         * @brief Whether nothing is queued.
         *
         * @return `true` if the queue is empty.
         */
        D_NODISCARD
        bool empty() const D_NOEXCEPT
        {
            return m_heap.empty();
        }

        /**
         * @brief Takes the nearest entry from the queue, and settles its
         *        vertex if it is not settled.
         *
         * @return the vertex's slot; GRAPH_NIL for an entry left behind by a
         *         shorter path found later.
         */
        re_std::uint32_t pop()
        {
            std::pop_heap(m_heap.begin(),
                          m_heap.end(),
                          DGraphHeapOrder<Distance>());

            const re_std::uint32_t vertex = m_heap.back().m_vertex;

            m_heap.pop_back();

            // a vertex settles the first time it comes off the queue
            if (m_settled[vertex] != 0u)
            {
                return GRAPH_NIL;
            }

            m_settled[vertex] = 1u;

            return vertex;
        }

        /**
         * @brief Meets every edge from a settled vertex: each weighed, and
         *        each other end not settled reached more cheaply through it
         *        queued again.
         *
         * @param[in] _graph      the graph.
         * @param[in] _weight     the weight.
         * @param[in] _direction  the way to follow edges, valid.
         * @param[in] _here       the vertex, settled.
         * @return `true`; `false` for a weight that is negative, NaN or
         *         infinite.
         */
        template<typename Graph,
                 typename Weight>
        bool scan(
            const Graph&              _graph,
            const Weight&             _weight,
            DGraphDirection::value    _direction,
            typename Graph::vertex_id _here
        )
        {
            // each edge from it, weighed, may shorten its other end's path
            for (typename Graph::edge_id current =
                     graph_first_edge(_graph,
                                      _here,
                                      _direction);
                 !current.is_none();
                 current = graph_next_edge(_graph,
                                           _here,
                                           current,
                                           _direction))
            {
                Distance weight = Distance();

                // a weight not finite, or below zero, breaks the promise
                if ( (!graph_weigh(_graph,
                                   _weight,
                                   current,
                                   weight)) ||
                     (weight < Distance()) )
                {
                    return false;
                }

                const re_std::uint32_t other = _graph.opposite(current,
                                                               _here).index();

                // an unsettled vertex reached more cheaply is queued again
                if ( (m_settled[other] == 0u) &&
                     (m_data.relax(current,
                                   _here.index(),
                                   other,
                                   weight)) )
                {
                    m_push(other,
                           m_data.m_distance[other]);
                }
            }

            return true;
        }

        /**
         * @brief The paths the search filled.
         *
         * @return them.
         */
        D_NODISCARD
        DGraphPathsData<Distance>& data() D_NOEXCEPT
        {
            return m_data;
        }

    private:
        /**
         * @brief Queues a vertex at a distance.
         *
         * @param[in] _vertex  the vertex's slot.
         * @param[in] _key     its distance.
         */
        void m_push(
            re_std::uint32_t _vertex,
            const Distance&  _key
        )
        {
            const entry_type entry = { _key,
                                       m_pushed,
                                       _vertex };

            m_pushed += 1u;
            m_heap.push_back(entry);
            std::push_heap(m_heap.begin(),
                           m_heap.end(),
                           DGraphHeapOrder<Distance>());

            return;
        }

        DGraphPathsData<Distance>  m_data;
        std::vector<unsigned char> m_settled;
        std::vector<entry_type>    m_heap;
        std::size_t                m_pushed;
    };

NS_END  // internal

// 2.3    Topological order
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.3.1
    /**
     * @brief Searches depth-first from a source for the vertices it reaches,
     *        in finishing order, refusing a cycle.
     *
     * @note A vertex finishes after every vertex it reaches, so the finishing
     *       order read backwards puts each vertex before all it leads to.
     *
     * @param[in]  _graph      the graph, directed.
     * @param[in]  _source     the source, which lives.
     * @param[in]  _direction  out or in.
     * @param[out] _order      receives the reached vertices' slots, in
     *                         finishing order.
     * @return `true`; `false` if the search met an edge back to a vertex on
     *         its path: a cycle.
     */
    template<typename Graph>
    bool
    graph_dag_order(
        const Graph&                   _graph,
        typename Graph::vertex_id      _source,
        DGraphDirection::value         _direction,
        std::vector<re_std::uint32_t>& _order
    )
    {
        typedef typename Graph::vertex_id vertex_id;
        typedef typename Graph::edge_id   edge_id;

        std::vector<unsigned char> colour(_graph.vertex_bound(),
                                          GRAPH_WHITE);
        std::vector<edge_id>       next(_graph.vertex_bound());
        std::vector<vertex_id>     stack(1u,
                                         _source);

        _order.clear();
        colour[_source.index()] = GRAPH_GRAY;
        next[_source.index()]   = graph_first_edge(_graph,
                                                   _source,
                                                   _direction);

        // until the source finishes
        while (!stack.empty())
        {
            const vertex_id here = stack.back();
            const edge_id   step = next[here.index()];

            // a vertex with no edge left finishes
            if (step.is_none())
            {
                colour[here.index()] = GRAPH_BLACK;
                _order.push_back(here.index());
                stack.pop_back();

                continue;
            }

            const vertex_id other = _graph.opposite(step,
                                                    here);

            next[here.index()] = graph_next_edge(_graph,
                                                 here,
                                                 step,
                                                 _direction);

            // an edge back to a vertex on the path closes a cycle
            if (colour[other.index()] == GRAPH_GRAY)
            {
                return false;
            }

            // a vertex not yet reached: a level below
            if (colour[other.index()] == GRAPH_WHITE)
            {
                colour[other.index()] = GRAPH_GRAY;
                next[other.index()]   = graph_first_edge(_graph,
                                                         other,
                                                         _direction);
                stack.push_back(other);
            }
        }

        return true;
    }

NS_END  // internal


//==============================================================================
// 3.  SEARCHES
//==============================================================================

// 3.1    By edge count
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief The paths of fewest edges from a vertex to each vertex it reaches.
 *
 * @note A breadth-first search reaches each vertex first along a path of
 *       fewest edges, so the edge that discovers a vertex is its path's last.
 *
 * @param[in] _graph      the graph.
 * @param[in] _source     the vertex the paths start at.
 * @param[in] _direction  the way to follow edges.
 * @return the paths, each distance its edge count; else
 *         DGraphError::invalid_argument for a direction DGraphDirection does
 *         not name, or ::invalid_handle if _source names no vertex of the
 *         graph.
 */
template<typename Graph>
re_std::expected<DGraphPaths<std::size_t>, DGraphError::value>
graph_paths_bfs(
    const Graph&              _graph,
    typename Graph::vertex_id _source,
    DGraphDirection::value    _direction
)
{
    typedef typename Graph::vertex_id vertex_id;
    typedef typename Graph::edge_id   edge_id;

    const re_std::expected<void, DGraphError::value> checked =
        internal::graph_paths_check(_graph,
                                    _source,
                                    _direction);

    // the arguments every search checks
    if (!checked.has_value())
    {
        return re_std::unexpected<DGraphError::value>(checked.error());
    }

    internal::DGraphPathsData<std::size_t> data(_graph,
                                                _source);
    std::vector<vertex_id>                 queue(1u,
                                                 _source);

    queue.reserve(_graph.vertex_bound());

    // each vertex in the order it was reached
    for (std::size_t head = 0u; head < queue.size(); ++head)
    {
        const vertex_id here = queue[head];

        // each edge to a vertex not yet reached is that vertex's path
        for (edge_id current = internal::graph_first_edge(_graph,
                                                          here,
                                                          _direction);
             !current.is_none();
             current = internal::graph_next_edge(_graph,
                                                 here,
                                                 current,
                                                 _direction))
        {
            const vertex_id other = _graph.opposite(current,
                                                    here);

            if (data.m_reached[other.index()] != 0u)
            {
                continue;
            }

            data.reach(other.index(),
                       data.m_distance[here.index()] + 1u,
                       current,
                       here.index());
            queue.push_back(other);
        }
    }

    return DGraphPaths<std::size_t>(data);
}

// 3.2    By weight
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief The lightest paths from a vertex to each vertex it reaches, where no
 *        weight is negative: Dijkstra's algorithm.
 *
 * @note The queue holds a vertex once for each time its distance fell; a
 *       vertex is settled the first time it comes off the queue, at its least
 *       distance, and its later entries are skipped. Each weight is read and
 *       checked as its edge is met.
 *
 * @param[in] _graph      the graph.
 * @param[in] _source     the vertex the paths start at.
 * @param[in] _direction  the way to follow edges.
 * @param[in] _weight     the weight, called as _weight(_graph, edge).
 * @return the paths; else DGraphError::invalid_argument for a direction
 *         DGraphDirection does not name, ::invalid_handle if _source names no
 *         vertex of the graph, or ::invalid_weight for a weight met that is
 *         negative, NaN or infinite.
 */
template<typename Distance,
         typename Graph,
         typename Weight>
re_std::expected<DGraphPaths<Distance>, DGraphError::value>
graph_paths_dijkstra(
    const Graph&              _graph,
    typename Graph::vertex_id _source,
    DGraphDirection::value    _direction,
    Weight                    _weight
)
{
    const re_std::expected<void, DGraphError::value> checked =
        internal::graph_paths_check(_graph,
                                    _source,
                                    _direction);

    // the arguments every search checks
    if (!checked.has_value())
    {
        return re_std::unexpected<DGraphError::value>(checked.error());
    }

    internal::DGraphDijkstra<Distance> search(_graph,
                                              _source);

    // the nearest unsettled vertex, each time, until none is queued
    while (!search.empty())
    {
        const re_std::uint32_t nearest = search.pop();

        // an entry left behind by a shorter path found later
        if (nearest == internal::GRAPH_NIL)
        {
            continue;
        }

        if (!search.scan(_graph,
                         _weight,
                         _direction,
                         _graph.vertex_of_index(nearest)))
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_weight);
        }
    }

    return DGraphPaths<Distance>(search.data());
}

// 3.2.2
/**
 * @brief The lightest paths from a vertex to each vertex it reaches, where
 *        weights may be negative: Bellman-Ford's algorithm.
 *
 * @note A shortest path without a negative cycle has at most one edge fewer
 *       than there are vertices, so that many rounds of relaxing every edge
 *       find them all; the rounds stop early once one changes nothing. A
 *       round after them that still changes a path proves a negative cycle
 *       the source reaches. Searching both ways, an edge of negative weight
 *       is such a cycle by itself.
 *
 * @param[in] _graph      the graph.
 * @param[in] _source     the vertex the paths start at.
 * @param[in] _direction  the way to follow edges.
 * @param[in] _weight     the weight, called as _weight(_graph, edge).
 * @return the paths; else DGraphError::invalid_argument for a direction
 *         DGraphDirection does not name, ::invalid_handle if _source names no
 *         vertex of the graph, ::invalid_weight for a weight that is NaN or
 *         infinite, or ::cycle for a negative cycle the source reaches.
 */
template<typename Distance,
         typename Graph,
         typename Weight>
re_std::expected<DGraphPaths<Distance>, DGraphError::value>
graph_paths_bellman_ford(
    const Graph&              _graph,
    typename Graph::vertex_id _source,
    DGraphDirection::value    _direction,
    Weight                    _weight
)
{
    const re_std::expected<void, DGraphError::value> checked =
        internal::graph_paths_check(_graph,
                                    _source,
                                    _direction);

    // the arguments every search checks
    if (!checked.has_value())
    {
        return re_std::unexpected<DGraphError::value>(checked.error());
    }

    internal::DGraphPathsData<Distance> data(_graph,
                                             _source);
    bool                                changed = true;

    // up to one round fewer than the vertices, while each changes something
    for (std::size_t round = 1u;
         ( (changed) &&
           (round < _graph.vertex_count()) );
         ++round)
    {
        if (!internal::graph_bellman_round(_graph,
                                           _weight,
                                           _direction,
                                           data,
                                           changed))
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_weight);
        }
    }

    // one more round, if the last still changed something, tests for a cycle
    if (changed)
    {
        if (!internal::graph_bellman_round(_graph,
                                           _weight,
                                           _direction,
                                           data,
                                           changed))
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_weight);
        }

        // a path still shortened: a negative cycle the source reaches
        if (changed)
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::cycle);
        }
    }

    return DGraphPaths<Distance>(data);
}

// 3.2.3
/**
 * @brief The lightest paths from a vertex to each vertex it reaches in a
 *        graph without cycles, weights of either sign: one pass in
 *        topological order.
 *
 * @note Taken in topological order, every vertex is final before any edge
 *       leaving it is relaxed, so one pass over the edges suffices.
 *
 * @param[in] _graph      the graph, directed.
 * @param[in] _source     the vertex the paths start at.
 * @param[in] _direction  out, or in for the paths against the edges.
 * @param[in] _weight     the weight, called as _weight(_graph, edge).
 * @return the paths; else DGraphError::invalid_argument for a direction
 *         other than out or in, ::not_directed for an undirected graph,
 *         ::invalid_handle if _source names no vertex of the graph, ::cycle
 *         if the source reaches a cycle, or ::invalid_weight for a weight
 *         that is NaN or infinite.
 */
template<typename Distance,
         typename Graph,
         typename Weight>
re_std::expected<DGraphPaths<Distance>, DGraphError::value>
graph_paths_dag(
    const Graph&              _graph,
    typename Graph::vertex_id _source,
    DGraphDirection::value    _direction,
    Weight                    _weight
)
{
    // a topological order needs a way along the edges
    if ( (_direction != DGraphDirection::out) &&
         (_direction != DGraphDirection::in) )
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_argument);
    }

    // and edges with a direction to follow
    if (!_graph.is_directed())
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::not_directed);
    }

    // the paths start at a live vertex
    if (!_graph.contains(_source))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_handle);
    }

    std::vector<re_std::uint32_t> order;

    // the vertices the source reaches, in an order the edges respect
    if (!internal::graph_dag_order(_graph,
                                   _source,
                                   _direction,
                                   order))
    {
        return re_std::unexpected<DGraphError::value>(DGraphError::cycle);
    }

    internal::DGraphPathsData<Distance> data(_graph,
                                             _source);

    // the finishing order backwards: each vertex before all it leads to
    for (std::size_t left = order.size(); left > 0u; --left)
    {
        if (!internal::graph_relax_from(_graph,
                                        _weight,
                                        _direction,
                                        _graph.vertex_of_index(
                                            order[left - 1u]),
                                        data))
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_weight);
        }
    }

    return DGraphPaths<Distance>(data);
}

NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_GRAPH_PATH_HPP
