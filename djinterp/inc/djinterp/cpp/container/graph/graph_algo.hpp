/*******************************************************************************
* djinterp [container]                                            graph_algo.hpp
*
*   What a DGraph's structure says (graph.hpp): an order of its vertices that
* every edge respects, whether it has a cycle and where, and how it falls into
* components. They are the C graph's (c/container/graph/graph_algo.h), made
* templates over the graph interface graph_traverse.hpp names.
*   A topological order puts each vertex before every vertex its edges lead
* to; a directed graph has one exactly when it has no cycle, and among the
* orders it has, the one given takes the vertices free soonest first, in the
* order they were added, so that the same graph always gives the same order.
*   A cycle in a directed graph follows the edges' directions; in an
* undirected graph it is any closed walk that uses no edge twice, which a
* self-loop and two parallel edges already are.
*   The components of a graph, ignoring direction, are its connected pieces;
* the strong components of a directed graph are its largest sets of vertices
* each of which reaches every other. Either way the answer is a
* DGraphPartition: a component number for each vertex the graph had, and each
* component's members. Strong components are numbered in a topological order
* of the components themselves: every edge between two of them goes from the
* lower number to the higher.
*
* HOW TO USE
* ----------
*     std::vector<graph_type::vertex_id> order;
*
*     if (djinterp::graph_topological_sort(graph,
*                                          std::back_inserter(order))
*             .has_value())
*     {
*         // build in order
*     }
*
*     djinterp::DGraphPartition parts =
*         djinterp::graph_strong_components(graph);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++98.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/graph/graph_algo.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARTITIONS
    ----------
    1.  What a partition is made from
         1.  DGraphPartitionData
    2.  DGraphPartition
         1.  DGraphPartition
2.  INTERNALS
    ---------
    1.  Visitors
         1.  DGraphCycleVisitor
         2.  DGraphComponentVisitor
    2.  Searches
         1.  graph_cycle_search
         2.  DGraphTarjanFrame
         3.  DGraphTarjan
3.  ORDER AND CYCLES
    ----------------
    1.  Order
         1.  graph_topological_sort
    2.  Cycles
         1.  graph_is_acyclic
         2.  graph_find_cycle
4.  COMPONENTS
    ----------
    1.  Partitions
         1.  graph_connected_components
         2.  graph_strong_components
*/

#ifndef DJINTERP_CONTAINER_GRAPH_ALGO_HPP
#define DJINTERP_CONTAINER_GRAPH_ALGO_HPP 1

// djinterp
#include "../../djinterp.hpp"    // framework root
#include "./graph.hpp"           // DGraph, the handles, DGraphError
#include "./graph_traverse.hpp"  // graph_dfs_all, the searches' internals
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
// 1.  PARTITIONS
//==============================================================================

// 1.1    What a partition is made from
//------------------------------------------------------------------------------
NS_INTERNAL

    // 1.1.1
    // DGraphPartitionData
    //   struct: a partition as the algorithms below fill it: for each slot the
    // graph had made, the component of the vertex in it (GRAPH_NIL where
    // none), the vertex's generation, and the vertices' slots in the order
    // they were added.
    struct DGraphPartitionData
    {
        /**
         * @brief Records a graph's vertices, none in a component yet.
         *
         * @param[in] _graph  the graph.
         */
        template<typename Graph>
        explicit
        DGraphPartitionData(
            const Graph& _graph
        )
            : m_component(_graph.vertex_bound(),
                          GRAPH_NIL),
              m_generation(_graph.vertex_bound(),
                           0u),
              m_order()
        {
            m_order.reserve(_graph.vertex_count());

            // each vertex, in the order it was added, with its generation
            for (typename Graph::vertex_id vertex = _graph.first_vertex();
                 !vertex.is_none();
                 vertex = _graph.next_vertex(vertex))
            {
                m_generation[vertex.index()] = vertex.generation();
                m_order.push_back(vertex.index());
            }
        }

        std::vector<re_std::uint32_t> m_component;
        std::vector<re_std::uint32_t> m_generation;
        std::vector<re_std::uint32_t> m_order;
    };

NS_END  // internal

// 1.2    DGraphPartition
//------------------------------------------------------------------------------
// 1.2.1
// DGraphPartition
//   class: how a graph's vertices fall into components: for each vertex the
// graph had when the partition was made, its component's number, 0 up to
// count() - 1. A handle is matched by its generation too, so a vertex added
// later in a reused slot is not taken for the one partitioned.
class DGraphPartition
{
public:
    // size_type
    //   type: counts and component numbers.
    typedef std::size_t size_type;

    // count_result
    //   type: a count or a number, or why there is none.
    typedef re_std::expected<size_type, DGraphError::value> count_result;

    /**
     * @brief Makes the partition of a graph with no vertices.
     */
    DGraphPartition()
        : m_count(0u),
          m_component(),
          m_generation(),
          m_order(),
          m_sizes()
    {}

    /**
     * @brief Makes a partition from what an algorithm filled, taking its
     *        arrays, and counts each component's vertices.
     *
     * @param[in,out] _data   the filled data, every vertex in a component;
     *                        left empty.
     * @param[in]     _count  the components numbered.
     */
    DGraphPartition(
        internal::DGraphPartitionData& _data,
        size_type                      _count
    )
        : m_count(_count),
          m_component(),
          m_generation(),
          m_order(),
          m_sizes(_count,
                  0u)
    {
        m_component.swap(_data.m_component);
        m_generation.swap(_data.m_generation);
        m_order.swap(_data.m_order);

        // each vertex counts toward its component
        for (size_type at = 0u; at < m_order.size(); ++at)
        {
            m_sizes[m_component[m_order[at]]] += 1u;
        }
    }

    /**
     * @brief The components numbered.
     *
     * @return the count.
     */
    D_NODISCARD
    size_type count() const D_NOEXCEPT
    {
        return m_count;
    }

    /**
     * @brief The vertices partitioned: those the graph had.
     *
     * @return the count.
     */
    D_NODISCARD
    size_type vertex_count() const D_NOEXCEPT
    {
        return m_order.size();
    }

    /**
     * @brief Whether a handle names a vertex the graph had when the
     *        partition was made.
     *
     * @param[in] _vertex  the handle.
     * @return `true` if it does.
     */
    D_NODISCARD
    bool contains(
        DGraphVertexId _vertex
    ) const D_NOEXCEPT
    {
        return ( (_vertex.index() < m_component.size())                   &&
                 (!_vertex.is_none())                                     &&
                 (m_generation[_vertex.index()] == _vertex.generation())  &&
                 (m_component[_vertex.index()] != internal::GRAPH_NIL) );
    }

    /**
     * @brief The component a vertex is in.
     *
     * @param[in] _vertex  the vertex.
     * @return its component's number; DGraphError::invalid_handle if
     *         _vertex names no vertex the graph had.
     */
    D_NODISCARD
    count_result component_of(
        DGraphVertexId _vertex
    ) const
    {
        // only a vertex the graph had then has a component
        if (!contains(_vertex))
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_handle);
        }

        return static_cast<size_type>(m_component[_vertex.index()]);
    }

    /**
     * @brief Whether two vertices are in the same component.
     *
     * @param[in] _first   one vertex.
     * @param[in] _second  the other.
     * @return `true` if both are vertices the graph had, in one component.
     */
    D_NODISCARD
    bool together(
        DGraphVertexId _first,
        DGraphVertexId _second
    ) const D_NOEXCEPT
    {
        return ( (contains(_first))   &&
                 (contains(_second))  &&
                 (m_component[_first.index()] ==
                  m_component[_second.index()]) );
    }

    /**
     * @brief The number of vertices in a component.
     *
     * @param[in] _component  the component's number.
     * @return the count; DGraphError::invalid_argument for a number not
     *         below count().
     */
    D_NODISCARD
    count_result size(
        size_type _component
    ) const
    {
        // a component that is there
        if (_component >= m_count)
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_argument);
        }

        return m_sizes[_component];
    }

    /**
     * @brief A component's vertices, in the order they were added to the
     *        graph.
     *
     * @param[in]  _component  the component's number.
     * @param[out] _out        receives each vertex's handle.
     * @return how many were written; DGraphError::invalid_argument for a
     *         number not below count(), with nothing written.
     */
    template<typename OutputIterator>
    count_result members(
        size_type      _component,
        OutputIterator _out
    ) const
    {
        // a component that is there
        if (_component >= m_count)
        {
            return re_std::unexpected<DGraphError::value>(
                       DGraphError::invalid_argument);
        }

        // each vertex of the component, in the order they came
        for (size_type at = 0u; at < m_order.size(); ++at)
        {
            const re_std::uint32_t slot = m_order[at];

            if (static_cast<size_type>(m_component[slot]) == _component)
            {
                *_out = DGraphVertexId(slot,
                                       m_generation[slot]);
                ++_out;
            }
        }

        return m_sizes[_component];
    }

    /**
     * @brief Exchanges two partitions.
     *
     * @param[in,out] _other  the other partition.
     */
    void swap(
        DGraphPartition& _other
    ) D_NOEXCEPT
    {
        std::swap(m_count,
                  _other.m_count);
        m_component.swap(_other.m_component);
        m_generation.swap(_other.m_generation);
        m_order.swap(_other.m_order);
        m_sizes.swap(_other.m_sizes);

        return;
    }

private:
    size_type                     m_count;
    std::vector<re_std::uint32_t> m_component;
    std::vector<re_std::uint32_t> m_generation;
    std::vector<re_std::uint32_t> m_order;
    std::vector<size_type>        m_sizes;
};


//==============================================================================
// 2.  INTERNALS
//==============================================================================
//   The visitors and the search the algorithms below run. None of it is part
// of the interface.

// 2.1    Visitors
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // DGraphCycleVisitor
    //   struct: what a search for a cycle keeps: each vertex's tree edge, and
    // the back edge that closes the first cycle, at which it stops.
    template<typename Graph>
    struct DGraphCycleVisitor : DGraphVisitor
    {
        typedef typename Graph::vertex_id vertex_id;
        typedef typename Graph::edge_id   edge_id;

        /**
         * @brief Readies the search: no tree edge yet, no cycle found.
         *
         * @param[in] _graph  the graph.
         */
        explicit
        DGraphCycleVisitor(
            const Graph& _graph
        )
            : m_parent(_graph.vertex_bound()),
              m_found(false),
              m_back(),
              m_from(),
              m_to()
        {}

        /**
         * @brief Keeps each tree edge, and stops at the first back edge.
         *
         * @param[in] _graph  the graph; unread.
         * @param[in] _edge   the edge met.
         * @param[in] _from   the vertex it was met from.
         * @param[in] _to     the vertex it leads to.
         * @param[in] _kind   what it is to the search.
         * @return `false` at a back edge, to end the search; else `true`.
         */
        bool edge(
            const Graph&          _graph,
            edge_id               _edge,
            vertex_id             _from,
            vertex_id             _to,
            DGraphEdgeKind::value _kind
        )
        {
            (void)_graph;

            // a tree edge is how its vertex was reached
            if (_kind == DGraphEdgeKind::tree)
            {
                m_parent[_to.index()] = _edge;

                return true;
            }

            // a back edge closes a cycle: the search is done
            if (_kind == DGraphEdgeKind::back)
            {
                m_found = true;
                m_back  = _edge;
                m_from  = _from;
                m_to    = _to;

                return false;
            }

            return true;
        }

        std::vector<edge_id> m_parent;
        bool                 m_found;
        edge_id              m_back;
        vertex_id            m_from;
        vertex_id            m_to;
    };

    // 2.1.2
    // DGraphComponentVisitor
    //   struct: a component search's visitor: a vertex at depth 0 starts a new
    // component, and every vertex joins the latest.
    struct DGraphComponentVisitor : DGraphVisitor
    {
        /**
         * @brief Readies the visitor over a partition to fill.
         *
         * @param[in,out] _partition  the partition's data.
         */
        explicit
        DGraphComponentVisitor(
            DGraphPartitionData& _partition
        ) D_NOEXCEPT
            : m_partition(&_partition),
              m_count(0u)
        {}

        /**
         * @brief Puts a discovered vertex in the latest component, or, at a
         *        search's root, in a new one.
         *
         * @param[in] _graph   the graph; unread.
         * @param[in] _vertex  the vertex.
         * @param[in] _depth   its depth.
         * @return `true`, always: every vertex is to be reached.
         */
        template<typename Graph>
        bool discover(
            const Graph&              _graph,
            typename Graph::vertex_id _vertex,
            std::size_t               _depth
        )
        {
            (void)_graph;

            // a new search's root is a new component
            if (_depth == 0u)
            {
                m_count += 1u;
            }

            m_partition->m_component[_vertex.index()] = m_count - 1u;

            return true;
        }

        DGraphPartitionData* m_partition;
        re_std::uint32_t     m_count;
    };

NS_END  // internal

// 2.2    Searches
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    /**
     * @brief Searches a whole graph depth-first, following edges out, for a
     *        cycle.
     *
     * @param[in]     _graph    the graph.
     * @param[in,out] _visitor  receives what the search found.
     */
    template<typename Graph>
    void
    graph_cycle_search(
        const Graph&               _graph,
        DGraphCycleVisitor<Graph>& _visitor
    )
    {
        (void)graph_dfs_all(_graph,
                            DGraphDirection::out,
                            _visitor);

        return;
    }

    // 2.2.2
    // DGraphTarjanFrame
    //   struct: one level of Tarjan's search: a vertex and its next edge.
    template<typename Graph>
    struct DGraphTarjanFrame
    {
        typename Graph::vertex_id m_vertex;
        typename Graph::edge_id   m_next;
    };

    // 2.2.3
    // DGraphTarjan
    //   class: Tarjan's strong-component search over a graph, each component
    // numbered in the order it closes.
    template<typename Graph>
    class DGraphTarjan
    {
    private:
        typedef typename Graph::vertex_id vertex_id;
        typedef typename Graph::edge_id   edge_id;
        typedef DGraphTarjanFrame<Graph>  frame_type;

    public:
        /**
         * @brief Readies the search over a partition to fill: no vertex
         *        indexed yet.
         *
         * @param[in]     _graph      the graph.
         * @param[in,out] _partition  the partition's data, made from the
         *                            graph.
         */
        DGraphTarjan(
            const Graph&         _graph,
            DGraphPartitionData& _partition
        )
            : m_graph(&_graph),
              m_partition(&_partition),
              m_number(_graph.vertex_bound(),
                       GRAPH_NIL),
              m_low(_graph.vertex_bound(),
                    0u),
              m_stack(),
              m_frames(),
              m_clock(0u),
              m_count(0u)
        {
            m_stack.reserve(_graph.vertex_bound());
            m_frames.reserve(_graph.vertex_bound());
        }

        /**
         * @brief The components closed so far.
         *
         * @return the count.
         */
        D_NODISCARD
        re_std::uint32_t count() const D_NOEXCEPT
        {
            return m_count;
        }

        /**
         * @brief Whether the search has not indexed a vertex.
         *
         * @param[in] _slot  the vertex's slot.
         * @return `true` if it has not.
         */
        D_NODISCARD
        bool unindexed(
            re_std::uint32_t _slot
        ) const D_NOEXCEPT
        {
            return (m_number[_slot] == GRAPH_NIL);
        }

        /**
         * @brief Runs the search from one vertex not yet indexed, numbering
         *        each strong component it closes.
         *
         * @param[in] _root  the vertex.
         *
         * A vertex is on Tarjan's stack where its component is GRAPH_NIL and
         * its index is set, so no separate flag is kept. A vertex whose low
         * index is its own index closes a component: it and everything above
         * it on the stack.
         */
        void from(
            vertex_id _root
        )
        {
            m_enter(_root);

            // until the root's level is done
            while (!m_frames.empty())
            {
                frame_type&     frame = m_frames.back();
                const vertex_id here  = frame.m_vertex;

                // an edge still to follow from this level
                if (!frame.m_next.is_none())
                {
                    const vertex_id other = m_graph->opposite(frame.m_next,
                                                              here);

                    frame.m_next = m_graph->next_out_edge(here,
                                                          frame.m_next);

                    // a vertex not yet indexed: a level below
                    if (m_number[other.index()] == GRAPH_NIL)
                    {
                        m_enter(other);

                        continue;
                    }

                    // a vertex still on the stack lowers this one's low index
                    if ( (m_partition->m_component[other.index()] ==
                          GRAPH_NIL) &&
                         (m_number[other.index()] < m_low[here.index()]) )
                    {
                        m_low[here.index()] = m_number[other.index()];
                    }

                    continue;
                }

                m_leave(here);
            }

            return;
        }

    private:
        /**
         * @brief Indexes a vertex, puts it on Tarjan's stack, and opens its
         *        level.
         *
         * @param[in] _vertex  the vertex.
         */
        void m_enter(
            vertex_id _vertex
        )
        {
            const frame_type frame = { _vertex,
                                       m_graph->first_out_edge(_vertex) };

            m_number[_vertex.index()] = m_clock;
            m_low[_vertex.index()]    = m_clock;
            m_clock                  += 1u;
            m_stack.push_back(_vertex.index());
            m_frames.push_back(frame);

            return;
        }

        /**
         * @brief Closes a level: its vertex closes a component if it reaches
         *        nothing lower, and the level above takes its low index.
         *
         * @param[in] _vertex  the level's vertex.
         */
        void m_leave(
            vertex_id _vertex
        )
        {
            const re_std::uint32_t at = _vertex.index();

            // a vertex that reaches nothing lower closes a component
            if (m_low[at] == m_number[at])
            {
                re_std::uint32_t member = GRAPH_NIL;

                do
                {
                    member = m_stack.back();
                    m_stack.pop_back();
                    m_partition->m_component[member] = m_count;
                } while (member != at);

                m_count += 1u;
            }

            m_frames.pop_back();

            // the level above takes this one's low index
            if (!m_frames.empty())
            {
                const re_std::uint32_t above = m_frames.back().m_vertex.index();

                if (m_low[at] < m_low[above])
                {
                    m_low[above] = m_low[at];
                }
            }

            return;
        }

        const Graph*                  m_graph;
        DGraphPartitionData*          m_partition;
        std::vector<re_std::uint32_t> m_number;
        std::vector<re_std::uint32_t> m_low;
        std::vector<re_std::uint32_t> m_stack;
        std::vector<frame_type>       m_frames;
        re_std::uint32_t              m_clock;
        re_std::uint32_t              m_count;
    };

NS_END  // internal


//==============================================================================
// 3.  ORDER AND CYCLES
//==============================================================================

// 3.1    Order
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief An order of a directed graph's vertices in which every edge leads
 *        forward.
 *
 * @note Kahn's algorithm: a vertex is placed once every vertex with an edge
 *       to it is, the vertices free soonest first, in the order they were
 *       added; so the same graph always gives the same order.
 *
 * @param[in]  _graph  the graph.
 * @param[out] _out    receives each vertex's handle, in order.
 * @return how many were written: every vertex; else
 *         DGraphError::not_directed for an undirected graph, or ::cycle if
 *         the graph has one, with nothing written.
 */
template<typename Graph,
         typename OutputIterator>
re_std::expected<std::size_t, DGraphError::value>
graph_topological_sort(
    const Graph&   _graph,
    OutputIterator _out
)
{
    typedef typename Graph::vertex_id vertex_id;
    typedef typename Graph::edge_id   edge_id;

    // only a directed graph's edges order its vertices
    if (!_graph.is_directed())
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::not_directed);
    }

    std::vector<std::size_t> waiting(_graph.vertex_bound(),
                                     0u);
    std::vector<vertex_id>   placed;

    placed.reserve(_graph.vertex_count());

    // each vertex waits on its in-edges; one with none is free at once
    for (vertex_id vertex = _graph.first_vertex();
         !vertex.is_none();
         vertex = _graph.next_vertex(vertex))
    {
        waiting[vertex.index()] = _graph.in_degree(vertex);

        if (waiting[vertex.index()] == 0u)
        {
            placed.push_back(vertex);
        }
    }

    // each vertex placed frees the ones its edges lead to
    for (std::size_t head = 0u; head < placed.size(); ++head)
    {
        const vertex_id here = placed[head];

        for (edge_id current = _graph.first_out_edge(here);
             !current.is_none();
             current = _graph.next_out_edge(here,
                                            current))
        {
            const vertex_id other = _graph.target(current);

            waiting[other.index()] -= 1u;

            // its last in-edge accounted for, the target is free
            if (waiting[other.index()] == 0u)
            {
                placed.push_back(other);
            }
        }
    }

    // fewer placed than there are vertices: the rest wait on each other
    if (placed.size() != _graph.vertex_count())
    {
        return re_std::unexpected<DGraphError::value>(DGraphError::cycle);
    }

    // every vertex placed: the order is the output
    for (std::size_t at = 0u; at < placed.size(); ++at)
    {
        *_out = placed[at];
        ++_out;
    }

    return placed.size();
}

// 3.2    Cycles
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Whether a graph has no cycle: no directed one in a directed graph,
 *        none at all in an undirected one.
 *
 * @note A depth-first search meets a back edge exactly where there is a
 *       cycle; searching an undirected graph, an edge back to an ancestor by
 *       any edge but the tree edge, which a self-loop and a parallel edge are.
 *
 * @param[in] _graph  the graph.
 * @return `true` if it has none.
 */
template<typename Graph>
D_NODISCARD
bool
graph_is_acyclic(
    const Graph& _graph
)
{
    internal::DGraphCycleVisitor<Graph> visitor(_graph);

    internal::graph_cycle_search(_graph,
                                 visitor);

    return !visitor.m_found;
}

// 3.2.2
/**
 * @brief A cycle of a graph, as its edges: each leads from the vertex the one
 *        before it leads to, and the last back to where the first starts.
 *
 * @note The cycle is the first a depth-first search over the whole graph
 *       meets: the tree edges from an ancestor down to a vertex, then the
 *       back edge up to the ancestor. A self-loop is a cycle of one edge.
 *
 * @param[in]  _graph  the graph.
 * @param[out] _out    receives each edge's handle, in order.
 * @return how many were written: 0 if the graph has no cycle.
 */
template<typename Graph,
         typename OutputIterator>
std::size_t
graph_find_cycle(
    const Graph&   _graph,
    OutputIterator _out
)
{
    typedef typename Graph::vertex_id vertex_id;
    typedef typename Graph::edge_id   edge_id;

    internal::DGraphCycleVisitor<Graph> visitor(_graph);

    internal::graph_cycle_search(_graph,
                                 visitor);

    // no back edge, no cycle
    if (!visitor.m_found)
    {
        return 0u;
    }

    std::vector<edge_id> cycle(1u,
                               visitor.m_back);
    vertex_id            here = visitor.m_from;

    // the tree edges from the vertex up to the ancestor, gathered backwards
    while (here != visitor.m_to)
    {
        const edge_id up = visitor.m_parent[here.index()];

        cycle.push_back(up);
        here = _graph.opposite(up,
                               here);
    }

    // from the ancestor down, then the back edge
    for (std::size_t at = cycle.size(); at > 0u; --at)
    {
        *_out = cycle[at - 1u];
        ++_out;
    }

    return cycle.size();
}


//==============================================================================
// 4.  COMPONENTS
//==============================================================================

// 4.1    Partitions
//------------------------------------------------------------------------------
// 4.1.1
/**
 * @brief How a graph's vertices fall into connected components, ignoring
 *        direction.
 *
 * @note Components are numbered in the order of their first vertex added to
 *       the graph.
 *
 * @param[in] _graph  the graph.
 * @return the partition.
 */
template<typename Graph>
DGraphPartition
graph_connected_components(
    const Graph& _graph
)
{
    internal::DGraphPartitionData    data(_graph);
    internal::DGraphComponentVisitor visitor(data);

    (void)graph_bfs_all(_graph,
                        DGraphDirection::both,
                        visitor);

    return DGraphPartition(data,
                           static_cast<std::size_t>(visitor.m_count));
}

// 4.1.2
/**
 * @brief How a graph's vertices fall into strong components: the largest sets
 *        whose every vertex reaches every other along the edges.
 *
 * @note Tarjan's algorithm closes a component only after every component it
 *       reaches, so closing order is a reverse topological order; numbering
 *       the components count - 1 down to 0 in that order makes every edge
 *       between components lead from a lower number to a higher. In an
 *       undirected graph the strong components are the connected ones.
 *
 * @param[in] _graph  the graph.
 * @return the partition.
 */
template<typename Graph>
DGraphPartition
graph_strong_components(
    const Graph& _graph
)
{
    internal::DGraphPartitionData data(_graph);
    internal::DGraphTarjan<Graph> tarjan(_graph,
                                         data);

    // a search from each vertex not yet indexed, in the order they came
    for (std::size_t at = 0u; at < data.m_order.size(); ++at)
    {
        if (tarjan.unindexed(data.m_order[at]))
        {
            tarjan.from(_graph.vertex_of_index(data.m_order[at]));
        }
    }

    // closing order reversed is a topological order
    for (std::size_t at = 0u; at < data.m_order.size(); ++at)
    {
        re_std::uint32_t& component = data.m_component[data.m_order[at]];

        component = (tarjan.count() - 1u) - component;
    }

    return DGraphPartition(data,
                           static_cast<std::size_t>(tarjan.count()));
}

NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_GRAPH_ALGO_HPP
