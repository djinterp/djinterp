/*******************************************************************************
* djinterp [container]                                        graph_traverse.hpp
*
*   Searches over a DGraph (graph.hpp): breadth-first and depth-first, from
* one vertex or over the whole graph, each telling a visitor what it meets,
* and the reachability questions the searches answer. They are the C graph's
* (c/container/graph/graph_traverse.h), made templates.
*   A search follows edges one way, the other, or both: out along each edge's
* direction, in against it (from a vertex to what points at it, as from a
* dependency to what depends on it), or both, ignoring direction. An
* undirected graph is searched both ways whatever is asked.
*   A depth-first search classifies each edge it meets as graph theory does:
* a tree edge reaches a new vertex, a back edge an ancestor (a cycle), a
* forward edge a descendant already finished, a cross edge anything else. A
* search that ignores direction meets each edge once and finds only tree and
* back edges. A breadth-first search tells tree edges from the rest.
*   Every search allocates what it needs before it calls the visitor, so an
* allocation that throws does so before anything is visited, and a search
* never changes the graph.
*   The searches are written against the graph's interface, not DGraph's
* insides: a type with DGraph's vertex_id and edge_id, its vertex_bound,
* contains, first_vertex and next_vertex, its out-, in- and incident-edge
* walks, opposite and is_directed, is searched as a DGraph is.
*
* HOW TO USE
* ----------
*   Derive a visitor from DGraphVisitor, hiding the calls wanted, and search:
*
*     struct printer : djinterp::DGraphVisitor
*     {
*         template<typename Graph>
*         bool discover(
*             const Graph&               _graph,
*             typename Graph::vertex_id  _vertex,
*             std::size_t                _depth
*         )
*         {
*             ...
*
*             return true;  // false ends the search
*         }
*     };
*
*     printer visitor;
*
*     djinterp::graph_bfs(graph, start, djinterp::DGraphDirection::out,
*                         visitor);
*
* OPTIONS
* -------
*   Each search's direction, and the visitor's calls.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++98.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/graph/graph_traverse.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  KINDS
    -----
    1.  Directions and edge kinds
         1.  DGraphDirection
         2.  DGraphEdgeKind
    2.  Visitors
         1.  DGraphVisitor
2.  INTERNALS
    ---------
    1.  Colours
         1.  GRAPH_WHITE
         2.  GRAPH_GRAY
         3.  GRAPH_BLACK
    2.  Walks
         1.  graph_valid_direction
         2.  graph_both_ways
         3.  graph_first_edge
         4.  graph_next_edge
         5.  graph_reach
    3.  The search
         1.  DGraphFrame
         2.  DGraphSearch
3.  SEARCHES
    --------
    1.  Breadth-first
         1.  graph_bfs
         2.  graph_bfs_all
    2.  Depth-first
         1.  graph_dfs
         2.  graph_dfs_all
4.  REACHABILITY
    ------------
    1.  Questions
         1.  graph_is_reachable
         2.  graph_reachable
*/

#ifndef DJINTERP_CONTAINER_GRAPH_TRAVERSE_HPP
#define DJINTERP_CONTAINER_GRAPH_TRAVERSE_HPP 1

// djinterp
#include "../../djinterp.hpp"  // framework root
#include "./graph.hpp"         // DGraph, the handles, DGraphError
// re_std
#include "../../../../re_std/cpp/expected/expected.hpp"    // re_std::expected
#include "../../../../re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected
// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector


NS_DJINTERP


//==============================================================================
// 1.  KINDS
//==============================================================================

// 1.1    Directions and edge kinds
//------------------------------------------------------------------------------
// 1.1.1
// DGraphDirection
//   struct: the way a search follows edges.
struct DGraphDirection
{
    enum value
    {
        out  = 0,  // along each edge's direction
        in   = 1,  // against it, from a vertex to what points at it
        both = 2   // either way, ignoring direction
    };
};

// 1.1.2
// DGraphEdgeKind
//   struct: what an edge a search meets is to it.
struct DGraphEdgeKind
{
    enum value
    {
        tree     = 0,  // it reached a new vertex
        back     = 1,  // depth-first: it leads to an ancestor, closing a
                       // cycle
        forward  = 2,  // depth-first: it leads to a descendant already
                       // finished
        cross    = 3,  // depth-first: it leads to another branch, finished
        non_tree = 4   // breadth-first: it leads to a vertex reached before
    };
};

// 1.2    Visitors
//------------------------------------------------------------------------------
// 1.2.1
// DGraphVisitor
//   struct: a visitor that goes on at everything: the base a visitor derives
// from, hiding the calls it wants. A call returns `false` to end the search.
struct DGraphVisitor
{
    /**
     * @brief Told of a vertex when the search first reaches it.
     *
     * @param[in] _graph   the graph.
     * @param[in] _vertex  the vertex.
     * @param[in] _depth   its depth in its search tree: 0 for a root.
     * @return `true`, to go on.
     */
    template<typename Graph>
    bool discover(
        const Graph&              _graph,
        typename Graph::vertex_id _vertex,
        std::size_t               _depth
    )
    {
        (void)_graph;
        (void)_vertex;
        (void)_depth;

        return true;
    }

    /**
     * @brief Told of a vertex once every edge it has was met.
     *
     * @param[in] _graph   the graph.
     * @param[in] _vertex  the vertex.
     * @param[in] _depth   its depth in its search tree.
     * @return `true`, to go on.
     */
    template<typename Graph>
    bool finish(
        const Graph&              _graph,
        typename Graph::vertex_id _vertex,
        std::size_t               _depth
    )
    {
        (void)_graph;
        (void)_vertex;
        (void)_depth;

        return true;
    }

    /**
     * @brief Told of an edge when the search meets it.
     *
     * @param[in] _graph  the graph.
     * @param[in] _edge   the edge.
     * @param[in] _from   the vertex it was met from.
     * @param[in] _to     the vertex it leads to.
     * @param[in] _kind   what it is to the search.
     * @return `true`, to go on.
     */
    template<typename Graph>
    bool edge(
        const Graph&              _graph,
        typename Graph::edge_id   _edge,
        typename Graph::vertex_id _from,
        typename Graph::vertex_id _to,
        DGraphEdgeKind::value     _kind
    )
    {
        (void)_graph;
        (void)_edge;
        (void)_from;
        (void)_to;
        (void)_kind;

        return true;
    }
};


//==============================================================================
// 2.  INTERNALS
//==============================================================================
//   What the searches here and in graph_algo.hpp and graph_path.hpp share.
// None of it is part of the interface.

// 2.1    Colours
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.1.1
    // GRAPH_WHITE
    //   constant: a vertex the search has not reached.
    const unsigned char GRAPH_WHITE = 0u;

    // 2.1.2
    // GRAPH_GRAY
    //   constant: a vertex reached and not yet finished.
    const unsigned char GRAPH_GRAY = 1u;

    // 2.1.3
    // GRAPH_BLACK
    //   constant: a vertex finished: every edge it has was met.
    const unsigned char GRAPH_BLACK = 2u;

NS_END  // internal

// 2.2    Walks
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.2.1
    /**
     * @brief Whether a direction is one DGraphDirection names.
     *
     * @param[in] _direction  the direction.
     * @return `true` if it is out, in or both.
     */
    inline
    bool
    graph_valid_direction(
        DGraphDirection::value _direction
    ) D_NOEXCEPT
    {
        return ( (_direction == DGraphDirection::out)  ||
                 (_direction == DGraphDirection::in)   ||
                 (_direction == DGraphDirection::both) );
    }

    // 2.2.2
    /**
     * @brief Whether a search meets each edge from both its ends: in an
     *        undirected graph, or where direction is ignored.
     *
     * @param[in] _graph      the graph.
     * @param[in] _direction  the direction.
     * @return `true` if it does.
     */
    template<typename Graph>
    bool
    graph_both_ways(
        const Graph&           _graph,
        DGraphDirection::value _direction
    )
    {
        return ( (_direction == DGraphDirection::both) ||
                 (!_graph.is_directed()) );
    }

    // 2.2.3
    /**
     * @brief The first edge a direction's walk gives at a vertex.
     *
     * @param[in] _graph      the graph.
     * @param[in] _vertex     the vertex.
     * @param[in] _direction  the direction.
     * @return the edge's handle; the handle that names nothing if the walk
     *         gives none.
     */
    template<typename Graph>
    typename Graph::edge_id
    graph_first_edge(
        const Graph&              _graph,
        typename Graph::vertex_id _vertex,
        DGraphDirection::value    _direction
    )
    {
        // the walk the direction names
        if (_direction == DGraphDirection::in)
        {
            return _graph.first_in_edge(_vertex);
        }

        if (_direction == DGraphDirection::both)
        {
            return _graph.first_incident_edge(_vertex);
        }

        return _graph.first_out_edge(_vertex);
    }

    // 2.2.4
    /**
     * @brief The edge after another in a direction's walk at a vertex.
     *
     * @param[in] _graph      the graph.
     * @param[in] _vertex     the vertex.
     * @param[in] _edge       the current edge.
     * @param[in] _direction  the direction.
     * @return the next edge's handle; the handle that names nothing at the
     *         end.
     */
    template<typename Graph>
    typename Graph::edge_id
    graph_next_edge(
        const Graph&              _graph,
        typename Graph::vertex_id _vertex,
        typename Graph::edge_id   _edge,
        DGraphDirection::value    _direction
    )
    {
        // the walk the direction names
        if (_direction == DGraphDirection::in)
        {
            return _graph.next_in_edge(_vertex,
                                       _edge);
        }

        if (_direction == DGraphDirection::both)
        {
            return _graph.next_incident_edge(_vertex,
                                             _edge);
        }

        return _graph.next_out_edge(_vertex,
                                    _edge);
    }

    // 2.2.5
    /**
     * @brief The vertices a breadth-first search from one vertex reaches, in
     *        the order it reaches them, until it meets a vertex sought.
     *
     * @param[in]  _graph      the graph.
     * @param[in]  _from       the vertex to start at, which lives.
     * @param[in]  _sought     the vertex sought; the handle that names
     *                         nothing to reach everything.
     * @param[in]  _direction  the direction, valid.
     * @param[out] _reached    receives the vertices reached, _from first.
     * @return `true` if the sought vertex was reached.
     */
    template<typename Graph>
    bool
    graph_reach(
        const Graph&                            _graph,
        typename Graph::vertex_id               _from,
        typename Graph::vertex_id               _sought,
        DGraphDirection::value                  _direction,
        std::vector<typename Graph::vertex_id>& _reached
    )
    {
        typedef typename Graph::vertex_id vertex_id;
        typedef typename Graph::edge_id   edge_id;

        std::vector<unsigned char> seen(_graph.vertex_bound(),
                                        GRAPH_WHITE);
        bool                       found = (_from == _sought);
        std::size_t                head  = 0u;

        _reached.clear();
        _reached.reserve(_graph.vertex_bound());
        _reached.push_back(_from);
        seen[_from.index()] = GRAPH_GRAY;

        // each vertex reached, until the sought one is met
        while ( (head < _reached.size()) &&
                (!found) )
        {
            const vertex_id here = _reached[head];

            head += 1u;

            // each edge it has
            for (edge_id current = graph_first_edge(_graph,
                                                    here,
                                                    _direction);
                 !current.is_none();
                 current = graph_next_edge(_graph,
                                           here,
                                           current,
                                           _direction))
            {
                const vertex_id other = _graph.opposite(current,
                                                        here);

                // a vertex reached for the first time is queued
                if (seen[other.index()] == GRAPH_WHITE)
                {
                    seen[other.index()] = GRAPH_GRAY;
                    _reached.push_back(other);
                }

                // the sought vertex met: the search is done
                if (other == _sought)
                {
                    found = true;

                    break;
                }
            }
        }

        return found;
    }

NS_END  // internal

// 2.3    The search
//------------------------------------------------------------------------------
NS_INTERNAL

    // 2.3.1
    // DGraphFrame
    //   struct: one level of a depth-first search's stack: a vertex, the tree
    // edge that reached it, its depth, and its next edge to meet.
    template<typename Graph>
    struct DGraphFrame
    {
        typename Graph::vertex_id m_vertex;
        typename Graph::edge_id   m_arrival;
        std::size_t               m_depth;
        typename Graph::edge_id   m_next;
    };

    // 2.3.2
    // DGraphSearch
    //   class: a search's state: the graph, the visitor, the direction, each
    // vertex's colour, and the queue or stack its kind needs, all allocated
    // when it is made, before anything is visited.
    template<typename Graph,
             typename Visitor>
    class DGraphSearch
    {
    private:
        typedef typename Graph::vertex_id vertex_id;
        typedef typename Graph::edge_id   edge_id;
        typedef DGraphFrame<Graph>        frame_type;

    public:
        /**
         * @brief Readies a search: its colours, all white, and its queue or
         *        stack.
         *
         * @param[in]     _graph      the graph.
         * @param[in,out] _visitor    the visitor.
         * @param[in]     _direction  the direction, valid.
         * @param[in]     _breadth    `true` for a breadth-first search,
         *                            `false` for depth-first.
         */
        DGraphSearch(
            const Graph&           _graph,
            Visitor&               _visitor,
            DGraphDirection::value _direction,
            bool                   _breadth
        )
            : m_graph(&_graph),
              m_visitor(&_visitor),
              m_direction(_direction),
              m_both(graph_both_ways(_graph,
                                     _direction)),
              m_colour(_graph.vertex_bound(),
                       GRAPH_WHITE),
              m_depth(),
              m_order(),
              m_queue(),
              m_frames(),
              m_clock(0u),
              m_stopped(false)
        {
            // breadth-first keeps depths and a queue, depth-first times and a
            // stack, each as long as the vertices made
            if (_breadth)
            {
                m_depth.assign(_graph.vertex_bound(),
                               0u);
                m_queue.reserve(_graph.vertex_bound());
            }
            else
            {
                m_order.assign(_graph.vertex_bound(),
                               0u);
                m_frames.reserve(_graph.vertex_bound());
            }
        }

        /**
         * @brief Whether a visitor's call ended the search.
         *
         * @return `true` if one did.
         */
        D_NODISCARD
        bool stopped() const D_NOEXCEPT
        {
            return m_stopped;
        }

        /**
         * @brief Whether the search has not reached a vertex.
         *
         * @param[in] _vertex  the vertex, which lives.
         * @return `true` if it is white.
         */
        D_NODISCARD
        bool unreached(
            vertex_id _vertex
        ) const D_NOEXCEPT
        {
            return (m_colour[_vertex.index()] == GRAPH_WHITE);
        }

        /**
         * @brief Searches breadth-first from one white vertex, telling the
         *        visitor.
         *
         * @param[in] _root  the vertex.
         */
        void bfs_from(
            vertex_id _root
        )
        {
            std::size_t head = m_queue.size();

            m_colour[_root.index()] = GRAPH_GRAY;
            m_depth[_root.index()]  = 0u;
            m_queue.push_back(_root);

            // the root is discovered before anything else is met
            if (!m_discover(_root,
                            0u))
            {
                return;
            }

            // each vertex in the order it was discovered
            while (head < m_queue.size())
            {
                const vertex_id here = m_queue[head];

                head += 1u;

                // its edges met, it is finished
                if (!m_bfs_scan(here))
                {
                    return;
                }

                m_colour[here.index()] = GRAPH_BLACK;

                if (!m_finish(here,
                              m_depth[here.index()]))
                {
                    return;
                }
            }

            return;
        }

        /**
         * @brief Searches depth-first from one white vertex, telling the
         *        visitor.
         *
         * @param[in] _root  the vertex.
         *
         * The stack holds a frame per vertex on the current path, each with
         * its next edge, moved on before the search descends, so returning to
         * a frame takes up its walk where it left off.
         */
        void dfs_from(
            vertex_id _root
        )
        {
            // the root is discovered before anything else is met
            if (!m_push(_root,
                        edge_id(),
                        0u))
            {
                return;
            }

            // a step at a time, until the root itself is finished
            while (!m_frames.empty())
            {
                if (!m_dfs_step())
                {
                    return;
                }
            }

            return;
        }

    private:
        /**
         * @brief Meets every edge of one vertex, breadth-first: a new vertex
         *        reached by it is queued and discovered.
         *
         * @param[in] _here  the vertex, gray.
         * @return `true` to go on; `false` where a call ended the search.
         *
         * Searching both ways, an edge to a black vertex was met when that
         * vertex was searched, so it is skipped; an edge to a gray one is met
         * now, and skipped from the other end later, when this vertex is
         * black. A self-loop is met once, the walk giving it once.
         */
        bool m_bfs_scan(
            vertex_id _here
        )
        {
            // each edge it has
            for (edge_id current = graph_first_edge(*m_graph,
                                                    _here,
                                                    m_direction);
                 !current.is_none();
                 current = graph_next_edge(*m_graph,
                                           _here,
                                           current,
                                           m_direction))
            {
                const vertex_id     other  = m_graph->opposite(current,
                                                               _here);
                const unsigned char colour = m_colour[other.index()];

                // met from its other end already
                if ( (m_both) &&
                     (colour == GRAPH_BLACK) )
                {
                    continue;
                }

                // a vertex reached before: a non-tree edge
                if (colour != GRAPH_WHITE)
                {
                    if (!m_meet(current,
                                _here,
                                other,
                                DGraphEdgeKind::non_tree))
                    {
                        return false;
                    }

                    continue;
                }

                m_colour[other.index()] = GRAPH_GRAY;
                m_depth[other.index()]  = m_depth[_here.index()] + 1u;
                m_queue.push_back(other);

                // a new vertex: its tree edge, then its discovery
                if ( (!m_meet(current,
                              _here,
                              other,
                              DGraphEdgeKind::tree)) ||
                     (!m_discover(other,
                                  m_depth[other.index()])) )
                {
                    return false;
                }
            }

            return true;
        }

        /**
         * @brief One step of a depth-first search: the top frame finished if
         *        its edges are all met, else its next edge met, and descended
         *        along where it reaches a new vertex.
         *
         * @return `true` to go on; `false` where a call ended the search.
         *
         * Searching both ways, the tree edge to a frame's parent is skipped by
         * handle, not by vertex, so a parallel edge back to the parent is a
         * back edge, the cycle it is; and an edge to a black vertex was met
         * from there, as a back edge, and is skipped.
         */
        bool m_dfs_step()
        {
            frame_type& frame = m_frames.back();

            // a vertex whose edges are all met is finished
            if (frame.m_next.is_none())
            {
                const vertex_id   done  = frame.m_vertex;
                const std::size_t depth = frame.m_depth;

                m_colour[done.index()] = GRAPH_BLACK;
                m_frames.pop_back();

                return m_finish(done,
                                depth);
            }

            const edge_id     current = frame.m_next;
            const vertex_id   here    = frame.m_vertex;
            const edge_id     arrival = frame.m_arrival;
            const std::size_t depth   = frame.m_depth;

            frame.m_next = graph_next_edge(*m_graph,
                                           here,
                                           current,
                                           m_direction);

            // the edge that reached this vertex, met from its parent
            if ( (m_both) &&
                 (current == arrival) )
            {
                return true;
            }

            const vertex_id     other  = m_graph->opposite(current,
                                                           here);
            const unsigned char colour = m_colour[other.index()];

            // a new vertex: its tree edge, then its descent
            if (colour == GRAPH_WHITE)
            {
                return ( (m_meet(current,
                                 here,
                                 other,
                                 DGraphEdgeKind::tree)) &&
                         (m_push(other,
                                 current,
                                 depth + 1u)) );
            }

            // met from its other end already
            if ( (m_both) &&
                 (colour == GRAPH_BLACK) )
            {
                return true;
            }

            // an ancestor, a finished descendant, or another branch
            return m_meet(current,
                          here,
                          other,
                          m_kind_of(colour,
                                    here,
                                    other));
        }

        /**
         * @brief What a non-tree edge met depth-first is: back to a gray
         *        vertex, forward to a black one discovered after the vertex
         *        met from, else across.
         *
         * @param[in] _colour  the colour of the vertex it leads to.
         * @param[in] _from    the vertex it was met from.
         * @param[in] _to      the vertex it leads to.
         * @return the kind.
         */
        DGraphEdgeKind::value m_kind_of(
            unsigned char _colour,
            vertex_id     _from,
            vertex_id     _to
        ) const D_NOEXCEPT
        {
            // an ancestor still on the path
            if (_colour == GRAPH_GRAY)
            {
                return DGraphEdgeKind::back;
            }

            return (m_order[_to.index()] > m_order[_from.index()])
                       ? DGraphEdgeKind::forward
                       : DGraphEdgeKind::cross;
        }

        /**
         * @brief Pushes a newly discovered vertex onto the depth-first stack,
         *        and tells the visitor.
         *
         * @param[in] _vertex   the vertex.
         * @param[in] _arrival  the tree edge that reached it; the handle that
         *                      names nothing for a root.
         * @param[in] _depth    its depth.
         * @return `true` to go on; `false` where the discovery's call ended
         *         the search.
         */
        bool m_push(
            vertex_id   _vertex,
            edge_id     _arrival,
            std::size_t _depth
        )
        {
            const frame_type frame = { _vertex,
                                       _arrival,
                                       _depth,
                                       graph_first_edge(*m_graph,
                                                        _vertex,
                                                        m_direction) };

            m_colour[_vertex.index()] = GRAPH_GRAY;
            m_order[_vertex.index()]  = m_clock;
            m_clock                  += 1u;
            m_frames.push_back(frame);

            return m_discover(_vertex,
                              _depth);
        }

        /**
         * @brief Tells the visitor a vertex is discovered.
         *
         * @param[in] _vertex  the vertex.
         * @param[in] _depth   its depth.
         * @return `true` to go on; `false` where the call ended the search.
         */
        bool m_discover(
            vertex_id   _vertex,
            std::size_t _depth
        )
        {
            m_stopped = !m_visitor->discover(*m_graph,
                                             _vertex,
                                             _depth);

            return !m_stopped;
        }

        /**
         * @brief Tells the visitor a vertex is finished.
         *
         * @param[in] _vertex  the vertex.
         * @param[in] _depth   its depth.
         * @return `true` to go on; `false` where the call ended the search.
         */
        bool m_finish(
            vertex_id   _vertex,
            std::size_t _depth
        )
        {
            m_stopped = !m_visitor->finish(*m_graph,
                                           _vertex,
                                           _depth);

            return !m_stopped;
        }

        /**
         * @brief Tells the visitor an edge is met.
         *
         * @param[in] _edge  the edge.
         * @param[in] _from  the vertex it was met from.
         * @param[in] _to    the vertex it leads to.
         * @param[in] _kind  what it is to the search.
         * @return `true` to go on; `false` where the call ended the search.
         */
        bool m_meet(
            edge_id               _edge,
            vertex_id             _from,
            vertex_id             _to,
            DGraphEdgeKind::value _kind
        )
        {
            m_stopped = !m_visitor->edge(*m_graph,
                                         _edge,
                                         _from,
                                         _to,
                                         _kind);

            return !m_stopped;
        }

        const Graph*               m_graph;
        Visitor*                   m_visitor;
        DGraphDirection::value     m_direction;
        bool                       m_both;
        std::vector<unsigned char> m_colour;
        std::vector<std::size_t>   m_depth;
        std::vector<std::size_t>   m_order;
        std::vector<vertex_id>     m_queue;
        std::vector<frame_type>    m_frames;
        std::size_t                m_clock;
        bool                       m_stopped;
    };

NS_END  // internal


//==============================================================================
// 3.  SEARCHES
//==============================================================================

// 3.1    Breadth-first
//------------------------------------------------------------------------------
// 3.1.1
/**
 * @brief Searches breadth-first from one vertex, telling a visitor each vertex
 *        it discovers and finishes and each edge it meets.
 *
 * @param[in]     _graph      the graph.
 * @param[in]     _source     the vertex to start at.
 * @param[in]     _direction  the way to follow edges.
 * @param[in,out] _visitor    the visitor.
 * @return `true` if the search ran to its end, `false` if a call ended it;
 *         else DGraphError::invalid_argument for a direction DGraphDirection
 *         does not name, or ::invalid_handle if _source names no vertex of
 *         the graph, with nothing visited.
 */
template<typename Graph,
         typename Visitor>
re_std::expected<bool, DGraphError::value>
graph_bfs(
    const Graph&              _graph,
    typename Graph::vertex_id _source,
    DGraphDirection::value    _direction,
    Visitor&                  _visitor
)
{
    // a direction the search knows
    if (!internal::graph_valid_direction(_direction))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_argument);
    }

    // a search starts at a live vertex
    if (!_graph.contains(_source))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_handle);
    }

    internal::DGraphSearch<Graph, Visitor> search(_graph,
                                                  _visitor,
                                                  _direction,
                                                  true);

    search.bfs_from(_source);

    return !search.stopped();
}

// 3.1.2
/**
 * @brief Searches breadth-first from each vertex no earlier search reached,
 *        in the order the vertices were added: the whole graph, each vertex
 *        once.
 *
 * @param[in]     _graph      the graph.
 * @param[in]     _direction  the way to follow edges.
 * @param[in,out] _visitor    the visitor; a root is discovered at depth 0.
 * @return `true` if the searches ran to their end, `false` if a call ended
 *         them; else DGraphError::invalid_argument for a direction
 *         DGraphDirection does not name, with nothing visited.
 */
template<typename Graph,
         typename Visitor>
re_std::expected<bool, DGraphError::value>
graph_bfs_all(
    const Graph&           _graph,
    DGraphDirection::value _direction,
    Visitor&               _visitor
)
{
    typedef typename Graph::vertex_id vertex_id;

    // a direction the search knows
    if (!internal::graph_valid_direction(_direction))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_argument);
    }

    internal::DGraphSearch<Graph, Visitor> search(_graph,
                                                  _visitor,
                                                  _direction,
                                                  true);

    // each vertex not yet reached starts a search of its own
    for (vertex_id root = _graph.first_vertex();
         ( (!root.is_none()) &&
           (!search.stopped()) );
         root = _graph.next_vertex(root))
    {
        if (search.unreached(root))
        {
            search.bfs_from(root);
        }
    }

    return !search.stopped();
}

// 3.2    Depth-first
//------------------------------------------------------------------------------
// 3.2.1
/**
 * @brief Searches depth-first from one vertex, telling a visitor each vertex
 *        it discovers and finishes and each edge it meets, with its kind.
 *
 * @param[in]     _graph      the graph.
 * @param[in]     _source     the vertex to start at.
 * @param[in]     _direction  the way to follow edges.
 * @param[in,out] _visitor    the visitor.
 * @return `true` if the search ran to its end, `false` if a call ended it;
 *         else DGraphError::invalid_argument for a direction DGraphDirection
 *         does not name, or ::invalid_handle if _source names no vertex of
 *         the graph, with nothing visited.
 */
template<typename Graph,
         typename Visitor>
re_std::expected<bool, DGraphError::value>
graph_dfs(
    const Graph&              _graph,
    typename Graph::vertex_id _source,
    DGraphDirection::value    _direction,
    Visitor&                  _visitor
)
{
    // a direction the search knows
    if (!internal::graph_valid_direction(_direction))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_argument);
    }

    // a search starts at a live vertex
    if (!_graph.contains(_source))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_handle);
    }

    internal::DGraphSearch<Graph, Visitor> search(_graph,
                                                  _visitor,
                                                  _direction,
                                                  false);

    search.dfs_from(_source);

    return !search.stopped();
}

// 3.2.2
/**
 * @brief Searches depth-first from each vertex no earlier search reached, in
 *        the order the vertices were added: a forest over the whole graph.
 *
 * @note The discovery order runs on across trees, so an edge into an earlier
 *       tree is a cross edge.
 *
 * @param[in]     _graph      the graph.
 * @param[in]     _direction  the way to follow edges.
 * @param[in,out] _visitor    the visitor; a root is discovered at depth 0.
 * @return `true` if the searches ran to their end, `false` if a call ended
 *         them; else DGraphError::invalid_argument for a direction
 *         DGraphDirection does not name, with nothing visited.
 */
template<typename Graph,
         typename Visitor>
re_std::expected<bool, DGraphError::value>
graph_dfs_all(
    const Graph&           _graph,
    DGraphDirection::value _direction,
    Visitor&               _visitor
)
{
    typedef typename Graph::vertex_id vertex_id;

    // a direction the search knows
    if (!internal::graph_valid_direction(_direction))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_argument);
    }

    internal::DGraphSearch<Graph, Visitor> search(_graph,
                                                  _visitor,
                                                  _direction,
                                                  false);

    // each vertex not yet reached roots a tree of its own
    for (vertex_id root = _graph.first_vertex();
         ( (!root.is_none()) &&
           (!search.stopped()) );
         root = _graph.next_vertex(root))
    {
        if (search.unreached(root))
        {
            search.dfs_from(root);
        }
    }

    return !search.stopped();
}


//==============================================================================
// 4.  REACHABILITY
//==============================================================================

// 4.1    Questions
//------------------------------------------------------------------------------
// 4.1.1
/**
 * @brief Whether one vertex reaches another, following edges a direction's
 *        way.
 *
 * @note A vertex reaches itself.
 *
 * @param[in] _graph      the graph.
 * @param[in] _from       the vertex to start at.
 * @param[in] _to         the vertex sought.
 * @param[in] _direction  the way to follow edges.
 * @return `true` if _from reaches _to; else DGraphError::invalid_argument for
 *         a direction DGraphDirection does not name, or ::invalid_handle if
 *         either names no vertex of the graph.
 */
template<typename Graph>
re_std::expected<bool, DGraphError::value>
graph_is_reachable(
    const Graph&              _graph,
    typename Graph::vertex_id _from,
    typename Graph::vertex_id _to,
    DGraphDirection::value    _direction
)
{
    // a direction the search knows
    if (!internal::graph_valid_direction(_direction))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_argument);
    }

    // both ends must be live vertices
    if ( (!_graph.contains(_from)) ||
         (!_graph.contains(_to)) )
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_handle);
    }

    std::vector<typename Graph::vertex_id> reached;

    return internal::graph_reach(_graph,
                                 _from,
                                 _to,
                                 _direction,
                                 reached);
}

// 4.1.2
/**
 * @brief Every vertex one vertex reaches, following edges a direction's way,
 *        in the order a breadth-first search reaches them.
 *
 * @param[in]  _graph      the graph.
 * @param[in]  _from       the vertex to start at, written first.
 * @param[in]  _direction  the way to follow edges.
 * @param[out] _out        receives each vertex's handle.
 * @return how many were written; else DGraphError::invalid_argument for a
 *         direction DGraphDirection does not name, or ::invalid_handle if
 *         _from names no vertex of the graph, with nothing written.
 */
template<typename Graph,
         typename OutputIterator>
re_std::expected<std::size_t, DGraphError::value>
graph_reachable(
    const Graph&              _graph,
    typename Graph::vertex_id _from,
    DGraphDirection::value    _direction,
    OutputIterator            _out
)
{
    // a direction the search knows
    if (!internal::graph_valid_direction(_direction))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_argument);
    }

    // the search starts at a live vertex
    if (!_graph.contains(_from))
    {
        return re_std::unexpected<DGraphError::value>(
                   DGraphError::invalid_handle);
    }

    std::vector<typename Graph::vertex_id> reached;

    (void)internal::graph_reach(_graph,
                                _from,
                                typename Graph::vertex_id(),
                                _direction,
                                reached);

    // each vertex in the order it was reached
    for (std::size_t at = 0u; at < reached.size(); ++at)
    {
        *_out = reached[at];
        ++_out;
    }

    return reached.size();
}

NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_GRAPH_TRAVERSE_HPP
