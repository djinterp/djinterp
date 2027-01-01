/*******************************************************************************
* djinterp [container]                                    graph_parity_tests.cpp
*
*   C's graph against C++'s, on random graphs of every kind. Each has its own
* slots, lists, searches and algorithms, and the two are to give the same
* handles, walks, orders, distances and refusals. A random script is run on a
* dj_graph and a DGraph side by side; after each call the two must hold the
* same, and every few calls every search, algorithm and shortest path is run on
* both.
*   The two suites of the graph's own run one graph of six vertices through
* both. This one is for what that graph doesn't have: slots given out again,
* handles that name nothing any more, parallel edges, loops and refusals.
*   In DTest's C face, built at C++11, C++17 and C++23.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/container/parity/graph_parity_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <cstddef>   // std::size_t
#include <cstdio>    // std::printf
#include <iterator>  // std::back_inserter
#include <random>    // std::mt19937
#include <vector>    // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/c/container/graph/graph.h"  // dj_graph
#include "../../../../../inc/djinterp/c/container/graph/graph_algo.h"  // dj_graph_partition
#include "../../../../../inc/djinterp/c/container/graph/graph_path.h"  // dj_graph_paths
#include "../../../../../inc/djinterp/c/container/graph/graph_traverse.h"  // dj_graph_visitor
#include "../../../../../inc/djinterp/cpp/container/graph/graph.hpp"  // DGraph
#include "../../../../../inc/djinterp/cpp/container/graph/graph_algo.hpp"  // DGraphPartition
#include "../../../../../inc/djinterp/cpp/container/graph/graph_path.hpp"  // DGraphValueWeight
#include "../../../../../inc/djinterp/cpp/container/graph/graph_traverse.hpp"  // DGraphVisitor
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../../inc/re_std/cpp/expected/expected.hpp"  // re_std::expected


NS_DJINTERP
NS_TESTING

namespace
{
    // what a graph was asked and what it said, as numbers, so that two graphs'
    // can be compared one by one
    typedef std::vector<double> record;

    typedef DGraph<int, double> cpp_graph;

    // refused
    //   function: C++'s error as the status C gives for the same.
    int
    refused(
        DGraphError::value _error
    )
    {
        switch (_error)
        {
            case DGraphError::invalid_handle:
                return D_CONTAINER_STATUS_INDEX_RANGE;
            case DGraphError::duplicate:
                return D_CONTAINER_STATUS_DUPLICATE;
            case DGraphError::cycle:
                return D_CONTAINER_STATUS_CYCLE;
            case DGraphError::full:
                return D_CONTAINER_STATUS_FULL;
            case DGraphError::unreached:
                return D_CONTAINER_STATUS_NO;
            default:
                return D_CONTAINER_STATUS_INVALID_ARGUMENT;
        }
    }

    // DHandle
    //   struct: a handle of either graph, vertex or edge, as its two numbers.
    struct DHandle
    {
        unsigned index;
        unsigned generation;
    };

    // put
    //   function: appends a handle's two numbers.
    void
    put(
        record&        _out,
        const DHandle& _handle
    )
    {
        _out.push_back(_handle.index);
        _out.push_back(_handle.generation);

        return;
    }

    // DSide
    //   class: what the scripts do with a graph, C's or C++'s.
    class DSide
    {
    public:
        // ~DSide
        //   method: nothing of its own.
        virtual
        ~DSide()
        {}

        // the changes; each gives a status, C's
        virtual int add_vertex(
            int      _value,
            DHandle& _out
        ) = 0;

        virtual int remove_vertex(
            DHandle _vertex
        ) = 0;

        virtual int add_edge(
            DHandle  _from,
            DHandle  _to,
            double   _weight,
            DHandle& _out
        ) = 0;

        virtual int remove_edge(
            DHandle _edge
        ) = 0;

        virtual int reconnect(
            DHandle _edge,
            DHandle _from,
            DHandle _to
        ) = 0;

        virtual int reverse(
            DHandle _edge
        ) = 0;

        virtual void set_vertex(
            DHandle _vertex,
            int     _value
        ) = 0;

        virtual void set_edge(
            DHandle _edge,
            double  _weight
        ) = 0;

        virtual void clear() = 0;

        virtual void copy() = 0;

        // what the graph holds
        virtual void holds(
            record& _out
        ) const = 0;

        virtual void about(
            DHandle _vertex,
            record& _out
        ) const = 0;

        virtual void about_edge(
            DHandle _edge,
            DHandle _vertex,
            record& _out
        ) const = 0;

        virtual void between(
            DHandle _from,
            DHandle _to,
            record& _out
        ) const = 0;

        // what is worked out from it; a search is stopped after so many calls
        virtual void search(
            DHandle _from,
            int     _direction,
            bool    _breadth,
            bool    _all,
            int     _stop,
            record& _out
        ) const = 0;

        virtual void reach(
            DHandle _from,
            DHandle _to,
            int     _direction,
            record& _out
        ) const = 0;

        virtual void order(
            record& _out
        ) const = 0;

        virtual void components(
            bool    _strong,
            record& _out
        ) const = 0;

        virtual void paths(
            DHandle _from,
            int     _direction,
            int     _method,
            record& _out
        ) const = 0;
    };

    // ---- C

    // c_vertex
    //   function: a handle as the C face's vertex id.
    dj_graph_vertex_id
    c_vertex(
        DHandle _handle
    )
    {
        dj_graph_vertex_id out;

        out.index      = _handle.index;
        out.generation = _handle.generation;

        return out;
    }

    // c_edge
    //   function: a handle as the C face's edge id.
    dj_graph_edge_id
    c_edge(
        DHandle _handle
    )
    {
        dj_graph_edge_id out;

        out.index      = _handle.index;
        out.generation = _handle.generation;

        return out;
    }

    // from_c
    //   function: an id of the C face's as a handle.
    template<typename Id>
    DHandle
    from_c(
        Id _id
    )
    {
        DHandle out;

        out.index      = _id.index;
        out.generation = _id.generation;

        return out;
    }

    // DLog
    //   struct: a search's calls, and after how many it is to stop.
    struct DLog
    {
        record* out;
        int     left;

        // more
        //   method: whether the search goes on: one step fewer is left.
        bool more()
        {
            return (--left != 0);
        }
    };

    extern "C"
    bool
    parity_c_discover(
        const struct dj_graph*    _graph,
        struct dj_graph_vertex_id _vertex,
        size_t                    _depth,
        void*                     _context
    )
    {
        DLog* const log = static_cast<DLog*>(_context);

        (void)_graph;
        log->out->push_back(1);
        put(*log->out,
            from_c(_vertex));
        log->out->push_back(static_cast<double>(_depth));

        return log->more();
    }

    extern "C"
    bool
    parity_c_finish(
        const struct dj_graph*    _graph,
        struct dj_graph_vertex_id _vertex,
        size_t                    _depth,
        void*                     _context
    )
    {
        DLog* const log = static_cast<DLog*>(_context);

        (void)_graph;
        log->out->push_back(2);
        put(*log->out,
            from_c(_vertex));
        log->out->push_back(static_cast<double>(_depth));

        return log->more();
    }

    extern "C"
    bool
    parity_c_edge(
        const struct dj_graph*    _graph,
        struct dj_graph_edge_id   _edge,
        struct dj_graph_vertex_id _from,
        struct dj_graph_vertex_id _to,
        enum dj_graph_edge_kind   _kind,
        void*                     _context
    )
    {
        DLog* const log = static_cast<DLog*>(_context);

        (void)_graph;
        log->out->push_back(3);
        put(*log->out,
            from_c(_edge));
        put(*log->out,
            from_c(_from));
        put(*log->out,
            from_c(_to));
        log->out->push_back(static_cast<int>(_kind));

        return log->more();
    }

    // DCSide
    //   class: C's graph.
    class DCSide : public DSide
    {
    public:
        // DCSide
        //   method: a graph of the C face with the flags given.
        explicit
        DCSide(
            unsigned _flags
        )
        {
            struct dj_graph_options options;

            d_graph_options_init(&options);
            options.flags       = _flags;
            options.vertex_size = sizeof(int);
            options.edge_size   = sizeof(double);
            m_graph             = D_NULLPTR;
            d_graph_new(&options,
                        &m_graph);
        }

        // ~DCSide
        //   method: gives the graph back.
        ~DCSide()
        {
            d_graph_free(m_graph);
        }

        // add_vertex
        //   method: adds a vertex; its handle, and the status.
        int add_vertex(
            int      _value,
            DHandle& _out
        ) override
        {
            struct dj_graph_vertex_id id;
            const int status = d_container_code(d_graph_add_vertex(m_graph,
                                                                   &_value,
                                                                   &id));

            _out = from_c(id);

            return status;
        }

        // remove_vertex
        //   method: removes a vertex with its edges; the status.
        int remove_vertex(
            DHandle _vertex
        ) override
        {
            return d_container_code(d_graph_remove_vertex(m_graph,
                                                          c_vertex(_vertex)));
        }

        // add_edge
        //   method: adds an edge; its handle, and the status.
        int add_edge(
            DHandle  _from,
            DHandle  _to,
            double   _weight,
            DHandle& _out
        ) override
        {
            struct dj_graph_edge_id id;
            const int status =
                d_container_code(d_graph_add_edge(m_graph,
                                                  c_vertex(_from),
                                                  c_vertex(_to),
                                                  &_weight,
                                                  &id));

            _out = from_c(id);

            return status;
        }

        // remove_edge
        //   method: removes an edge; the status.
        int remove_edge(
            DHandle _edge
        ) override
        {
            return d_container_code(d_graph_remove_edge(m_graph,
                                                        c_edge(_edge)));
        }

        // reconnect
        //   method: moves an edge's ends; the status.
        int reconnect(
            DHandle _edge,
            DHandle _from,
            DHandle _to
        ) override
        {
            return d_container_code(d_graph_reconnect_edge(m_graph,
                                                           c_edge(_edge),
                                                           c_vertex(_from),
                                                           c_vertex(_to)));
        }

        // reverse
        //   method: turns an edge round; the status.
        int reverse(
            DHandle _edge
        ) override
        {
            return d_container_code(d_graph_reverse_edge(m_graph,
                                                         c_edge(_edge)));
        }

        // set_vertex
        //   method: writes a vertex's payload, where the vertex is there.
        void set_vertex(
            DHandle _vertex,
            int     _value
        ) override
        {
            d_graph_vertex_set(m_graph,
                               c_vertex(_vertex),
                               &_value);

            return;
        }

        // set_edge
        //   method: writes an edge's payload, where the edge is there.
        void set_edge(
            DHandle _edge,
            double  _weight
        ) override
        {
            d_graph_edge_set(m_graph,
                             c_edge(_edge),
                             &_weight);

            return;
        }

        // clear
        //   method: empties the graph.
        void clear() override
        {
            d_graph_clear(m_graph);

            return;
        }

        // copy
        //   method: puts a copy of the graph in its place.
        void copy() override
        {
            struct dj_graph* other = D_NULLPTR;

            if (d_container_code(
                    d_graph_new_copy(m_graph,
                                     &other)) == D_CONTAINER_STATUS_OK)
            {
                d_graph_free(m_graph);
                m_graph = other;
            }

            return;
        }

        // holds
        //   method: records every vertex and edge, in the order they are
        // walked.
        void holds(
            record& _out
        ) const override
        {
            struct dj_graph_vertex_id vertex;
            struct dj_graph_edge_id   edge;
            int                       value  = 0;
            double                    weight = 0.0;

            _out.push_back(static_cast<double>(d_graph_vertex_count(m_graph)));
            _out.push_back(static_cast<double>(d_graph_edge_count(m_graph)));
            _out.push_back(static_cast<double>(d_graph_vertex_bound(m_graph)));
            _out.push_back(static_cast<double>(d_graph_edge_bound(m_graph)));
            _out.push_back(d_container_code(
                d_graph_is_empty(m_graph)) == D_CONTAINER_STATUS_OK);

            for (int status = d_container_code(d_graph_vertex_first(m_graph,
                                                                    &vertex));
                 status == D_CONTAINER_STATUS_OK;
                 status = d_container_code(d_graph_vertex_next(m_graph,
                                                               vertex,
                                                               &vertex)))
            {
                d_graph_vertex_get(m_graph,
                                   vertex,
                                   &value);
                put(_out,
                    from_c(vertex));
                _out.push_back(value);
            }

            for (int status = d_container_code(d_graph_vertex_last(m_graph,
                                                                   &vertex));
                 status == D_CONTAINER_STATUS_OK;
                 status = d_container_code(d_graph_vertex_prev(m_graph,
                                                               vertex,
                                                               &vertex)))
            {
                put(_out,
                    from_c(vertex));
            }

            for (int status = d_container_code(d_graph_edge_first(m_graph,
                                                                  &edge));
                 status == D_CONTAINER_STATUS_OK;
                 status = d_container_code(d_graph_edge_next(m_graph,
                                                             edge,
                                                             &edge)))
            {
                struct dj_graph_vertex_id from;
                struct dj_graph_vertex_id to;

                d_graph_edge_get(m_graph,
                                 edge,
                                 &weight);
                d_graph_edge_endpoints(m_graph,
                                       edge,
                                       &from,
                                       &to);
                put(_out,
                    from_c(edge));
                put(_out,
                    from_c(from));
                put(_out,
                    from_c(to));
                _out.push_back(weight);
            }

            for (int status = d_container_code(d_graph_edge_last(m_graph,
                                                                 &edge));
                 status == D_CONTAINER_STATUS_OK;
                 status = d_container_code(d_graph_edge_prev(m_graph,
                                                             edge,
                                                             &edge)))
            {
                put(_out,
                    from_c(edge));
            }

            return;
        }

        // about
        //   method: records what the graph says of a vertex.
        void about(
            DHandle _vertex,
            record& _out
        ) const override
        {
            const struct dj_graph_vertex_id vertex = c_vertex(_vertex);
            struct dj_graph_edge_id         edge;
            size_t                          degree = 0u;

            _out.push_back(d_container_code(d_graph_contains_vertex(m_graph,
                                                                    vertex)) ==
                           D_CONTAINER_STATUS_OK);
            d_graph_out_degree(m_graph,
                               vertex,
                               &degree);
            _out.push_back(static_cast<double>(degree));
            d_graph_in_degree(m_graph,
                              vertex,
                              &degree);
            _out.push_back(static_cast<double>(degree));
            d_graph_degree(m_graph,
                           vertex,
                           &degree);
            _out.push_back(static_cast<double>(degree));

            for (int status = d_container_code(d_graph_out_first(m_graph,
                                                                 vertex,
                                                                 &edge));
                 status == D_CONTAINER_STATUS_OK;
                 status = d_container_code(d_graph_out_next(m_graph,
                                                            vertex,
                                                            edge,
                                                            &edge)))
            {
                put(_out,
                    from_c(edge));
            }

            _out.push_back(-1);

            for (int status = d_container_code(d_graph_in_first(m_graph,
                                                                vertex,
                                                                &edge));
                 status == D_CONTAINER_STATUS_OK;
                 status = d_container_code(d_graph_in_next(m_graph,
                                                           vertex,
                                                           edge,
                                                           &edge)))
            {
                put(_out,
                    from_c(edge));
            }

            return;
        }

        // about_edge
        //   method: records what the graph says of an edge and of its other
        // end.
        void about_edge(
            DHandle _edge,
            DHandle _vertex,
            record& _out
        ) const override
        {
            struct dj_graph_vertex_id other;

            _out.push_back(
                d_container_code(d_graph_contains_edge(m_graph,
                                                       c_edge(_edge))) ==
                D_CONTAINER_STATUS_OK);
            d_graph_edge_opposite(m_graph,
                                  c_edge(_edge),
                                  c_vertex(_vertex),
                                  &other);
            _out.push_back(d_graph_vertex_is_none(other));

            if (!d_graph_vertex_is_none(other))
            {
                put(_out,
                    from_c(other));
            }

            return;
        }

        // between
        //   method: records the edges from one vertex to another.
        void between(
            DHandle _from,
            DHandle _to,
            record& _out
        ) const override
        {
            struct dj_graph_edge_id edge;
            size_t                  count = 0u;

            _out.push_back(d_container_code(d_graph_has_edge(m_graph,
                                                             c_vertex(_from),
                                                             c_vertex(_to))) ==
                           D_CONTAINER_STATUS_OK);
            d_graph_count_edges(m_graph,
                                c_vertex(_from),
                                c_vertex(_to),
                                &count);
            _out.push_back(static_cast<double>(count));

            if (d_container_code(
                    d_graph_find_edge(m_graph,
                                      c_vertex(_from),
                                      c_vertex(_to),
                                      &edge)) == D_CONTAINER_STATUS_OK)
            {
                put(_out,
                    from_c(edge));
            }

            return;
        }

        // search
        //   method: records a search's visits, in their order.
        void search(
            DHandle _from,
            int     _direction,
            bool    _breadth,
            bool    _all,
            int     _stop,
            record& _out
        ) const override
        {
            DLog                    log       = { &_out, _stop };
            struct dj_graph_visitor visitor   = { &parity_c_discover,
                                                  &parity_c_finish,
                                                  &parity_c_edge,
                                                  &log };
            const enum dj_graph_direction way =
                static_cast<enum dj_graph_direction>(_direction);
            int status;

            if (_all)
            {
                status =
                    (_breadth) ? d_container_code(d_graph_bfs_all(m_graph,
                                                                  way,
                                                                  &visitor))
                               : d_container_code(d_graph_dfs_all(m_graph,
                                                                  way,
                                                                  &visitor));
            }
            else
            {
                status = (_breadth)
                             ? d_container_code(d_graph_bfs(m_graph,
                                                            c_vertex(_from),
                                                            way,
                                                            &visitor))
                             : d_container_code(d_graph_dfs(m_graph,
                                                            c_vertex(_from),
                                                            way,
                                                            &visitor));
            }

            _out.push_back(status);

            return;
        }

        // reach
        //   method: records whether one vertex is reached from another, and
        // how.
        void reach(
            DHandle _from,
            DHandle _to,
            int     _direction,
            record& _out
        ) const override
        {
            const enum dj_graph_direction way =
                static_cast<enum dj_graph_direction>(_direction);
            std::vector<struct dj_graph_vertex_id>
                   reached(d_graph_vertex_count(m_graph) + 1u);
            size_t count = 0u;

            _out.push_back(
                d_container_code(d_graph_is_reachable(m_graph,
                                                      c_vertex(_from),
                                                      c_vertex(_to),
                                                      way)));
            _out.push_back(d_container_code(d_graph_reachable(m_graph,
                                                              c_vertex(_from),
                                                              way,
                                                              &reached[0],
                                                              reached.size(),
                                                              &count)));
            put_all(reached,
                    count,
                    _out);

            return;
        }

        // order
        //   method: records a topological order, or the cycle that forbids one.
        void order(
            record& _out
        ) const override
        {
            std::vector<struct dj_graph_vertex_id>
                order(d_graph_vertex_count(m_graph) + 1u);
            std::vector<struct dj_graph_edge_id>
                   cycle(d_graph_vertex_count(m_graph) + 1u);
            size_t count = 0u;

            _out.push_back(
                d_container_code(d_graph_topological_sort(m_graph,
                                                          &order[0],
                                                          order.size(),
                                                          &count)));
            put_all(order,
                    count,
                    _out);
            _out.push_back(d_container_code(d_graph_is_acyclic(m_graph)) ==
                           D_CONTAINER_STATUS_OK);
            d_graph_find_cycle(m_graph,
                               &cycle[0],
                               cycle.size(),
                               &count);
            put_all(cycle,
                    count,
                    _out);

            return;
        }

        // components
        //   method: records the parts the graph falls into.
        void components(
            bool    _strong,
            record& _out
        ) const override
        {
            struct dj_graph_partition* partition = D_NULLPTR;
            struct dj_graph_vertex_id  vertex;
            std::vector<struct dj_graph_vertex_id>
                   members(d_graph_vertex_count(m_graph) + 1u);
            size_t count = 0u;
            size_t size  = 0u;

            if (_strong)
            {
                d_graph_strong_components(m_graph,
                                          &partition);
            }
            else
            {
                d_graph_connected_components(m_graph,
                                             &partition);
            }

            _out.push_back(
                static_cast<double>(d_graph_partition_count(partition)));

            for (int status = d_container_code(d_graph_vertex_first(m_graph,
                                                                    &vertex));
                 status == D_CONTAINER_STATUS_OK;
                 status = d_container_code(d_graph_vertex_next(m_graph,
                                                               vertex,
                                                               &vertex)))
            {
                d_graph_partition_of(partition,
                                     vertex,
                                     &count);
                _out.push_back(static_cast<double>(count));
            }

            for (size_t i = 0; i < d_graph_partition_count(partition); ++i)
            {
                d_graph_partition_size(partition,
                                       i,
                                       &size);
                d_graph_partition_members(partition,
                                          i,
                                          &members[0],
                                          members.size(),
                                          &count);
                _out.push_back(static_cast<double>(size));
                put_all(members,
                        count,
                        _out);
            }

            d_graph_partition_free(partition);

            return;
        }

        // paths
        //   method: records the shortest paths from a vertex, by the method
        // given.
        void paths(
            DHandle _from,
            int     _direction,
            int     _method,
            record& _out
        ) const override
        {
            const enum dj_graph_direction way =
                static_cast<enum dj_graph_direction>(_direction);
            struct dj_graph_paths*    paths = D_NULLPTR;
            struct dj_graph_vertex_id vertex;
            std::vector<struct dj_graph_vertex_id>
                vertices(d_graph_vertex_count(m_graph) + 1u);
            std::vector<struct dj_graph_edge_id>
                   edges(d_graph_vertex_count(m_graph) + 1u);
            size_t count = 0u;
            int    status;

            switch (_method)
            {
                case 0:
                    status = d_container_code(d_graph_paths_bfs(m_graph,
                                                                c_vertex(_from),
                                                                way,
                                                                &paths));
                    break;
                case 1:
                    status = d_container_code(
                                 d_graph_paths_dijkstra(m_graph,
                                                        c_vertex(_from),
                                                        way,
                                                        &d_graph_weight_double,
                                                        D_NULLPTR,
                                                        &paths));
                    break;
                case 2:
                    status = d_container_code(
                        d_graph_paths_bellman_ford(m_graph,
                                                   c_vertex(_from),
                                                   way,
                                                   &d_graph_weight_double,
                                                   D_NULLPTR,
                                                   &paths));
                    break;
                default:
                    status = d_container_code(
                                 d_graph_paths_dag(m_graph,
                                                   c_vertex(_from),
                                                   way,
                                                   &d_graph_weight_double,
                                                   D_NULLPTR,
                                                   &paths));
                    break;
            }

            _out.push_back(status);

            if (status != D_CONTAINER_STATUS_OK)
            {
                return;
            }

            for (status = d_container_code(d_graph_vertex_first(m_graph,
                                                                &vertex));
                 status == D_CONTAINER_STATUS_OK;
                 status = d_container_code(d_graph_vertex_next(m_graph,
                                                               vertex,
                                                               &vertex)))
            {
                double distance = 0.0;
                size_t hops     = 0u;

                if (d_container_code(d_graph_paths_reached(paths,
                                                           vertex)) !=
                    D_CONTAINER_STATUS_OK)
                {
                    _out.push_back(-1);

                    continue;
                }

                d_graph_paths_distance(paths,
                                       vertex,
                                       &distance);
                d_graph_paths_hops(paths,
                                   vertex,
                                   &hops);
                _out.push_back(distance);
                _out.push_back(static_cast<double>(hops));
                d_graph_paths_path(paths,
                                   vertex,
                                   &edges[0],
                                   edges.size(),
                                   &count);
                put_all(edges,
                        count,
                        _out);
                d_graph_paths_vertices(paths,
                                       vertex,
                                       &vertices[0],
                                       vertices.size(),
                                       &count);
                put_all(vertices,
                        count,
                        _out);
            }

            d_graph_paths_free(paths);

            return;
        }

    private:
        DCSide(
            const DCSide& _other
        );

        DCSide& operator=(
            const DCSide& _other
        );

        // put_all
        //   method: appends how many ids there are, and each one.
        template<typename Id>
        static void put_all(
            const std::vector<Id>& _ids,
            size_t                 _count,
            record&                _out
        )
        {
            _out.push_back(static_cast<double>(_count));

            for (size_t i = 0; i < _count; ++i)
            {
                put(_out,
                    from_c(_ids[i]));
            }

            return;
        }

        struct dj_graph* m_graph;
    };

    // ---- C++

    // cpp_vertex
    //   function: a handle as the C++ face's vertex id.
    DGraphVertexId
    cpp_vertex(
        DHandle _handle
    )
    {
        return DGraphVertexId(_handle.index,
                              _handle.generation);
    }

    // cpp_edge
    //   function: a handle as the C++ face's edge id.
    DGraphEdgeId
    cpp_edge(
        DHandle _handle
    )
    {
        return DGraphEdgeId(_handle.index,
                            _handle.generation);
    }

    // from_cpp
    //   function: an id of the C++ face's as a handle.
    template<typename Tag>
    DHandle
    from_cpp(
        DGraphHandle<Tag> _id
    )
    {
        DHandle out;

        out.index      = _id.index();
        out.generation = _id.generation();

        return out;
    }

    // DCppVisitor
    //   struct: a search's calls, put on record as C's are.
    struct DCppVisitor : DGraphVisitor
    {
        DLog log;

        // discover
        //   method: records the vertex as it is discovered.
        bool discover(
            const cpp_graph& _graph,
            DGraphVertexId   _vertex,
            std::size_t      _depth
        )
        {
            (void)_graph;
            log.out->push_back(1);
            put(*log.out,
                from_cpp(_vertex));
            log.out->push_back(static_cast<double>(_depth));

            return log.more();
        }

        // finish
        //   method: records the vertex as it is finished.
        bool finish(
            const cpp_graph& _graph,
            DGraphVertexId   _vertex,
            std::size_t      _depth
        )
        {
            (void)_graph;
            log.out->push_back(2);
            put(*log.out,
                from_cpp(_vertex));
            log.out->push_back(static_cast<double>(_depth));

            return log.more();
        }

        // edge
        //   method: records the edge, its ends and its kind.
        bool edge(
            const cpp_graph&      _graph,
            DGraphEdgeId          _edge,
            DGraphVertexId        _from,
            DGraphVertexId        _to,
            DGraphEdgeKind::value _kind
        )
        {
            (void)_graph;
            log.out->push_back(3);
            put(*log.out,
                from_cpp(_edge));
            put(*log.out,
                from_cpp(_from));
            put(*log.out,
                from_cpp(_to));
            log.out->push_back(static_cast<int>(_kind));

            return log.more();
        }
    };

    // DCppSide
    //   class: C++'s graph.
    class DCppSide : public DSide
    {
    public:
        // DCppSide
        //   method: a graph of the C++ face with the flags given.
        explicit
        DCppSide(
            unsigned _flags
        )
            : m_graph(_flags)
        {}

        // add_vertex
        //   method: adds a vertex; its handle, and the status.
        int add_vertex(
            int      _value,
            DHandle& _out
        ) override
        {
            return given(m_graph.add_vertex(_value),
                         _out);
        }

        // remove_vertex
        //   method: removes a vertex with its edges; the status.
        int remove_vertex(
            DHandle _vertex
        ) override
        {
            return m_graph.remove_vertex(cpp_vertex(_vertex))
                       ? D_CONTAINER_STATUS_OK
                       : D_CONTAINER_STATUS_NO;
        }

        // add_edge
        //   method: adds an edge; its handle, and the status.
        int add_edge(
            DHandle  _from,
            DHandle  _to,
            double   _weight,
            DHandle& _out
        ) override
        {
            return given(m_graph.add_edge(cpp_vertex(_from),
                                          cpp_vertex(_to),
                                          _weight),
                         _out);
        }

        // remove_edge
        //   method: removes an edge; the status.
        int remove_edge(
            DHandle _edge
        ) override
        {
            return m_graph.remove_edge(cpp_edge(_edge))
                       ? D_CONTAINER_STATUS_OK
                       : D_CONTAINER_STATUS_NO;
        }

        // reconnect
        //   method: moves an edge's ends; the status.
        int reconnect(
            DHandle _edge,
            DHandle _from,
            DHandle _to
        ) override
        {
            return done(m_graph.reconnect_edge(cpp_edge(_edge),
                                               cpp_vertex(_from),
                                               cpp_vertex(_to)));
        }

        // reverse
        //   method: turns an edge round; the status.
        int reverse(
            DHandle _edge
        ) override
        {
            return done(m_graph.reverse_edge(cpp_edge(_edge)));
        }

        // set_vertex
        //   method: writes a vertex's payload, where the vertex is there.
        void set_vertex(
            DHandle _vertex,
            int     _value
        ) override
        {
            int* const at = m_graph.vertex_data(cpp_vertex(_vertex));

            if (at)
            {
                *at = _value;
            }

            return;
        }

        // set_edge
        //   method: writes an edge's payload, where the edge is there.
        void set_edge(
            DHandle _edge,
            double  _weight
        ) override
        {
            double* const at = m_graph.edge_data(cpp_edge(_edge));

            if (at)
            {
                *at = _weight;
            }

            return;
        }

        // clear
        //   method: empties the graph.
        void clear() override
        {
            m_graph.clear();

            return;
        }

        // copy
        //   method: puts a copy of the graph in its place.
        void copy() override
        {
            cpp_graph other(m_graph);

            m_graph.swap(other);

            return;
        }

        // holds
        //   method: records every vertex and edge, in the order they are
        // walked.
        void holds(
            record& _out
        ) const override
        {
            _out.push_back(static_cast<double>(m_graph.vertex_count()));
            _out.push_back(static_cast<double>(m_graph.edge_count()));
            _out.push_back(static_cast<double>(m_graph.vertex_bound()));
            _out.push_back(static_cast<double>(m_graph.edge_bound()));
            _out.push_back(m_graph.empty());

            for (DGraphVertexId vertex = m_graph.first_vertex();
                 !vertex.is_none();
                 vertex = m_graph.next_vertex(vertex))
            {
                put(_out,
                    from_cpp(vertex));
                _out.push_back(m_graph.vertex(vertex));
            }

            for (DGraphVertexId vertex = m_graph.last_vertex();
                 !vertex.is_none();
                 vertex = m_graph.prev_vertex(vertex))
            {
                put(_out,
                    from_cpp(vertex));
            }

            for (DGraphEdgeId edge = m_graph.first_edge();
                 !edge.is_none();
                 edge = m_graph.next_edge(edge))
            {
                put(_out,
                    from_cpp(edge));
                put(_out,
                    from_cpp(m_graph.source(edge)));
                put(_out,
                    from_cpp(m_graph.target(edge)));
                _out.push_back(m_graph.edge(edge));
            }

            for (DGraphEdgeId edge = m_graph.last_edge();
                 !edge.is_none();
                 edge = m_graph.prev_edge(edge))
            {
                put(_out,
                    from_cpp(edge));
            }

            return;
        }

        // about
        //   method: records what the graph says of a vertex.
        void about(
            DHandle _vertex,
            record& _out
        ) const override
        {
            const DGraphVertexId vertex = cpp_vertex(_vertex);

            _out.push_back(m_graph.contains(vertex));
            _out.push_back(static_cast<double>(m_graph.out_degree(vertex)));
            _out.push_back(static_cast<double>(m_graph.in_degree(vertex)));
            _out.push_back(static_cast<double>(m_graph.degree(vertex)));

            for (DGraphEdgeId edge = m_graph.first_out_edge(vertex);
                 !edge.is_none();
                 edge = m_graph.next_out_edge(vertex,
                                              edge))
            {
                put(_out,
                    from_cpp(edge));
            }

            _out.push_back(-1);

            for (DGraphEdgeId edge = m_graph.first_in_edge(vertex);
                 !edge.is_none();
                 edge = m_graph.next_in_edge(vertex,
                                             edge))
            {
                put(_out,
                    from_cpp(edge));
            }

            return;
        }

        // about_edge
        //   method: records what the graph says of an edge and of its other
        // end.
        void about_edge(
            DHandle _edge,
            DHandle _vertex,
            record& _out
        ) const override
        {
            const DGraphVertexId other = m_graph.opposite(cpp_edge(_edge),
                                                          cpp_vertex(_vertex));

            _out.push_back(m_graph.contains(cpp_edge(_edge)));
            _out.push_back(other.is_none());

            if (!other.is_none())
            {
                put(_out,
                    from_cpp(other));
            }

            return;
        }

        // between
        //   method: records the edges from one vertex to another.
        void between(
            DHandle _from,
            DHandle _to,
            record& _out
        ) const override
        {
            const DGraphVertexId from = cpp_vertex(_from);
            const DGraphVertexId to   = cpp_vertex(_to);
            const DGraphEdgeId   edge = m_graph.find_edge(from,
                                                          to);

            _out.push_back(m_graph.has_edge(from,
                                            to));
            _out.push_back(static_cast<double>(m_graph.count_edges(from,
                                                                   to)));

            if (!edge.is_none())
            {
                put(_out,
                    from_cpp(edge));
            }

            return;
        }

        // search
        //   method: records a search's visits, in their order.
        void search(
            DHandle _from,
            int     _direction,
            bool    _breadth,
            bool    _all,
            int     _stop,
            record& _out
        ) const override
        {
            const DGraphDirection::value way =
                static_cast<DGraphDirection::value>(_direction);
            DCppVisitor visitor;

            visitor.log.out  = &_out;
            visitor.log.left = _stop;

            const re_std::expected<bool, DGraphError::value> result =
                (_all)
                    ? ((_breadth) ? graph_bfs_all(m_graph,
                                                  way,
                                                  visitor)
                                  : graph_dfs_all(m_graph,
                                                  way,
                                                  visitor))
                    : ((_breadth) ? graph_bfs(m_graph,
                                              cpp_vertex(_from),
                                              way,
                                              visitor)
                                  : graph_dfs(m_graph,
                                              cpp_vertex(_from),
                                              way,
                                              visitor));

            _out.push_back(result.has_value() ? D_CONTAINER_STATUS_OK
                                              : refused(result.error()));

            return;
        }

        // reach
        //   method: records whether one vertex is reached from another, and
        // how.
        void reach(
            DHandle _from,
            DHandle _to,
            int     _direction,
            record& _out
        ) const override
        {
            const DGraphDirection::value way =
                static_cast<DGraphDirection::value>(_direction);
            const re_std::expected<bool, DGraphError::value> reachable =
                graph_is_reachable(m_graph,
                                   cpp_vertex(_from),
                                   cpp_vertex(_to),
                                   way);
            std::vector<DGraphVertexId> reached;
            const re_std::expected<std::size_t, DGraphError::value> count =
                graph_reachable(m_graph,
                                cpp_vertex(_from),
                                way,
                                std::back_inserter(reached));

            _out.push_back(reachable.has_value()
                               ? ((*reachable) ? D_CONTAINER_STATUS_OK
                                               : D_CONTAINER_STATUS_NO)
                               : refused(reachable.error()));
            _out.push_back(count.has_value() ? D_CONTAINER_STATUS_OK
                                             : refused(count.error()));
            put_all(reached,
                    _out);

            return;
        }

        // order
        //   method: records a topological order, or the cycle that forbids one.
        void order(
            record& _out
        ) const override
        {
            std::vector<DGraphVertexId> order;
            std::vector<DGraphEdgeId>   cycle;
            const re_std::expected<std::size_t, DGraphError::value> sorted =
                graph_topological_sort(m_graph,
                                       std::back_inserter(order));

            _out.push_back(sorted.has_value() ? D_CONTAINER_STATUS_OK
                                              : refused(sorted.error()));
            put_all(order,
                    _out);
            _out.push_back(graph_is_acyclic(m_graph));
            graph_find_cycle(m_graph,
                             std::back_inserter(cycle));
            put_all(cycle,
                    _out);

            return;
        }

        // components
        //   method: records the parts the graph falls into.
        void components(
            bool    _strong,
            record& _out
        ) const override
        {
            const DGraphPartition partition =
                (_strong) ? graph_strong_components(m_graph)
                          : graph_connected_components(m_graph);

            _out.push_back(static_cast<double>(partition.count()));

            for (DGraphVertexId vertex = m_graph.first_vertex();
                 !vertex.is_none();
                 vertex = m_graph.next_vertex(vertex))
            {
                _out.push_back(
                    static_cast<double>(*partition.component_of(vertex)));
            }

            for (std::size_t i = 0; i < partition.count(); ++i)
            {
                std::vector<DGraphVertexId> members;

                partition.members(i,
                                  std::back_inserter(members));
                _out.push_back(static_cast<double>(*partition.size(i)));
                put_all(members,
                        _out);
            }

            return;
        }

        // paths
        //   method: records the shortest paths from a vertex, by the method
        // given.
        void paths(
            DHandle _from,
            int     _direction,
            int     _method,
            record& _out
        ) const override
        {
            const DGraphDirection::value way =
                static_cast<DGraphDirection::value>(_direction);
            const DGraphVertexId            from = cpp_vertex(_from);
            const DGraphValueWeight<double> weight =
                DGraphValueWeight<double>();

            switch (_method)
            {
                case 0:
                    told(graph_paths_bfs(m_graph,
                                         from,
                                         way),
                         _out);
                    break;
                case 1:
                    told(graph_paths_dijkstra<double>(m_graph,
                                                      from,
                                                      way,
                                                      weight),
                         _out);
                    break;
                case 2:
                    told(graph_paths_bellman_ford<double>(m_graph,
                                                          from,
                                                          way,
                                                          weight),
                         _out);
                    break;
                default:
                    told(graph_paths_dag<double>(m_graph,
                                                 from,
                                                 way,
                                                 weight),
                         _out);
                    break;
            }

            return;
        }

    private:
        // given
        //   method: a result's handle and its status, as the C face gives them.
        template<typename Result>
        static int given(
            const Result& _result,
            DHandle&      _out
        )
        {
            _out.index      = 0u;
            _out.generation = 0u;

            if (!_result.has_value())
            {
                return refused(_result.error());
            }

            _out = from_cpp(*_result);

            return D_CONTAINER_STATUS_OK;
        }

        // done
        //   method: a result's status, as the C face gives it.
        template<typename Result>
        static int done(
            const Result& _result
        )
        {
            return _result.has_value() ? D_CONTAINER_STATUS_OK
                                       : refused(_result.error());
        }

        // put_all
        //   method: appends how many ids there are, and each one.
        template<typename Id>
        static void put_all(
            const std::vector<Id>& _ids,
            record&                _out
        )
        {
            _out.push_back(static_cast<double>(_ids.size()));

            for (std::size_t i = 0; i < _ids.size(); ++i)
            {
                put(_out,
                    from_cpp(_ids[i]));
            }

            return;
        }

        // told
        //   method: records the paths found, or why there are none.
        template<typename Paths>
        void told(
            const Paths& _paths,
            record&      _out
        ) const
        {
            _out.push_back(_paths.has_value() ? D_CONTAINER_STATUS_OK
                                              : refused(_paths.error()));

            if (!_paths.has_value())
            {
                return;
            }

            for (DGraphVertexId vertex = m_graph.first_vertex();
                 !vertex.is_none();
                 vertex = m_graph.next_vertex(vertex))
            {
                std::vector<DGraphEdgeId>   edges;
                std::vector<DGraphVertexId> vertices;

                if (!_paths->reached(vertex))
                {
                    _out.push_back(-1);

                    continue;
                }

                _out.push_back(static_cast<double>(*_paths->distance(vertex)));
                _out.push_back(static_cast<double>(*_paths->hops(vertex)));
                _paths->path(vertex,
                             std::back_inserter(edges));
                put_all(edges,
                        _out);
                _paths->vertices(vertex,
                                 std::back_inserter(vertices));
                put_all(vertices,
                        _out);
            }

            return;
        }

        cpp_graph m_graph;
    };

    // ---- the comparison

    // alike
    //   function: whether two records are the same; where not, what was asked
    // and the first number that differs are printed.
    bool
    alike(
        const char*   _what,
        unsigned      _flags,
        unsigned      _seed,
        unsigned      _step,
        const record& _c,
        const record& _cpp
    )
    {
        if (_c == _cpp)
        {
            return true;
        }

        std::size_t i = 0;

        while ( (i < _c.size())    &&
                (i < _cpp.size())  &&
                (_c[i] == _cpp[i]) )
        {
            ++i;
        }

        std::printf("  kind %x, seed %u, step %u: %s differs at %lu of %lu "
                    "and %lu: %g in C, %g in C++\n",
                    _flags,
                    _seed,
                    _step,
                    _what,
                    static_cast<unsigned long>(i),
                    static_cast<unsigned long>(_c.size()),
                    static_cast<unsigned long>(_cpp.size()),
                    (i < _c.size()) ? _c[i] : 0.0,
                    (i < _cpp.size()) ? _cpp[i] : 0.0);

        return false;
    }

    // same_answers
    //   function: whether every search, algorithm and path of two graphs is the
    // same, from vertices drawn at random.
    bool
    same_answers(
        const DSide&                _c,
        const DSide&                _cpp,
        const std::vector<DHandle>& _vertices,
        std::mt19937&               _random,
        unsigned                    _flags,
        unsigned                    _seed,
        unsigned                    _step
    )
    {
        static const char* const METHODS[] =
        {
            "the paths by hops", "Dijkstra's paths", "Bellman and Ford's paths",
            "the paths of a graph without cycles"
        };
        const DHandle from = _vertices[_random() % _vertices.size()];
        const DHandle to   = _vertices[_random() % _vertices.size()];
        const int     stop = ((_random() % 4u) == 0u)
                                 ? static_cast<int>(1u + (_random() % 12u))
                                 : -1;
        record a;
        record b;
        bool   ok = true;

        for (int way = 0; way < 3; ++way)
        {
            for (int how = 0; how < 4; ++how)
            {
                a.clear();
                b.clear();
                _c.search(from,
                          way,
                          (how & 1) != 0,
                          (how & 2) != 0,
                          stop,
                          a);
                _cpp.search(from,
                            way,
                            (how & 1) != 0,
                            (how & 2) != 0,
                            stop,
                            b);
                ok = alike(((how & 1) != 0) ? "a search, breadth first"
                                            : "a search, depth first",
                           _flags,
                           _seed,
                           _step,
                           a,
                           b) && ok;
            }

            a.clear();
            b.clear();
            _c.reach(from,
                     to,
                     way,
                     a);
            _cpp.reach(from,
                       to,
                       way,
                       b);
            ok = alike("what a vertex reaches",
                       _flags,
                       _seed,
                       _step,
                       a,
                       b) &&
                 ok;

            for (int method = 0; method < 4; ++method)
            {
                a.clear();
                b.clear();
                _c.paths(from,
                         way,
                         method,
                         a);
                _cpp.paths(from,
                           way,
                           method,
                           b);

                // where a source that isn't there meets a kind or a way the
                // method can't take, either may be named first
                if ( (method == 3)                                      &&
                     (a.size() == 1u)                                   &&
                     (b.size() == 1u)                                   &&
                     (static_cast<int>(a[0]) != D_CONTAINER_STATUS_OK)  &&
                     (static_cast<int>(b[0]) != D_CONTAINER_STATUS_OK) )
                {
                    continue;
                }

                ok = alike(METHODS[method],
                           _flags,
                           _seed,
                           _step,
                           a,
                           b) && ok;
            }
        }

        a.clear();
        b.clear();
        _c.order(a);
        _cpp.order(b);
        ok = alike("the order and the cycle",
                   _flags,
                   _seed,
                   _step,
                   a,
                   b) && ok;

        for (int strong = 0; strong < 2; ++strong)
        {
            a.clear();
            b.clear();
            _c.components(strong != 0,
                          a);
            _cpp.components(strong != 0,
                            b);
            ok = alike((strong != 0) ? "the strong components"
                                     : "the components",
                       _flags,
                       _seed,
                       _step,
                       a,
                       b) && ok;
        }

        return ok;
    }

    // script
    //   function: one random script on a graph of each side; whether they
    // agreed throughout.
    bool
    script(
        unsigned _flags,
        unsigned _seed,
        unsigned _steps,
        bool     _negative
    )
    {
        DCSide               c(_flags);
        DCppSide             cpp(_flags);
        std::mt19937         random(_seed);
        const DHandle        never = { 7u, 9u };
        std::vector<DHandle> vertices(1u,
                                      never);
        std::vector<DHandle> edges(1u,
                                   never);

        for (unsigned step = 0; step < _steps; ++step)
        {
            const DHandle from   = vertices[random() % vertices.size()];
            const DHandle to     = vertices[random() % vertices.size()];
            const DHandle edge   = edges[random() % edges.size()];
            const double  weight = static_cast<double>(random() % 9u) -
                                   ((_negative) ? 2.0 : 0.0);
            DHandle       x      = { 0u, 0u };
            DHandle       y      = { 0u, 0u };
            const char*   what   = "";
            int           a      = 0;
            int           b      = 0;
            record        r;
            record        s;

            switch (random() % 24u)
            {
                case 0: case 1: case 2: case 3: case 4:
                    what = "adding a vertex";
                    a = c.add_vertex(static_cast<int>(step),
                                     x);
                    b = cpp.add_vertex(static_cast<int>(step),
                                       y);
                    vertices.push_back(x);
                    break;
                case 5:
                    what = "removing a vertex";
                    a = c.remove_vertex(from);
                    b = cpp.remove_vertex(from);
                    break;
                case 6: case 7: case 8: case 9: case 10: case 11: case 12:
                case 13: case 14:
                    what = "adding an edge";
                    a = c.add_edge(from,
                                   to,
                                   weight,
                                   x);
                    b = cpp.add_edge(from,
                                     to,
                                     weight,
                                     y);

                    if (a == D_CONTAINER_STATUS_OK)
                    {
                        edges.push_back(x);
                    }

                    break;
                case 15: case 16:
                    what = "removing an edge";
                    a = c.remove_edge(edge);
                    b = cpp.remove_edge(edge);
                    break;
                case 17: case 18:
                    what = "giving an edge new endpoints";
                    a = c.reconnect(edge,
                                    from,
                                    to);
                    b = cpp.reconnect(edge,
                                      from,
                                      to);
                    break;
                case 19: case 20:
                    what = "turning an edge";
                    a = c.reverse(edge);
                    b = cpp.reverse(edge);
                    break;
                case 21:
                    what = "changing values";
                    c.set_vertex(from,
                                 5);
                    cpp.set_vertex(from,
                                   5);
                    c.set_edge(edge,
                               weight);
                    cpp.set_edge(edge,
                                 weight);
                    break;
                case 22:
                    what = "a copy";
                    c.copy();
                    cpp.copy();
                    break;
                default:
                    // seldom, or the graphs would stay small
                    if ((random() % 6u) == 0u)
                    {
                        what = "clearing";
                        c.clear();
                        cpp.clear();
                    }

                    break;
            }

            if ( (a != b)              ||
                 (x.index != y.index)  ||
                 (x.generation != y.generation) )
            {
                std::printf("  kind %x, seed %u, step %u: %s gave %d, %u.%u in "
                            "C and %d, %u.%u in C++\n",
                            _flags,
                            _seed,
                            step,
                            what,
                            a,
                            x.index,
                            x.generation,
                            b,
                            y.index,
                            y.generation);

                return false;
            }

            c.holds(r);
            cpp.holds(s);

            for (std::size_t i = 0; i < vertices.size(); ++i)
            {
                c.about(vertices[i],
                        r);
                cpp.about(vertices[i],
                          s);
            }

            c.about_edge(edge,
                         from,
                         r);
            cpp.about_edge(edge,
                           from,
                           s);
            c.between(from,
                      to,
                      r);
            cpp.between(from,
                        to,
                        s);

            if (!alike(what,
                       _flags,
                       _seed,
                       step,
                       r,
                       s))
            {
                return false;
            }

            if ( ((step % 7u) == 6u) &&
                 (!same_answers(c,
                                cpp,
                                vertices,
                                random,
                                _flags,
                                _seed,
                                step)) )
            {
                return false;
            }
        }

        return true;
    }
}

/*
tests_graph_parity_refused
  The sixteen sets of flags, five of which contradict themselves: an acyclic
graph with loops, or with parallel edges and no direction. C makes no graph of
such a set. C++'s constructor has no way to refuse one and leaves flags out, as
normalize_flags does.
  Tests the following:
  - C refuses exactly the sets C++ changes
  - for the others both graphs keep the flags as they were given
*/
static
bool
tests_graph_parity_refused()
{
    for (unsigned flags = 0u; flags <= D_GRAPH_FLAG_MASK; ++flags)
    {
        struct dj_graph_options options;  // filled before it is read
        struct dj_graph*        graph = D_NULLPTR;
        const cpp_graph         cpp(flags);

        d_graph_options_init(&options);
        options.flags = flags;

        const int status = d_container_code(d_graph_new(&options,
                                                        &graph));

        D_TEST_REQUIRE((status == D_CONTAINER_STATUS_OK) ==
                       (cpp_graph::normalize_flags(flags) == flags));
        D_TEST_REQUIRE(cpp.flags() == cpp_graph::normalize_flags(flags));
        D_TEST_REQUIRE( (graph == D_NULLPTR) ||
                        (d_graph_flags(graph) == cpp.flags()) );
        d_graph_free(graph);
    }

    return true;
}

/*
tests_graph_parity_kinds
  Random scripts on graphs of each kind there is, with weights of zero and up.
  Tests the following:
  - every change's status and handle, with handles that name nothing any more
    among those given
  - what the graph holds after it, in every order it can be walked
  - every search, stopped or not, each way; what is reached; the topological
    order; a cycle; both kinds of components; and the shortest paths by all four
    methods
*/
static
bool
tests_graph_parity_kinds()
{
    for (unsigned flags = 0u; flags <= D_GRAPH_FLAG_MASK; ++flags)
    {
        // a kind that contradicts itself: tests_graph_parity_refused
        if (cpp_graph::normalize_flags(flags) != flags)
        {
            continue;
        }

        for (unsigned seed = 1u; seed <= 25u; ++seed)
        {
            D_TEST_REQUIRE(script(flags,
                                  seed,
                                  160u,
                                  false));
        }
    }

    return true;
}

/*
tests_graph_parity_negative
  The same with weights below zero among them.
  Tests the following:
  - Dijkstra's refusal, and the cycles of negative weight Bellman and Ford find
  - paths of negative weight where there is no such cycle
*/
static
bool
tests_graph_parity_negative()
{
    for (unsigned flags = 0u; flags <= D_GRAPH_FLAG_MASK; ++flags)
    {
        // a kind that contradicts itself: tests_graph_parity_refused
        if (cpp_graph::normalize_flags(flags) != flags)
        {
            continue;
        }

        for (unsigned seed = 101u; seed <= 115u; ++seed)
        {
            D_TEST_REQUIRE(script(flags,
                                  seed,
                                  160u,
                                  true));
        }
    }

    return true;
}

NS_END  // testing
NS_END  // djinterp

/*
main
  Runs the suite's cases over the command line's options; its status is the
harness's.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_graph_parity_refused,
                    "the sets of flags that contradict themselves"),
        D_TEST_CASE(tests_graph_parity_kinds,
                    "random graphs of every kind"),
        D_TEST_CASE(tests_graph_parity_negative,
                    "the same, with negative weights")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "graph",
          "a dj_graph and a DGraph, step by step",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "graph",
        "C's graph against C++'s",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "graph parity",
                              modules,
                              1);
}
