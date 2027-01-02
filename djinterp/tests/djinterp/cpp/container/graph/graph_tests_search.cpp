/*******************************************************************************
* djinterp [container]                                    graph_tests_search.cpp
*
* The C++ graph suite, block "search": graph_traverse.hpp's searches and
* reachability, graph_algo.hpp's order, cycles and components, and
* graph_path.hpp's shortest paths, over the C suite's graph: six vertices, 0
* to 5, and the edges 0>1 (4), 0>2 (1), 2>1 (2), 1>3 (1), 2>3 (5) and 3>4
* (3). Every log, order and distance is the C suite's, which the C++
* templates must reproduce. It also holds the suite's spec, the options'
* block among its rows.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/cpp/container/graph/graph_tests_search.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.30
*******************************************************************************/

#include "./graph_tests.hpp"  // corresponding header

// std
#include <cstddef>   // std::size_t
#include <iterator>  // std::back_inserter
#include <limits>    // std::numeric_limits
#include <string>    // std::string
#include <vector>    // std::vector
// djinterp
#include "../../../../../inc/djinterp/cpp/container/graph/graph.hpp"  // DGraph
#include "../../../../../inc/djinterp/cpp/container/graph/graph_traverse.hpp"  // bfs
#include "../../../../../inc/djinterp/cpp/container/graph/graph_algo.hpp"  // order
#include "../../../../../inc/djinterp/cpp/container/graph/graph_path.hpp"  // paths
// re_std
#include "../../../../../inc/re_std/cpp/expected/expected.hpp"  // re_std::expected


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// DGtWeighted
//   type: the suite's graph: int vertices, double weights.
typedef DGraph<int, double> DGtWeighted;

// DGtSearch
//   type: what a search returns.
typedef re_std::expected<bool, DGraphError::value> DGtSearch;

// DGtPaths
//   type: what a weighted path search returns.
typedef re_std::expected<DGraphPaths<double>, DGraphError::value> DGtPaths;

// DGtHops
//   type: what a search by edge count returns.
typedef re_std::expected<DGraphPaths<std::size_t>, DGraphError::value>
    DGtHops;

// DGtByValue
//   type: the weight the tests search by: each edge's value.
typedef DGraphValueWeight<double> DGtByValue;

/**
 * @brief Appends a number, in decimal, to a text.
 *
 * @param[in,out] _text    the text.
 * @param[in]     _number  the number.
 */
static
void
gt_append(
    std::string& _text,
    std::size_t  _number
)
{
    std::string digits;
    std::size_t number = _number;

    // the digits, least significant first
    do
    {
        digits.insert(digits.begin(),
                      static_cast<char>('0' + static_cast<int>(number % 10u)));
        number /= 10u;
    } while (number > 0u);

    _text += digits;

    return;
}

// DGtLog
//   struct: a visitor that writes what a search tells it as the C suite's
// log does: "+v@d", "-v" and "Ka>b", separated by spaces; and ends the
// search at a chosen call.
struct DGtLog : DGraphVisitor
{
    /**
     * @brief Makes an empty log that never ends a search.
     */
    DGtLog()
        : m_text(),
          m_calls(0u),
          m_stop_after(0u)
    {}

    /**
     * @brief Logs a discovery.
     *
     * @param[in] _graph   the graph; unread.
     * @param[in] _vertex  the vertex.
     * @param[in] _depth   its depth.
     * @return `false` at the stop.
     */
    bool discover(
        const DGtWeighted& _graph,
        DGraphVertexId     _vertex,
        std::size_t        _depth
    )
    {
        const bool going = m_entry();

        (void)_graph;

        m_text += '+';
        gt_append(m_text,
                  _vertex.index());
        m_text += '@';
        gt_append(m_text,
                  _depth);

        return going;
    }

    /**
     * @brief Logs a finish.
     *
     * @param[in] _graph   the graph; unread.
     * @param[in] _vertex  the vertex.
     * @param[in] _depth   its depth; unread.
     * @return `false` at the stop.
     */
    bool finish(
        const DGtWeighted& _graph,
        DGraphVertexId     _vertex,
        std::size_t        _depth
    )
    {
        const bool going = m_entry();

        (void)_graph;
        (void)_depth;

        m_text += '-';
        gt_append(m_text,
                  _vertex.index());

        return going;
    }

    /**
     * @brief Logs an edge met.
     *
     * @param[in] _graph  the graph; unread.
     * @param[in] _edge   the edge; unread.
     * @param[in] _from   the vertex it was met from.
     * @param[in] _to     the vertex it leads to.
     * @param[in] _kind   what it is to the search.
     * @return `false` at the stop.
     */
    bool edge(
        const DGtWeighted&    _graph,
        DGraphEdgeId          _edge,
        DGraphVertexId        _from,
        DGraphVertexId        _to,
        DGraphEdgeKind::value _kind
    )
    {
        const bool going = m_entry();

        (void)_graph;
        (void)_edge;

        m_text += "TBFCN"[static_cast<std::size_t>(_kind)];
        gt_append(m_text,
                  _from.index());
        m_text += '>';
        gt_append(m_text,
                  _to.index());

        return going;
    }

    std::string m_text;
    std::size_t m_calls;
    std::size_t m_stop_after;

private:
    /**
     * @brief Starts an entry: a space before all but the first, and the
     *        call counted.
     *
     * @return `true` to go on; `false` at the stop.
     */
    bool m_entry()
    {
        // entries are separated by one space
        if (!m_text.empty())
        {
            m_text += ' ';
        }

        m_calls += 1u;

        return ( (m_stop_after == 0u) ||
                 (m_calls < m_stop_after) );
    }
};

// DGtNan
//   struct: a weight that is NaN for every edge, which every search refuses.
struct DGtNan
{
    /**
     * @brief An edge's weight: NaN.
     *
     * @param[in] _graph  the graph; unread.
     * @param[in] _edge   the edge; unread.
     * @return a quiet NaN.
     */
    double operator()(
        const DGtWeighted& _graph,
        DGraphEdgeId       _edge
    ) const
    {
        (void)_graph;
        (void)_edge;

        return std::numeric_limits<double>::quiet_NaN();
    }
};

/**
 * @brief Builds the suite's graph into an empty one.
 *
 * @param[in,out] _graph     the graph, empty.
 * @param[out]    _vertices  receives the six vertices.
 * @param[out]    _edges     receives the six edges.
 * @return `true` if every vertex and edge was made.
 */
static
bool
gt_weighted(
    DGtWeighted&   _graph,
    DGraphVertexId _vertices[6],
    DGraphEdgeId   _edges[6]
)
{
    static const int    from[6]   = { 0, 0, 2, 1, 2, 3 };
    static const int    to[6]     = { 1, 2, 1, 3, 3, 4 };
    static const double weight[6] = { 4.0, 1.0, 2.0, 1.0, 5.0, 3.0 };

    // the vertices, carrying 0 to 5, then the edges
    for (int at = 0; at < 6; ++at)
    {
        _vertices[at] = *_graph.add_vertex(at);
    }

    for (int at = 0; at < 6; ++at)
    {
        const DGtWeighted::edge_result made =
            _graph.add_edge(_vertices[from[at]],
                            _vertices[to[at]],
                            weight[at]);

        if (!made.has_value())
        {
            return false;
        }

        _edges[at] = *made;
    }

    return true;
}

/**
 * @brief Whether an operation was refused, and why.
 *
 * @param[in] _result  what it returned.
 * @param[in] _error   the refusal expected.
 * @return `true` if it holds no value and its error is _error.
 */
template<typename Value>
static
bool
gt_refused(
    const re_std::expected<Value, DGraphError::value>& _result,
    DGraphError::value                                 _error
)
{
    return ( (!_result.has_value()) &&
             (_result.error() == _error) );
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
tests_graph_bfs
  Breadth-first searches.
  Tests the following:
  - along the edges, both ways, and over the whole graph against them, the
    logs are the C suite's
  - a bad direction and a stale source are refused
*/
bool
tests_graph_bfs()
{
    DGtWeighted    graph;
    DGraphVertexId v[6];
    DGraphEdgeId   e[6];
    DGtLog         out;
    DGtLog         both;
    DGtLog         all;

    D_TEST_REQUIRE(gt_weighted(graph,
                               v,
                               e));

    const DGtSearch ran = graph_bfs(graph,
                                    v[0],
                                    DGraphDirection::out,
                                    out);

    D_TEST_REQUIRE( (ran.has_value()) &&
                    (*ran) );
    D_TEST_REQUIRE(out.m_text ==
                   "+0@0 T0>1 +1@1 T0>2 +2@1 -0 T1>3 +3@2 -1 N2>1 N2>3 -2 "
                   "T3>4 +4@3 -3 -4");
    D_TEST_REQUIRE(graph_bfs(graph,
                             v[0],
                             DGraphDirection::both,
                             both).has_value());
    D_TEST_REQUIRE(both.m_text ==
                   "+0@0 T0>1 +1@1 T0>2 +2@1 -0 T1>3 +3@2 N1>2 -1 N2>3 -2 "
                   "T3>4 +4@3 -3 -4");
    D_TEST_REQUIRE(graph_bfs_all(graph,
                                 DGraphDirection::in,
                                 all).has_value());
    D_TEST_REQUIRE(all.m_text ==
                   "+0@0 -0 +1@0 N1>0 T1>2 +2@1 -1 N2>0 -2 +3@0 N3>1 N3>2 -3 "
                   "+4@0 N4>3 -4 +5@0 -5");
    D_TEST_REQUIRE(gt_refused(graph_bfs(graph,
                                        v[0],
                                        static_cast<DGraphDirection::value>(3),
                                        out),
                              DGraphError::invalid_argument));
    D_TEST_REQUIRE(graph.remove_vertex(v[5]));
    D_TEST_REQUIRE(gt_refused(graph_bfs(graph,
                                        v[5],
                                        DGraphDirection::out,
                                        out),
                              DGraphError::invalid_handle));

    return true;
}

/*
tests_graph_dfs
  Depth-first searches.
  Tests the following:
  - along, against from 4, both ways, and over the whole graph, the logs
    and edge kinds are the C suite's
  - a call returning false ends the search, which then returns false
*/
bool
tests_graph_dfs()
{
    DGtWeighted    graph;
    DGraphVertexId v[6];
    DGraphEdgeId   e[6];
    DGtLog         out;
    DGtLog         in;
    DGtLog         both;
    DGtLog         all;
    DGtLog         stopped;

    D_TEST_REQUIRE(gt_weighted(graph,
                               v,
                               e));
    D_TEST_REQUIRE(graph_dfs(graph,
                             v[0],
                             DGraphDirection::out,
                             out).has_value());
    D_TEST_REQUIRE(out.m_text ==
                   "+0@0 T0>1 +1@1 T1>3 +3@2 T3>4 +4@3 -4 -3 -1 T0>2 +2@1 "
                   "C2>1 C2>3 -2 -0");
    D_TEST_REQUIRE(graph_dfs(graph,
                             v[4],
                             DGraphDirection::in,
                             in).has_value());
    D_TEST_REQUIRE(in.m_text ==
                   "+4@0 T4>3 +3@1 T3>1 +1@2 T1>0 +0@3 -0 T1>2 +2@3 C2>0 -2 "
                   "-1 F3>2 -3 -4");
    D_TEST_REQUIRE(graph_dfs(graph,
                             v[0],
                             DGraphDirection::both,
                             both).has_value());
    D_TEST_REQUIRE(both.m_text ==
                   "+0@0 T0>1 +1@1 T1>3 +3@2 T3>4 +4@3 -4 T3>2 +2@3 B2>1 "
                   "B2>0 -2 -3 -1 -0");
    D_TEST_REQUIRE(graph_dfs_all(graph,
                                 DGraphDirection::out,
                                 all).has_value());
    D_TEST_REQUIRE(all.m_text ==
                   "+0@0 T0>1 +1@1 T1>3 +3@2 T3>4 +4@3 -4 -3 -1 T0>2 +2@1 "
                   "C2>1 C2>3 -2 -0 +5@0 -5");

    // the third call ends the search
    stopped.m_stop_after = 3u;

    const DGtSearch ran = graph_dfs_all(graph,
                                        DGraphDirection::out,
                                        stopped);

    D_TEST_REQUIRE( (ran.has_value()) &&
                    (!*ran) );
    D_TEST_REQUIRE(stopped.m_text == "+0@0 T0>1 +1@1");

    return true;
}

/*
tests_graph_reach
  Reachability.
  Tests the following:
  - is_reachable along, against and both ways; a vertex reaches itself
  - reachable writes the vertices in the order reached, the start first
  - stale vertices are refused
*/
bool
tests_graph_reach()
{
    DGtWeighted                 graph;
    DGraphVertexId              v[6];
    DGraphEdgeId                e[6];
    std::vector<DGraphVertexId> reached;

    D_TEST_REQUIRE(gt_weighted(graph,
                               v,
                               e));
    D_TEST_REQUIRE(*graph_is_reachable(graph,
                                       v[0],
                                       v[4],
                                       DGraphDirection::out));
    D_TEST_REQUIRE(!*graph_is_reachable(graph,
                                        v[4],
                                        v[0],
                                        DGraphDirection::out));
    D_TEST_REQUIRE(*graph_is_reachable(graph,
                                       v[4],
                                       v[0],
                                       DGraphDirection::in));
    D_TEST_REQUIRE(!*graph_is_reachable(graph,
                                        v[5],
                                        v[0],
                                        DGraphDirection::both));
    D_TEST_REQUIRE(*graph_is_reachable(graph,
                                       v[5],
                                       v[5],
                                       DGraphDirection::out));
    D_TEST_REQUIRE(*graph_reachable(graph,
                                    v[2],
                                    DGraphDirection::out,
                                    std::back_inserter(reached)) == 4u);
    D_TEST_REQUIRE( (reached[0] == v[2])  &&
                    (reached[1] == v[1])  &&
                    (reached[2] == v[3])  &&
                    (reached[3] == v[4]) );
    D_TEST_REQUIRE(graph.remove_vertex(v[5]));
    D_TEST_REQUIRE(gt_refused(graph_is_reachable(graph,
                                                 v[0],
                                                 v[5],
                                                 DGraphDirection::out),
                              DGraphError::invalid_handle));
    D_TEST_REQUIRE(gt_refused(graph_reachable(graph,
                                              v[5],
                                              DGraphDirection::out,
                                              std::back_inserter(reached)),
                              DGraphError::invalid_handle));

    return true;
}

/*
tests_graph_order
  Topological order.
  Tests the following:
  - the order is 0 5 2 1 3 4, the C suite's
  - with 4>2 the graph has a cycle, refused with nothing written; an
    undirected graph is not_directed
*/
bool
tests_graph_order()
{
    DGtWeighted                 graph;
    DGraphVertexId              v[6];
    DGraphEdgeId                e[6];
    std::vector<DGraphVertexId> order;
    const int                   expected[6] = { 0, 5, 2, 1, 3, 4 };

    D_TEST_REQUIRE(gt_weighted(graph,
                               v,
                               e));
    D_TEST_REQUIRE(*graph_topological_sort(graph,
                                           std::back_inserter(order)) == 6u);

    // each place of the order
    for (std::size_t at = 0u; at < 6u; ++at)
    {
        D_TEST_REQUIRE(graph.vertex(order[at]) == expected[at]);
    }

    D_TEST_REQUIRE(graph.add_edge(v[4],
                                  v[2],
                                  -10.0).has_value());
    order.clear();
    D_TEST_REQUIRE(gt_refused(graph_topological_sort(graph,
                                                     std::back_inserter(order)),
                              DGraphError::cycle));
    D_TEST_REQUIRE(order.empty());

    const DGtWeighted plain(static_cast<unsigned int>(DGraphFlag::undirected));

    D_TEST_REQUIRE(gt_refused(graph_topological_sort(plain,
                                                     std::back_inserter(order)),
                              DGraphError::not_directed));

    return true;
}

/*
tests_graph_cycles
  Cycles.
  Tests the following:
  - the graph is acyclic, and find_cycle writes nothing
  - with 4>2 the cycle is 1>3, 3>4, 4>2, 2>1, the C suite's
  - two parallel edges of an undirected graph are a cycle of two
*/
bool
tests_graph_cycles()
{
    DGtWeighted               graph;
    DGraphVertexId            v[6];
    DGraphEdgeId              e[6];
    std::vector<DGraphEdgeId> cycle;

    D_TEST_REQUIRE(gt_weighted(graph,
                               v,
                               e));
    D_TEST_REQUIRE(graph_is_acyclic(graph));
    D_TEST_REQUIRE(graph_find_cycle(graph,
                                    std::back_inserter(cycle)) == 0u);

    const DGraphEdgeId back = *graph.add_edge(v[4],
                                              v[2],
                                              -10.0);

    D_TEST_REQUIRE(!graph_is_acyclic(graph));
    D_TEST_REQUIRE(graph_find_cycle(graph,
                                    std::back_inserter(cycle)) == 4u);
    D_TEST_REQUIRE( (cycle[0] == e[3])  &&
                    (cycle[1] == e[5])  &&
                    (cycle[2] == back)  &&
                    (cycle[3] == e[2]) );

    DGtWeighted          pair(
                             static_cast<unsigned int>(DGraphFlag::undirected) |
                             static_cast<unsigned int>(DGraphFlag::parallel));
    const DGraphVertexId a = *pair.add_vertex(0);
    const DGraphVertexId b = *pair.add_vertex(1);

    (void)pair.add_edge(a,
                        b);
    D_TEST_REQUIRE(graph_is_acyclic(pair));
    (void)pair.add_edge(b,
                        a);
    cycle.clear();
    D_TEST_REQUIRE(graph_find_cycle(pair,
                                    std::back_inserter(cycle)) == 2u);

    return true;
}

/*
tests_graph_components
  Components.
  Tests the following:
  - connected: 0 to 4 are component 0, 5 is 1; sizes, members, together
  - a number past the count and a vertex the graph did not have are
    refused; a vertex added later is not contained
  - strong, with 4>2: 5 is 0, 0 is 1, 1 to 4 are 2, every edge between two
    leading to the higher
*/
bool
tests_graph_components()
{
    DGtWeighted                 graph;
    DGraphVertexId              v[6];
    DGraphEdgeId                e[6];
    std::vector<DGraphVertexId> members;

    D_TEST_REQUIRE(gt_weighted(graph,
                               v,
                               e));

    DGraphPartition parts = graph_connected_components(graph);

    D_TEST_REQUIRE( (parts.count() == 2u) &&
                    (parts.vertex_count() == 6u) );
    D_TEST_REQUIRE( (*parts.component_of(v[3]) == 0u) &&
                    (*parts.component_of(v[5]) == 1u) );
    D_TEST_REQUIRE( (*parts.size(0u) == 5u) &&
                    (*parts.size(1u) == 1u) );
    D_TEST_REQUIRE( (parts.together(v[0],
                                    v[4])) &&
                    (!parts.together(v[0],
                                     v[5])) );
    D_TEST_REQUIRE(*parts.members(0u,
                                  std::back_inserter(members)) == 5u);
    D_TEST_REQUIRE( (members[0] == v[0]) &&
                    (members[4] == v[4]) );
    D_TEST_REQUIRE(gt_refused(parts.size(2u),
                              DGraphError::invalid_argument));
    D_TEST_REQUIRE(gt_refused(parts.members(2u,
                                            std::back_inserter(members)),
                              DGraphError::invalid_argument));

    // a vertex added later, in the slot of one removed, is not contained
    D_TEST_REQUIRE(graph.remove_vertex(v[5]));

    const DGraphVertexId later = *graph.add_vertex(9);

    D_TEST_REQUIRE( (parts.contains(v[5])) &&
                    (!parts.contains(later)) );
    D_TEST_REQUIRE(gt_refused(parts.component_of(later),
                              DGraphError::invalid_handle));

    DGtWeighted    ring;
    DGraphVertexId w[6];
    DGraphEdgeId   f[6];

    D_TEST_REQUIRE(gt_weighted(ring,
                               w,
                               f));
    D_TEST_REQUIRE(ring.add_edge(w[4],
                                 w[2],
                                 1.0).has_value());

    DGraphPartition strong = graph_strong_components(ring);

    D_TEST_REQUIRE(strong.count() == 3u);
    D_TEST_REQUIRE( (*strong.component_of(w[5]) == 0u)  &&
                    (*strong.component_of(w[0]) == 1u)  &&
                    (*strong.component_of(w[1]) == 2u)  &&
                    (*strong.component_of(w[4]) == 2u) );

    // a swap exchanges two partitions whole
    strong.swap(parts);
    D_TEST_REQUIRE( (strong.count() == 2u) &&
                    (parts.count() == 3u) );

    return true;
}

/*
tests_graph_paths
  Shortest paths.
  Tests the following:
  - by edge count, 4 is three edges from 0
  - Dijkstra: 4 is 7 from 0, by 0 2 1 3 4, read as vertices, edges, hops,
    previous and arriving edge; and 0 is 7 from 4 against the edges
  - Bellman-Ford and one pass in topological order agree; a negative weight
    is followed by Bellman-Ford
*/
bool
tests_graph_paths()
{
    DGtWeighted                 graph;
    DGraphVertexId              v[6];
    DGraphEdgeId                e[6];
    std::vector<DGraphVertexId> route;
    std::vector<DGraphEdgeId>   edges;
    const int                   expected[5] = { 0, 2, 1, 3, 4 };

    D_TEST_REQUIRE(gt_weighted(graph,
                               v,
                               e));

    const DGtHops hops = graph_paths_bfs(graph,
                                         v[0],
                                         DGraphDirection::out);

    D_TEST_REQUIRE( (hops.has_value()) &&
                    (*hops->distance(v[4]) == 3u) );

    const DGtPaths light = graph_paths_dijkstra<double>(graph,
                                                        v[0],
                                                        DGraphDirection::out,
                                                        DGtByValue());

    D_TEST_REQUIRE(light.has_value());
    D_TEST_REQUIRE( (light->source() == v[0])        &&
                    (*light->distance(v[4]) == 7.0)  &&
                    (*light->hops(v[4]) == 4u) );
    D_TEST_REQUIRE(*light->vertices(v[4],
                                    std::back_inserter(route)) == 5u);

    // each vertex of the path
    for (std::size_t at = 0u; at < 5u; ++at)
    {
        D_TEST_REQUIRE(graph.vertex(route[at]) == expected[at]);
    }

    D_TEST_REQUIRE(*light->path(v[4],
                                std::back_inserter(edges)) == 4u);
    D_TEST_REQUIRE( (edges[0] == e[1]) &&
                    (edges[3] == e[5]) );
    D_TEST_REQUIRE( (light->edge_to(v[4]) == e[5])    &&
                    (light->previous(v[4]) == v[3])   &&
                    (light->edge_to(v[0]).is_none())  &&
                    (light->previous(v[0]).is_none()) );

    const DGtPaths against = graph_paths_dijkstra<double>(graph,
                                                          v[4],
                                                          DGraphDirection::in,
                                                          DGtByValue());

    D_TEST_REQUIRE(*against->distance(v[0]) == 7.0);
    D_TEST_REQUIRE(
        *graph_paths_bellman_ford<double>(graph,
                                          v[0],
                                          DGraphDirection::out,
                                          DGtByValue())->distance(v[4]) == 7.0);
    D_TEST_REQUIRE(
        *graph_paths_dag<double>(graph,
                                 v[0],
                                 DGraphDirection::out,
                                 DGtByValue())->distance(v[4]) == 7.0);

    // a negative weight: 1 through 2 at -10 is -9 from 0
    graph.edge(e[2]) = -10.0;
    D_TEST_REQUIRE(*graph_paths_bellman_ford<double>(graph,
                                                     v[0],
                                                     DGraphDirection::out,
                                                     DGtByValue())->distance(
                        v[1]) == -9.0);
    D_TEST_REQUIRE(
        *graph_paths_dag<double>(graph,
                                 v[0],
                                 DGraphDirection::out,
                                 DGtByValue())->distance(v[1]) == -9.0);
    D_TEST_REQUIRE(*graph_paths_bfs(graph,
                                    v[4],
                                    DGraphDirection::in)->hops(v[0]) == 3u);

    return true;
}

/*
tests_graph_path_errors
  What the path searches refuse, and what their readers do.
  Tests the following:
  - a negative weight for Dijkstra, a NaN for any search, a negative cycle
    for Bellman-Ford, a cycle for one pass, both ways or an undirected
    graph for one pass, a bad direction, and a stale source
  - a vertex not reached, and one the graph did not have, read as unreached
    and invalid_handle; check says which
*/
bool
tests_graph_path_errors()
{
    DGtWeighted    graph;
    DGraphVertexId v[6];
    DGraphEdgeId   e[6];

    D_TEST_REQUIRE(gt_weighted(graph,
                               v,
                               e));

    const DGtPaths paths = graph_paths_dijkstra<double>(graph,
                                                        v[0],
                                                        DGraphDirection::out,
                                                        DGtByValue());

    D_TEST_REQUIRE(gt_refused(paths->distance(v[5]),
                              DGraphError::unreached));
    D_TEST_REQUIRE(gt_refused(paths->check(DGraphVertexId(99u,
                                                          1u)),
                              DGraphError::invalid_handle));
    D_TEST_REQUIRE( (paths->check(v[3]).has_value())  &&
                    (!paths->reached(v[5]))           &&
                    (paths->edge_to(v[5]).is_none()) );
    D_TEST_REQUIRE(gt_refused(graph_paths_dijkstra<double>(graph,
                                                           v[0],
                                                           DGraphDirection::out,
                                                           DGtNan()),
                              DGraphError::invalid_weight));
    D_TEST_REQUIRE(gt_refused(graph_paths_dag<double>(graph,
                                                      v[0],
                                                      DGraphDirection::both,
                                                      DGtByValue()),
                              DGraphError::invalid_argument));
    D_TEST_REQUIRE(
        gt_refused(graph_paths_bfs(graph,
                                   v[0],
                                   static_cast<DGraphDirection::value>(3)),
                   DGraphError::invalid_argument));

    graph.edge(e[5]) = -1.0;
    D_TEST_REQUIRE(gt_refused(graph_paths_dijkstra<double>(graph,
                                                           v[0],
                                                           DGraphDirection::out,
                                                           DGtByValue()),
                              DGraphError::invalid_weight));

    // 4>2 at -10 closes a negative cycle
    D_TEST_REQUIRE(graph.add_edge(v[4],
                                  v[2],
                                  -10.0).has_value());
    D_TEST_REQUIRE(
        gt_refused(graph_paths_bellman_ford<double>(graph,
                                                    v[0],
                                                    DGraphDirection::out,
                                                    DGtByValue()),
                   DGraphError::cycle));
    D_TEST_REQUIRE(gt_refused(graph_paths_dag<double>(graph,
                                                      v[0],
                                                      DGraphDirection::out,
                                                      DGtByValue()),
                              DGraphError::cycle));
    D_TEST_REQUIRE(graph.remove_vertex(v[5]));
    D_TEST_REQUIRE(
        gt_refused(graph_paths_bellman_ford<double>(graph,
                                                    v[5],
                                                    DGraphDirection::out,
                                                    DGtByValue()),
                   DGraphError::invalid_handle));

    const DGtWeighted    plain(
                             static_cast<unsigned int>(DGraphFlag::undirected));
    DGtWeighted          other(
                             static_cast<unsigned int>(DGraphFlag::undirected));
    const DGraphVertexId alone = *other.add_vertex(0);

    D_TEST_REQUIRE(plain.empty());
    D_TEST_REQUIRE(gt_refused(graph_paths_dag<double>(other,
                                                      alone,
                                                      DGraphDirection::out,
                                                      DGtByValue()),
                              DGraphError::not_directed));

    return true;
}


//==============================================================================
// 3.  SPEC
//==============================================================================

/*
tests_graph_spec
  The suite as DTest runs it: a block for the graph, one for what is
searched over it, one for its options, and one for its layouts.
*/
const struct dj_test_module_spec*
tests_graph_spec()
{
    static const struct dj_test_case_spec GRAPH_ROWS[] =
    {
        D_TEST_CASE(tests_graph_handles,
                    "handles name nothing by default; their order"),
        D_TEST_CASE(tests_graph_hash,
                    "handles as keys of the unordered containers"),
        D_TEST_CASE(tests_graph_kinds,
                    "flags normalized; the kind's queries"),
        D_TEST_CASE(tests_graph_vertices,
                    "values copied in, held still; removal and reuse"),
        D_TEST_CASE(tests_graph_edges,
                    "each refusal by kind; lookups, labels, removal"),
        D_TEST_CASE(tests_graph_reconnect,
                    "edges moved and turned, or refused unchanged"),
        D_TEST_CASE(tests_graph_walks,
                    "vertices, edges and a vertex's edges, in order"),
        D_TEST_CASE(tests_graph_lifetime,
                    "every value destroyed; copies and swaps"),
        D_TEST_CASE(tests_graph_moves,
                    "moves take the contents; across allocators by value"),
        D_TEST_CASE(tests_graph_safety,
                    "a throwing copy leaves the graph as it was"),
        D_TEST_CASE(tests_graph_allocator,
                    "storage from the allocator; copies across"),
        D_TEST_CASE(tests_graph_bare,
                    "a graph of structure alone"),
        D_TEST_CASE(tests_graph_emplace,
                    "emplacing and moving in")
    };
    static const struct dj_test_case_spec SEARCH_ROWS[] =
    {
        D_TEST_CASE(tests_graph_bfs,
                    "breadth-first logs, the C suite's; refusals"),
        D_TEST_CASE(tests_graph_dfs,
                    "depth-first logs and kinds, the C suite's; a stop"),
        D_TEST_CASE(tests_graph_reach,
                    "reachability each way, in the order reached"),
        D_TEST_CASE(tests_graph_order,
                    "topological order, the C suite's; cycles refused"),
        D_TEST_CASE(tests_graph_cycles,
                    "acyclic or not, and the cycle, the C suite's"),
        D_TEST_CASE(tests_graph_components,
                    "connected and strong components, and their reading"),
        D_TEST_CASE(tests_graph_paths,
                    "the four searches agree; paths read every way"),
        D_TEST_CASE(tests_graph_path_errors,
                    "every refusal, and readers of vertices not reached")
    };
    static const struct dj_test_case_spec OPTION_ROWS[] =
    {
        D_TEST_CASE(tests_graph_option_kinds,
                    "a kind fixed in the type; the kinds by name"),
        D_TEST_CASE(tests_graph_option_property,
                    "the graph's own value, through copies and moves"),
        D_TEST_CASE(tests_graph_option_index_type,
                    "8- and 16-bit indices: caps, retired slots, searches"),
        D_TEST_CASE(tests_graph_option_bounds,
                    "bounds on vertices, parallel edges and depth"),
        D_TEST_CASE(tests_graph_option_tree,
                    "root, parent, children, depth and depth_from"),
        D_TEST_CASE(tests_graph_option_index,
                    "the sorted index answers as the walk does"),
        D_TEST_CASE(tests_graph_option_lock,
                    "one lock a call, never twice; threads from C++11")
    };
    static const struct dj_test_case_spec LAYOUT_ROWS[] =
    {
        D_TEST_CASE(tests_graph_layout_same,
                    "every kind, the C face's to the bit, past a gap"),
        D_TEST_CASE(tests_graph_layout_owned,
                    "copied, exchanged, moved, and empty"),
        D_TEST_CASE(tests_graph_layout_options,
                    "defaults, a refusal, points, and no direction")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "graph",
          "graph.hpp: DGraph, its handles, walks, values and allocators",
          GRAPH_ROWS,
          sizeof(GRAPH_ROWS) / sizeof(GRAPH_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL },
        { "search",
          "graph_traverse.hpp, graph_algo.hpp and graph_path.hpp",
          SEARCH_ROWS,
          sizeof(SEARCH_ROWS) / sizeof(SEARCH_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL },
        { "options",
          "graph.hpp's Options: kinds, values, indices, bounds, trees, locks",
          OPTION_ROWS,
          sizeof(OPTION_ROWS) / sizeof(OPTION_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL },
        { "layout",
          "graph_layout.hpp: the face over the C layouts",
          LAYOUT_ROWS,
          sizeof(LAYOUT_ROWS) / sizeof(LAYOUT_ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          NULL }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "cpp_graph",
        "cpp/container/graph: the graph and what searches it",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR,
        NULL
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp
