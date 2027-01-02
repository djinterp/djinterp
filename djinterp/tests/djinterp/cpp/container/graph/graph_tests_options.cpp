/*******************************************************************************
* djinterp [container]                                   graph_tests_options.cpp
*
* The C++ graph suite, block "options": what a DGraph's Options make it. Its
* kind fixed in its type, and the kinds by name; the value it carries; the
* width of its indices; its bounds on vertices, parallel edges and depth; its
* tree calls; the index of each vertex's neighbours, against a graph without
* one; and its lock: taken once a call, never again inside it, and from
* C++11 between threads.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/cpp/container/graph/graph_tests_options.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.10
*                                                            revised: 2026.12.30
*******************************************************************************/

#include "./graph_tests.hpp"  // corresponding header
// std
#include <cstddef>  // std::size_t
#include <memory>   // std::allocator
#include <set>      // std::set
#include <string>   // std::string
#include <vector>   // std::vector
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <thread>   // std::thread
    #include <utility>  // std::move
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
// djinterp
#include "../../../../../inc/djinterp/cpp/container/graph/graph.hpp"  // DGraph
#include "../../../../../inc/djinterp/cpp/container/graph/graph_path.hpp"  // DGraphPaths
#include "../../../../../inc/djinterp/cpp/container/graph/graph_traverse.hpp"  // graph_is_reachable
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint8_t,
                                                              // re_std::uint16_t
#include "../../../../../inc/re_std/cpp/expected/expected.hpp"  // re_std::expected


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// DGoTiny
//   struct: options with 8-bit indices: 254 slots a pool.
struct DGoTiny
    : public DGraphDefaultOptions
{
    typedef re_std::uint8_t index_type;
};

// DGoNarrow
//   struct: options with 16-bit indices.
struct DGoNarrow
    : public DGraphDefaultOptions
{
    typedef re_std::uint16_t index_type;
};

// DGoNamed
//   struct: options whose graph carries a name.
struct DGoNamed
    : public DGraphDefaultOptions
{
    typedef std::string property_type;
};

// DGoBounded
//   struct: options that allow three vertices.
struct DGoBounded
    : public DGraphDefaultOptions
{
    static const std::size_t max_vertices = 3u;
};

// DGoTwice
//   struct: a directed multigraph that allows two edges each way between two
// vertices.
struct DGoTwice
    : public DGraphKind<DGraphFlag::parallel>
{
    static const std::size_t max_parallel = 2u;
};

// DGoTwiceBoth
//   struct: an undirected multigraph that allows two edges between two
// vertices.
struct DGoTwiceBoth
    : public DGraphKind<(DGraphFlag::undirected | DGraphFlag::parallel)>
{
    static const std::size_t max_parallel = 2u;
};

// DGoDeep
//   struct: a DAG whose paths are two edges long at most.
struct DGoDeep
    : public DGraphKind<DGraphFlag::acyclic>
{
    static const std::size_t max_depth = 2u;
};

// DGoShallowForest
//   struct: a forest whose paths are one edge long at most.
struct DGoShallowForest
    : public DGraphKind<(DGraphFlag::undirected | DGraphFlag::acyclic)>
{
    static const std::size_t max_depth = 1u;
};

// DGoIndexed
//   struct: options with the sorted adjacency index.
struct DGoIndexed
    : public DGraphDefaultOptions
{
    typedef DGraphSortedIndex adjacency_index;
};

// DGoIndexedTiny
//   struct: the sorted index over 8-bit indices.
struct DGoIndexedTiny
    : public DGraphDefaultOptions
{
    typedef DGraphSortedIndex adjacency_index;
    typedef re_std::uint8_t   index_type;
};

// DGoLockTally
//   struct: what DGoCheckedMutex counts across every mutex: the locks taken,
// and the faults, a lock taken where its mutex is held already.
struct DGoLockTally
{
    long m_taken;
    long m_faults;
};

/**
 * @brief The tally every DGoCheckedMutex counts in.
 *
 * @return a reference to it.
 */
static
DGoLockTally&
go_tally()
{
    static DGoLockTally tally = { 0L,
                                  0L };

    return tally;
}

// DGoCheckedMutex
//   struct: a mutex of one thread that counts its holders, so that a call
// that takes a lock it holds, which a real mutex would deadlock on, counts a
// fault.
struct DGoCheckedMutex
{
    int m_readers;
    int m_writers;

    /**
     * @brief Makes a mutex that nothing holds.
     */
    DGoCheckedMutex()
        : m_readers(0),
          m_writers(0)
    {}

    /**
     * @brief Takes it to write.
     */
    void lock()
    {
        m_take();
        m_writers += 1;

        return;
    }

    /**
     * @brief Gives it back from writing.
     */
    void unlock()
    {
        m_writers -= 1;

        return;
    }

    /**
     * @brief Takes it to read.
     */
    void lock_shared()
    {
        m_take();
        m_readers += 1;

        return;
    }

    /**
     * @brief Gives it back from reading.
     */
    void unlock_shared()
    {
        m_readers -= 1;

        return;
    }

private:
    /**
     * @brief Counts a lock taken, and a fault where it is held already.
     */
    void m_take()
    {
        go_tally().m_taken += 1L;

        if ( (m_readers != 0) ||
             (m_writers != 0) )
        {
            go_tally().m_faults += 1L;
        }

        return;
    }
};

// DGoReadGuard
//   class: holds a DGoCheckedMutex to read while it lives.
class DGoReadGuard
{
public:
    /**
     * @brief Takes the mutex to read.
     *
     * @param[in,out] _mutex  the mutex.
     */
    explicit
    DGoReadGuard(
        DGoCheckedMutex& _mutex
    )
        : m_mutex(&_mutex)
    {
        m_mutex->lock_shared();
    }

    /**
     * @brief Gives it back.
     */
    ~DGoReadGuard()
    {
        m_mutex->unlock_shared();
    }

private:
    D_DELETED_FN(DGoReadGuard(const DGoReadGuard&))
    D_DELETED_FN(DGoReadGuard& operator=(const DGoReadGuard&))

    DGoCheckedMutex* m_mutex;
};

// DGoWriteGuard
//   class: holds a DGoCheckedMutex to write while it lives.
class DGoWriteGuard
{
public:
    /**
     * @brief Takes the mutex to write.
     *
     * @param[in,out] _mutex  the mutex.
     */
    explicit
    DGoWriteGuard(
        DGoCheckedMutex& _mutex
    )
        : m_mutex(&_mutex)
    {
        m_mutex->lock();
    }

    /**
     * @brief Gives it back.
     */
    ~DGoWriteGuard()
    {
        m_mutex->unlock();
    }

private:
    D_DELETED_FN(DGoWriteGuard(const DGoWriteGuard&))
    D_DELETED_FN(DGoWriteGuard& operator=(const DGoWriteGuard&))

    DGoCheckedMutex* m_mutex;
};

// DGoCheckedPolicy
//   struct: a lock policy over DGoCheckedMutex, at every language level.
struct DGoCheckedPolicy
{
    typedef DGoCheckedMutex mutex_type;
    typedef DGoReadGuard    read_lock_type;
    typedef DGoWriteGuard   write_lock_type;

    static const bool is_threadsafe = true;
    static const bool is_shared     = true;
    static const bool is_timed      = false;
};

// DGoChecked
//   struct: options that lock through DGoCheckedPolicy, with the index.
struct DGoChecked
    : public DGraphDefaultOptions
{
    typedef DGoCheckedPolicy  lock_policy;
    typedef DGraphSortedIndex adjacency_index;
    typedef int               property_type;
};

/**
 * @brief Whether a result is the refusal expected.
 *
 * @param[in] _result  the result.
 * @param[in] _error   the error expected.
 * @return `true` if it holds no value and that error.
 */
template<typename Value>
static
bool
go_refused(
    const re_std::expected<Value, DGraphError::value>& _result,
    DGraphError::value                                 _error
)
{
    return ( (!_result.has_value()) &&
             (_result.error() == _error) );
}

/**
 * @brief The children of a vertex, in the order its range gives them.
 *
 * @param[in] _graph   the graph.
 * @param[in] _vertex  the vertex.
 * @return the children's handles.
 */
template<typename Graph>
static
std::vector<DGraphVertexId>
go_children(
    const Graph&   _graph,
    DGraphVertexId _vertex
)
{
    std::vector<DGraphVertexId>          found;
    const typename Graph::child_range    range = _graph.children(_vertex);

    for (typename Graph::child_iterator at = range.begin();
         at != range.end();
         ++at)
    {
        found.push_back(*at);
    }

    return found;
}

/**
 * @brief The vertices of a graph, in the order they were added.
 *
 * @param[in] _graph  the graph.
 * @return their handles.
 */
template<typename Graph>
static
std::vector<DGraphVertexId>
go_vertices(
    const Graph& _graph
)
{
    std::vector<DGraphVertexId> found;

    for (DGraphVertexId at = _graph.first_vertex();
         !at.is_none();
         at = _graph.next_vertex(at))
    {
        found.push_back(at);
    }

    return found;
}

/**
 * @brief The edges of a graph, in the order they were added.
 *
 * @param[in] _graph  the graph.
 * @return their handles.
 */
template<typename Graph>
static
std::vector<DGraphEdgeId>
go_edges(
    const Graph& _graph
)
{
    std::vector<DGraphEdgeId> found;

    for (DGraphEdgeId at = _graph.first_edge();
         !at.is_none();
         at = _graph.next_edge(at))
    {
        found.push_back(at);
    }

    return found;
}

// DGoRandom
//   struct: a linear congruential generator, so that a run is the same run
// every time.
struct DGoRandom
{
    unsigned long m_state;

    /**
     * @brief The next number below a bound.
     *
     * @param[in] _bound  the bound, above 0.
     * @return the number.
     */
    std::size_t below(
        std::size_t _bound
    )
    {
        m_state = ((m_state * 1103515245UL) + 12345UL) & 0x7FFFFFFFUL;

        return static_cast<std::size_t>((m_state >> 8) % _bound);
    }
};

/**
 * @brief Whether two graphs, one indexed, answer every lookup between their
 *        vertices alike.
 *
 * @param[in] _plain    the graph without the index.
 * @param[in] _indexed  the graph with it, made by the same calls.
 * @return `true` if find_edge, has_edge and count_edges agree on every
 *         ordered pair.
 */
template<typename Plain,
         typename Indexed>
static
bool
go_lookups_agree(
    const Plain&   _plain,
    const Indexed& _indexed
)
{
    const std::vector<DGraphVertexId> vertices = go_vertices(_plain);

    if (vertices != go_vertices(_indexed))
    {
        return false;
    }

    for (std::size_t i = 0u; i < vertices.size(); ++i)
    {
        for (std::size_t j = 0u; j < vertices.size(); ++j)
        {
            if ( (_plain.find_edge(vertices[i],
                                   vertices[j]) !=
                  _indexed.find_edge(vertices[i],
                                     vertices[j]))  ||
                 (_plain.has_edge(vertices[i],
                                  vertices[j]) !=
                  _indexed.has_edge(vertices[i],
                                    vertices[j]))   ||
                 (_plain.count_edges(vertices[i],
                                     vertices[j]) !=
                  _indexed.count_edges(vertices[i],
                                       vertices[j])) )
            {
                return false;
            }
        }
    }

    return true;
}

/**
 * @brief Makes the same random run of changes to two graphs of one kind,
 *        one indexed, checking after each that their lookups agree.
 *
 * @param[in] _flags  the kind.
 * @param[in] _seed   the run's seed.
 * @return `true` if every change gave both the same answer, and every
 *         lookup agreed after it.
 */
template<typename Plain,
         typename Indexed>
static
bool
go_index_run(
    unsigned int  _flags,
    unsigned long _seed
)
{
    Plain     plain(_flags);
    Indexed   indexed(_flags);
    DGoRandom random = { _seed };

    for (int step = 0; step < 1500; ++step)
    {
        const std::vector<DGraphVertexId> vertices = go_vertices(plain);
        const std::vector<DGraphEdgeId>   edges    = go_edges(plain);
        const std::size_t                 choice   = random.below(100u);

        if ( (choice < 15u) ||
             (vertices.size() < 2u) )
        {
            // a vertex, while there are few
            if (vertices.size() < 9u)
            {
                if (plain.add_vertex(step).has_value() !=
                    indexed.add_vertex(step).has_value())
                {
                    return false;
                }
            }
        }
        else if (choice < 55u)
        {
            // an edge between two vertices, or a refusal of it
            const DGraphVertexId from =
                vertices[random.below(vertices.size())];
            const DGraphVertexId to   =
                vertices[random.below(vertices.size())];
            const typename Plain::edge_result   left  = plain.add_edge(from,
                                                                       to,
                                                                       step);
            const typename Indexed::edge_result right = indexed.add_edge(from,
                                                                         to,
                                                                         step);

            if ( (left.has_value() != right.has_value())  ||
                 ( (left.has_value()) &&
                   (*left != *right) )                    ||
                 ( (!left.has_value()) &&
                   (left.error() != right.error()) ) )
            {
                return false;
            }
        }
        else if ( (choice < 70u) &&
                  (!edges.empty()) )
        {
            // an edge removed
            const DGraphEdgeId edge = edges[random.below(edges.size())];

            if (plain.remove_edge(edge) != indexed.remove_edge(edge))
            {
                return false;
            }
        }
        else if ( (choice < 82u) &&
                  (!edges.empty()) )
        {
            // an edge moved, or turned where directed
            const DGraphEdgeId   edge = edges[random.below(edges.size())];
            const DGraphVertexId from =
                vertices[random.below(vertices.size())];
            const DGraphVertexId to   =
                vertices[random.below(vertices.size())];
            const typename Plain::void_result   left  =
                (choice < 78u) ? plain.reconnect_edge(edge,
                                                      from,
                                                      to)
                               : plain.reverse_edge(edge);
            const typename Indexed::void_result right =
                (choice < 78u) ? indexed.reconnect_edge(edge,
                                                        from,
                                                        to)
                               : indexed.reverse_edge(edge);

            if (left.has_value() != right.has_value())
            {
                return false;
            }
        }
        else if (choice < 92u)
        {
            // a vertex removed, with its edges
            const DGraphVertexId vertex =
                vertices[random.below(vertices.size())];

            if (plain.remove_vertex(vertex) != indexed.remove_vertex(vertex))
            {
                return false;
            }
        }
        else if (choice < 97u)
        {
            // the indexed graph replaced by a copy of itself
            Indexed copy(indexed);

            indexed.swap(copy);
        }
        else if (choice < 98u)
        {
            // both emptied
            plain.clear();
            indexed.clear();
        }

        if (!go_lookups_agree(plain,
                              indexed))
        {
            return false;
        }
    }

    return true;
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
/**
 * @brief Adds a chain of vertices to a shared graph from one thread, reading
 *        it between.
 *
 * @param[in,out] _graph  the graph.
 * @param[in]     _count  the vertices in the chain.
 * @param[out]    _good   set to `false` if a call the chain made failed.
 */
template<typename Graph>
static
void
go_chain(
    Graph* _graph,
    int    _count,
    bool*  _good
)
{
    DGraphVertexId last;

    for (int at = 0; at < _count; ++at)
    {
        const typename Graph::vertex_result made = _graph->add_vertex(at);

        if (!made.has_value())
        {
            *_good = false;

            return;
        }

        // each vertex joined to the one before, then both read back
        if ( (!last.is_none()) &&
             ( (!_graph->add_edge(last,
                                  *made,
                                  at).has_value())  ||
               (!_graph->has_edge(last,
                                  *made))           ||
               (_graph->vertex(*made) != at) ) )
        {
            *_good = false;

            return;
        }

        (void)_graph->vertex_count();
        last = *made;
    }

    return;
}

/**
 * @brief Runs four chains on one graph at once.
 *
 * @return `true` if every call succeeded and the graph holds all four.
 */
template<typename Graph>
static
bool
go_four_chains()
{
    Graph             graph;
    bool              good[4] = { true,
                                  true,
                                  true,
                                  true };
    std::vector<std::thread> threads;

    for (int at = 0; at < 4; ++at)
    {
        threads.push_back(std::thread(&go_chain<Graph>,
                                      &graph,
                                      300,
                                      &good[at]));
    }

    for (std::size_t at = 0u; at < threads.size(); ++at)
    {
        threads[at].join();
    }

    return ( (good[0])                        &&
             (good[1])                        &&
             (good[2])                        &&
             (good[3])                        &&
             (graph.vertex_count() == 1200u)  &&
             (graph.edge_count() == 1196u) );
}
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
tests_graph_option_kinds
  A kind fixed in the type.
  Tests the following:
  - the kind fixed is kept, normalized, and its queries answer it
  - a fixed kind refuses as the same kind made with flags does
  - from C++11, each kind by name is the kind it says
*/
bool
tests_graph_option_kinds()
{
    typedef DGraph<int,
                   int,
                   std::allocator<char>,
                   DGraphKind<DGraphFlag::undirected> > simple_type;
    typedef DGraph<int,
                   int,
                   std::allocator<char>,
                   DGraphKind<(DGraphFlag::undirected | DGraphFlag::acyclic |
                               DGraphFlag::parallel | DGraphFlag::loops)> >
        forest_type;

    const unsigned int undirected =
        static_cast<unsigned int>(DGraphFlag::undirected);
    const unsigned int parallel   =
        static_cast<unsigned int>(DGraphFlag::parallel);
    const unsigned int loops      =
        static_cast<unsigned int>(DGraphFlag::loops);
    const unsigned int acyclic    =
        static_cast<unsigned int>(DGraphFlag::acyclic);
    simple_type        simple;
    const forest_type  forest;

    D_TEST_REQUIRE( (simple_type::fixes_kind()) &&
                    (!DGraph<int>::fixes_kind()) );
    D_TEST_REQUIRE( (simple.flags() == undirected)     &&
                    (!simple.is_directed())            &&
                    (!simple.allows_parallel_edges())  &&
                    (!simple.allows_self_loops())      &&
                    (!simple.keeps_acyclic()) );
    D_TEST_REQUIRE( (forest.flags() == (undirected | acyclic))  &&
                    (forest.keeps_acyclic())                    &&
                    (!forest.allows_parallel_edges()) );

    const DGraphVertexId a = *simple.add_vertex(1);
    const DGraphVertexId b = *simple.add_vertex(2);

    D_TEST_REQUIRE(go_refused(simple.add_edge(a,
                                              a),
                              DGraphError::self_loop));
    D_TEST_REQUIRE(simple.add_edge(a,
                                   b).has_value());
    D_TEST_REQUIRE(go_refused(simple.add_edge(b,
                                              a),
                              DGraphError::duplicate));

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_TEST_REQUIRE(DDigraph<>().flags() == 0u);
    D_TEST_REQUIRE(DSimpleGraph<>().flags() == undirected);
    D_TEST_REQUIRE(DMultidigraph<>().flags() == parallel);
    D_TEST_REQUIRE(DMultigraph<>().flags() == (undirected | parallel));
    D_TEST_REQUIRE(DPseudograph<>().flags() == (undirected | loops));
    D_TEST_REQUIRE(DMultipseudograph<>().flags() ==
                   (undirected | parallel | loops));
    D_TEST_REQUIRE(DDag<>().flags() == acyclic);
    D_TEST_REQUIRE(DForest<>().flags() == (undirected | acyclic));
    D_TEST_REQUIRE(DTreeGraph<int>().flags() == (undirected | acyclic));
    D_TEST_REQUIRE( (DWeightedGraph<>().flags() == undirected) &&
                    (DWeightedDigraph<float>().flags() == 0u) );

    DWeightedGraph<>           roads;
    DLabeledGraph<>            labels;
    DPropertyGraph<char, long> both;
    const DGraphVertexId       ames  = *roads.add_vertex();
    const DGraphVertexId       boone = *roads.add_vertex();

    D_TEST_REQUIRE(roads.edge(*roads.add_edge(ames,
                                              boone,
                                              25.5)) == 25.5);
    D_TEST_REQUIRE(labels.add_edge(*labels.add_vertex(),
                                   *labels.add_vertex(),
                                   std::size_t(7u)).has_value());
    D_TEST_REQUIRE(both.vertex(*both.add_vertex('x')) == 'x');
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    return true;
}

/*
tests_graph_option_property
  The graph's own value.
  Tests the following:
  - it starts default, and property() reads and writes it
  - a copy, a copy assignment and a swap carry it; from C++11 a move does
*/
bool
tests_graph_option_property()
{
    typedef DGraph<int,
                   int,
                   std::allocator<char>,
                   DGoNamed> named_type;

    named_type graph;

    D_TEST_REQUIRE(graph.property().empty());

    graph.property() = "roads";
    (void)graph.add_vertex(1);

    const named_type copy(graph);
    named_type       other;

    other.property() = "rivers";

    D_TEST_REQUIRE( (copy.property() == "roads") &&
                    (copy.vertex_count() == 1u) );

    other.swap(graph);

    D_TEST_REQUIRE( (other.property() == "roads")   &&
                    (graph.property() == "rivers")  &&
                    (other.vertex_count() == 1u)    &&
                    (graph.empty()) );

    graph = copy;

    D_TEST_REQUIRE(graph.property() == "roads");

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    named_type taken(std::move(other));

    D_TEST_REQUIRE( (taken.property() == "roads")  &&
                    (taken.vertex_count() == 1u)   &&
                    (other.empty()) );
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    return true;
}

/*
tests_graph_option_index_type
  The width of the indices.
  Tests the following:
  - 8-bit indices cap a pool at 254 slots, and the 255th vertex is refused
  - a slot whose 8-bit generations are spent retires, and no handle repeats
  - a graph of 16-bit indices is searched as any other
*/
bool
tests_graph_option_index_type()
{
    typedef DGraph<int,
                   int,
                   std::allocator<char>,
                   DGoTiny>   tiny_type;
    typedef DGraph<int,
                   int,
                   std::allocator<char>,
                   DGoNarrow> narrow_type;

    tiny_type graph;

    D_TEST_REQUIRE( (tiny_type::max_vertex_count() == 254u)  &&
                    (tiny_type::max_edge_count() == 254u)    &&
                    (narrow_type::max_vertex_count() == 65534u) );

    for (int at = 0; at < 254; ++at)
    {
        D_TEST_REQUIRE(graph.add_vertex(at).has_value());
    }

    D_TEST_REQUIRE(go_refused(graph.add_vertex(254),
                              DGraphError::full));
    D_TEST_REQUIRE(go_refused(graph.reserve(255u,
                                            0u),
                              DGraphError::full));

    tiny_type                reused;
    std::set<DGraphVertexId> seen;

    // one slot again and again: 255 generations, then a fresh slot
    for (int at = 0; at < 300; ++at)
    {
        const DGraphVertexId made = *reused.add_vertex(at);

        D_TEST_REQUIRE(seen.insert(made).second);
        D_TEST_REQUIRE(reused.remove_vertex(made));
        D_TEST_REQUIRE(!reused.contains(made));
    }

    D_TEST_REQUIRE(reused.vertex_bound() == 2u);

    narrow_type    chain;
    DGraphVertexId v[5];

    for (int at = 0; at < 5; ++at)
    {
        v[at] = *chain.add_vertex(at);
    }

    for (int at = 0; at < 4; ++at)
    {
        D_TEST_REQUIRE(chain.add_edge(v[at],
                                      v[at + 1],
                                      at).has_value());
    }

    D_TEST_REQUIRE(*graph_is_reachable(chain,
                                       v[0],
                                       v[4],
                                       DGraphDirection::out));
    D_TEST_REQUIRE(!*graph_is_reachable(chain,
                                        v[4],
                                        v[0],
                                        DGraphDirection::out));

    const re_std::expected<DGraphPaths<std::size_t>,
                           DGraphError::value> paths =
        graph_paths_bfs(chain,
                        v[0],
                        DGraphDirection::out);

    D_TEST_REQUIRE( (paths.has_value()) &&
                    (*paths->distance(v[4]) == 4u) );

    return true;
}

/*
tests_graph_option_bounds
  The bounds.
  Tests the following:
  - a bound on vertices refuses one more, and a reserve past it
  - a bound on parallel edges refuses one more each way, directed, and
    between the pair, undirected; a reconnect onto a full pair too
  - a bound on depth refuses an edge that makes a path too long, above or
    below it, and a reconnect that would
  - from C++11, the bounds' intervals
*/
bool
tests_graph_option_bounds()
{
    typedef DGraph<int, int, std::allocator<char>, DGoBounded>   few_type;
    typedef DGraph<int, int, std::allocator<char>, DGoTwice>     twice_type;
    typedef DGraph<int, int, std::allocator<char>, DGoTwiceBoth> both_type;
    typedef DGraph<int, int, std::allocator<char>, DGoDeep>      deep_type;
    typedef DGraph<int,
                   int,
                   std::allocator<char>,
                   DGoShallowForest> shallow_type;

    few_type few;

    D_TEST_REQUIRE(few_type::max_vertex_count() == 3u);
    D_TEST_REQUIRE(go_refused(few.reserve(4u,
                                          10u),
                              DGraphError::full));
    D_TEST_REQUIRE(few.reserve(3u,
                               10u).has_value());

    const DGraphVertexId f = *few.add_vertex(1);

    (void)few.add_vertex(2);
    (void)few.add_vertex(3);
    D_TEST_REQUIRE(go_refused(few.add_vertex(4),
                              DGraphError::full));
    D_TEST_REQUIRE(few.remove_vertex(f));
    D_TEST_REQUIRE(few.add_vertex(4).has_value());

    twice_type           twice;
    const DGraphVertexId a = *twice.add_vertex(1);
    const DGraphVertexId b = *twice.add_vertex(2);

    D_TEST_REQUIRE(twice_type::max_parallel_edges() == 2u);
    D_TEST_REQUIRE( (twice.add_edge(a,
                                    b).has_value()) &&
                    (twice.add_edge(a,
                                    b).has_value()) );
    D_TEST_REQUIRE(go_refused(twice.add_edge(a,
                                             b),
                              DGraphError::duplicate));

    const DGraphEdgeId back = *twice.add_edge(b,
                                              a);

    D_TEST_REQUIRE(twice.count_edges(a,
                                     b) == 2u);
    D_TEST_REQUIRE(go_refused(twice.reverse_edge(back),
                              DGraphError::duplicate));
    D_TEST_REQUIRE(twice.source(back) == b);

    both_type            both;
    const DGraphVertexId c = *both.add_vertex(1);
    const DGraphVertexId d = *both.add_vertex(2);

    D_TEST_REQUIRE( (both.add_edge(c,
                                   d).has_value()) &&
                    (both.add_edge(d,
                                   c).has_value()) );
    D_TEST_REQUIRE(go_refused(both.add_edge(c,
                                            d),
                              DGraphError::duplicate));

    deep_type            deep;
    DGraphVertexId       v[6];

    for (int at = 0; at < 6; ++at)
    {
        v[at] = *deep.add_vertex(at);
    }

    D_TEST_REQUIRE(deep_type::max_depth() == 2u);
    D_TEST_REQUIRE( (deep.add_edge(v[0],
                                   v[1]).has_value()) &&
                    (deep.add_edge(v[1],
                                   v[2]).has_value()) );
    D_TEST_REQUIRE(go_refused(deep.add_edge(v[2],
                                            v[3]),
                              DGraphError::too_deep));
    D_TEST_REQUIRE(go_refused(deep.add_edge(v[4],
                                            v[0]),
                              DGraphError::too_deep));
    D_TEST_REQUIRE(deep.add_edge(v[4],
                                 v[3]).has_value());
    D_TEST_REQUIRE(deep.add_edge(v[1],
                                 v[3]).has_value());

    const DGraphEdgeId moved = deep.find_edge(v[4],
                                              v[3]);

    // 0 > 1 > 2 > 4 would be three edges long; 5 > 3 is one more parent
    D_TEST_REQUIRE(go_refused(deep.reconnect_edge(moved,
                                                  v[2],
                                                  v[4]),
                              DGraphError::too_deep));
    D_TEST_REQUIRE(deep.source(moved) == v[4]);
    D_TEST_REQUIRE(deep.reconnect_edge(moved,
                                       v[5],
                                       v[3]).has_value());
    D_TEST_REQUIRE( (*deep.depth(v[2]) == 2u) &&
                    (*deep.depth(v[3]) == 2u) );

    shallow_type         shallow;
    const DGraphVertexId r = *shallow.add_vertex(1);
    const DGraphVertexId x = *shallow.add_vertex(2);
    const DGraphVertexId y = *shallow.add_vertex(3);

    D_TEST_REQUIRE(shallow.add_edge(r,
                                    x).has_value());
    D_TEST_REQUIRE(go_refused(shallow.add_edge(x,
                                               y),
                              DGraphError::too_deep));
    D_TEST_REQUIRE(shallow.add_edge(y,
                                    x).has_value());

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    D_TEST_REQUIRE( (few_type::size_interval::upper_bound == 3u) &&
                    (few_type::size_interval::lower_bound == 0u) );
    D_TEST_REQUIRE(twice_type::multiplicity_interval::upper_bound == 2u);
    D_TEST_REQUIRE(DSimpleGraph<>::multiplicity_interval::upper_bound == 1u);
    D_TEST_REQUIRE(DGraph<>::multiplicity_interval::upper_bound ==
                   DGraph<>::max_edge_count());
    D_TEST_REQUIRE(deep_type::depth_interval::upper_bound == 2u);
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    return true;
}

/*
tests_graph_option_tree
  The tree calls.
  Tests the following:
  - on a DAG: root, a vertex's root, parent, children in order, depth as
    the longest path, depth_from, and what each says of a handle that names
    nothing, or of no path
  - on a forest, each edge runs from the end it was added from
  - on a graph with a cycle, depth refuses and the cycle's root is none;
    a self-loop is no child
*/
bool
tests_graph_option_tree()
{
    DGraph<int,
           int,
           std::allocator<char>,
           DGraphKind<DGraphFlag::acyclic> > dag;
    DGraphVertexId                           v[6];

    for (int at = 0; at < 6; ++at)
    {
        v[at] = *dag.add_vertex(at);
    }

    // 0 -> 1, 0 -> 2, 1 -> 3, 2 -> 3, 3 -> 4; 5 alone
    D_TEST_REQUIRE( (dag.add_edge(v[0],
                                  v[1]).has_value())  &&
                    (dag.add_edge(v[0],
                                  v[2]).has_value())  &&
                    (dag.add_edge(v[1],
                                  v[3]).has_value())  &&
                    (dag.add_edge(v[2],
                                  v[3]).has_value())  &&
                    (dag.add_edge(v[3],
                                  v[4]).has_value()) );
    D_TEST_REQUIRE(dag.root() == v[0]);
    D_TEST_REQUIRE( (dag.root(v[4]) == v[0])  &&
                    (dag.root(v[5]) == v[5])  &&
                    (dag.root(DGraphVertexId()).is_none()) );
    D_TEST_REQUIRE( (dag.parent(v[3]) == v[1])    &&
                    (dag.parent(v[0]).is_none())  &&
                    (dag.parent(DGraphVertexId(77u,
                                               1u)).is_none()) );

    const std::vector<DGraphVertexId> below = go_children(dag,
                                                          v[0]);

    D_TEST_REQUIRE( (below.size() == 2u)  &&
                    (below[0] == v[1])    &&
                    (below[1] == v[2]) );
    D_TEST_REQUIRE( (go_children(dag,
                                 v[4]).empty()) &&
                    (go_children(dag,
                                 DGraphVertexId()).empty()) );
    D_TEST_REQUIRE( (*dag.depth(v[0]) == 0u)  &&
                    (*dag.depth(v[3]) == 2u)  &&
                    (*dag.depth(v[4]) == 3u)  &&
                    (*dag.depth(v[5]) == 0u) );
    D_TEST_REQUIRE(go_refused(dag.depth(DGraphVertexId()),
                              DGraphError::invalid_handle));
    D_TEST_REQUIRE( (*dag.depth_from(v[4],
                                     v[0]) == 3u)  &&
                    (*dag.depth_from(v[3],
                                     v[3]) == 0u)  &&
                    (*dag.depth_from(v[4],
                                     v[2]) == 2u) );
    D_TEST_REQUIRE(go_refused(dag.depth_from(v[0],
                                             v[4]),
                              DGraphError::unreached));
    D_TEST_REQUIRE(go_refused(dag.depth_from(v[0],
                                             DGraphVertexId()),
                              DGraphError::invalid_handle));

    // its first parent gone, a vertex's parent is the next
    D_TEST_REQUIRE(dag.remove_edge(dag.find_edge(v[1],
                                                 v[3])));
    D_TEST_REQUIRE( (dag.parent(v[3]) == v[2]) &&
                    (*dag.depth(v[4]) == 3u) );

    DGraph<int,
           int,
           std::allocator<char>,
           DGraphKind<(DGraphFlag::undirected | DGraphFlag::acyclic)> >
                         forest;
    const DGraphVertexId r = *forest.add_vertex(1);
    const DGraphVertexId x = *forest.add_vertex(2);
    const DGraphVertexId y = *forest.add_vertex(3);

    D_TEST_REQUIRE( (forest.add_edge(r,
                                     x).has_value()) &&
                    (forest.add_edge(x,
                                     y).has_value()) );
    D_TEST_REQUIRE( (forest.parent(y) == x)  &&
                    (forest.root(y) == r)    &&
                    (forest.root() == r)     &&
                    (*forest.depth(y) == 2u) );
    D_TEST_REQUIRE(go_refused(forest.add_edge(y,
                                              r),
                              DGraphError::cycle));

    DGraph<int, int>     loop(static_cast<unsigned int>(DGraphFlag::loops));
    const DGraphVertexId a = *loop.add_vertex(1);
    const DGraphVertexId b = *loop.add_vertex(2);
    const DGraphVertexId c = *loop.add_vertex(3);

    D_TEST_REQUIRE( (loop.add_edge(a,
                                   a).has_value())  &&
                    (loop.add_edge(a,
                                   b).has_value())  &&
                    (loop.add_edge(b,
                                   a).has_value()) );

    const std::vector<DGraphVertexId> from_a = go_children(loop,
                                                           a);

    D_TEST_REQUIRE( (from_a.size() == 1u) &&
                    (from_a[0] == b) );
    D_TEST_REQUIRE(go_refused(loop.depth(a),
                              DGraphError::cycle));
    D_TEST_REQUIRE( (loop.root(a).is_none())  &&
                    (loop.parent(a) == b)     &&
                    (loop.root() == c) );

    return true;
}

/*
tests_graph_option_index
  The sorted adjacency index.
  Tests the following:
  - over random runs of additions, removals, moves, turns, copies and
    clears, an indexed graph refuses and finds exactly as one without the
    index does: directed and undirected, simple and with parallel edges and
    self-loops, over 32-bit and 8-bit indices
  - a move from C++11 carries the index
*/
bool
tests_graph_option_index()
{
    typedef DGraph<int, int>                                       plain_type;
    typedef DGraph<int, int, std::allocator<char>, DGoIndexed>     indexed_type;
    typedef DGraph<int, int, std::allocator<char>, DGoTiny>        tiny_type;
    typedef DGraph<int, int, std::allocator<char>, DGoIndexedTiny> both_type;

    const unsigned int undirected =
        static_cast<unsigned int>(DGraphFlag::undirected);
    const unsigned int parallel   =
        static_cast<unsigned int>(DGraphFlag::parallel);
    const unsigned int loops      =
        static_cast<unsigned int>(DGraphFlag::loops);

    D_TEST_REQUIRE((go_index_run<plain_type, indexed_type>(0u,
                                                           11UL)));
    D_TEST_REQUIRE((go_index_run<plain_type, indexed_type>(parallel | loops,
                                                           23UL)));
    D_TEST_REQUIRE((go_index_run<plain_type, indexed_type>(undirected,
                                                           37UL)));
    D_TEST_REQUIRE(
        (go_index_run<plain_type, indexed_type>(undirected | parallel | loops,
                                                41UL)));
    D_TEST_REQUIRE(
        (go_index_run<tiny_type, both_type>(undirected | parallel | loops,
                                            53UL)));
    D_TEST_REQUIRE((go_index_run<tiny_type, both_type>(parallel | loops,
                                                       67UL)));

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    indexed_type         graph;
    const DGraphVertexId a = *graph.add_vertex(1);
    const DGraphVertexId b = *graph.add_vertex(2);
    const DGraphEdgeId   e = *graph.add_edge(a,
                                             b);
    indexed_type         taken(std::move(graph));

    D_TEST_REQUIRE( (taken.find_edge(a,
                                     b) == e)             &&
                    (go_refused(taken.add_edge(a,
                                               b),
                                DGraphError::duplicate))  &&
                    (!graph.has_edge(a,
                                     b)) );
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    return true;
}

/*
tests_graph_option_lock
  The lock.
  Tests the following:
  - under a policy that counts its holders, every call takes the lock, and
    none takes it while it holds it: the steps, ranges, tree calls, copies,
    swaps and a search included
  - from C++11, four threads add to one graph at once under the exclusive
    policy, and from C++17 under the shared one, and every addition lands
*/
bool
tests_graph_option_lock()
{
    typedef DGraph<int, int, std::allocator<char>, DGoChecked> checked_type;

    const long     before = go_tally().m_taken;
    checked_type   graph;
    DGraphVertexId v[4];

    go_tally().m_faults = 0L;

    for (int at = 0; at < 4; ++at)
    {
        v[at] = *graph.add_vertex(at);
    }

    const DGraphEdgeId e = *graph.add_edge(v[0],
                                           v[1],
                                           5);

    (void)graph.add_edge(v[1],
                         v[2],
                         6);
    (void)graph.add_edge(v[0],
                         v[2],
                         7);
    (void)graph.find_edge(v[0],
                          v[1]);
    (void)graph.has_edge(v[0],
                         v[1]);
    (void)graph.count_edges(v[0],
                            v[1]);
    (void)graph.reconnect_edge(e,
                               v[0],
                               v[3]);
    (void)graph.reverse_edge(e);
    (void)graph.flags();
    (void)graph.is_directed();
    (void)graph.vertex(v[0]);
    (void)graph.edge(e);
    (void)graph.vertex_data(v[1]);
    (void)graph.edge_data(e);
    (void)graph.out_degree(v[0]);
    (void)graph.in_degree(v[0]);
    (void)graph.degree(v[0]);
    (void)graph.source(e);
    (void)graph.target(e);
    (void)graph.opposite(e,
                         v[0]);
    (void)graph.vertex_of_index(0u);
    (void)graph.edge_of_index(0u);
    (void)graph.get_allocator();
    (void)graph.root();
    (void)graph.root(v[2]);
    (void)graph.parent(v[2]);
    (void)graph.depth(v[2]);
    (void)graph.depth_from(v[2],
                           v[0]);
    (void)go_children(graph,
                      v[0]);
    (void)go_vertices(graph);
    (void)go_edges(graph);
    (void)graph.vertices().empty();
    (void)graph.edges().empty();
    (void)graph.out_edges(v[0]).empty();
    (void)graph.in_edges(v[0]).empty();
    (void)graph.incident_edges(v[0]).empty();
    (void)graph.last_vertex();
    (void)graph.prev_vertex(v[1]);
    (void)graph.last_edge();
    (void)graph.prev_edge(e);
    (void)graph.first_in_edge(v[2]);
    (void)graph.first_incident_edge(v[2]);
    (void)*graph_is_reachable(graph,
                              v[0],
                              v[2],
                              DGraphDirection::out);

    checked_type copy(graph);
    checked_type other;

    other = copy;
    other.swap(graph);
    graph.swap(graph);
    (void)graph.reserve(10u,
                        10u);
    (void)graph.remove_edge(e);
    (void)graph.remove_vertex(v[3]);
    graph.clear();

    D_TEST_REQUIRE(go_tally().m_faults == 0L);
    D_TEST_REQUIRE((go_tally().m_taken - before) > 50L);

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    struct exclusive_options
        : public DGraphDefaultOptions
    {
        typedef DExclusiveLockPolicy lock_policy;
    };

    D_TEST_REQUIRE((go_four_chains<DGraph<int,
                                          int,
                                          std::allocator<char>,
                                          exclusive_options> >()));
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if D_ENV_LANG_IS_CPP17_OR_HIGHER
    struct shared_options
        : public DGraphDefaultOptions
    {
        typedef DSharedLockPolicy lock_policy;
        typedef DGraphSortedIndex adjacency_index;
    };

    D_TEST_REQUIRE((go_four_chains<DGraph<int,
                                          int,
                                          std::allocator<char>,
                                          shared_options> >()));
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

    return true;
}

NS_END  // testing
NS_END  // djinterp
