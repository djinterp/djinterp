/*******************************************************************************
* djinterp [container]                                     graph_tests_graph.cpp
*
* The C++ graph suite, block "graph": DGraph's handles, as values and as keys;
* its kinds; its vertices and edges and the refusals each kind makes; moving
* and turning edges; its walks; the lifetime of the values it holds, through
* copies and moves; its exception safety; its allocators; a graph of
* structure alone; and emplacing.
*
*
* requires:  C++98 <--> C++20
* path:      /tests/djinterp/cpp/container/graph/graph_tests_graph.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.30
*******************************************************************************/

#include "./graph_tests.hpp"  // corresponding header

// std
#include <cstddef>  // std::size_t, std::ptrdiff_t
#include <new>      // ::operator new, ::operator delete, placement new
#include <vector>   // std::vector
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <functional>     // std::hash
    #include <string>         // std::string
    #include <unordered_set>  // std::unordered_set
    #include <utility>        // std::move
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
// djinterp
#include "../../../../../inc/djinterp/cpp/container/graph/graph.hpp"  // DGraph
#include "../../../../../inc/djinterp/env/cpp/env_cpp98.h"  // D_ENV_CPP98_*
// re_std
#include "../../../../../inc/re_std/cpp/expected/expected.hpp"  // re_std::expected


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  FIXTURES
//==============================================================================

// DGtTally
//   struct: what DGtCounted counts: the values alive, the copies made, and
// the copy, counting from 1, that is to throw (0 for none).
struct DGtTally
{
    int m_live;
    int m_copies;
    int m_throw_at;
};

#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
/**
 * @brief Throws a value where its copy is the one a tally fails.
 *
 * @param[in] _tally  the tally, its copy count already raised.
 * @param[in] _value  the value to throw.
 */
static
void
gt_fail_copy(
    const DGtTally& _tally,
    int             _value
)
{
    if (_tally.m_copies == _tally.m_throw_at)
    {
        throw _value;
    }

    return;
}
#else
/**
 * @brief Fails no copy: exceptions are off.
 *
 * @param[in] _tally  the tally; unread.
 * @param[in] _value  the value; unread.
 */
static
void
gt_fail_copy(
    const DGtTally& _tally,
    int             _value
)
{
    (void)_tally;
    (void)_value;

    return;
}
#endif  // D_ENV_CPP98_HAS_EXCEPTION

// DGtCounted
//   struct: a value that counts itself alive in a tally, and whose chosen
// copy throws where exceptions are on.
struct DGtCounted
{
    /**
     * @brief Makes a value counted nowhere.
     */
    DGtCounted()
        : m_tally(D_NULLPTR),
          m_value(0)
    {}

    /**
     * @brief Makes a value counted in a tally.
     *
     * @param[in,out] _tally  the tally.
     * @param[in]     _value  the value.
     */
    DGtCounted(
        DGtTally* _tally,
        int       _value
    )
        : m_tally(_tally),
          m_value(_value)
    {
        // a counted value is alive from here
        if (m_tally)
        {
            m_tally->m_live += 1;
        }
    }

    /**
     * @brief Copies a value, counting the copy; the chosen copy throws, and
     *        then never lives.
     *
     * @param[in] _other  the value.
     */
    DGtCounted(
        const DGtCounted& _other
    )
        : m_tally(_other.m_tally),
          m_value(_other.m_value)
    {
        // the copy is counted, and may be the one that throws
        if (m_tally)
        {
            m_tally->m_copies += 1;
            gt_fail_copy(*m_tally,
                         m_value);
            m_tally->m_live += 1;
        }
    }

    /**
     * @brief Counts the value dead.
     */
    ~DGtCounted()
    {
        // a counted value is gone from here
        if (m_tally)
        {
            m_tally->m_live -= 1;
        }
    }

    /**
     * @brief Takes another value's tally and value; the count of the living
     *        is unchanged.
     *
     * @param[in] _other  the value.
     * @return this value.
     */
    DGtCounted& operator=(
        const DGtCounted& _other
    )
    {
        // the tally each belongs to keeps its count
        if (m_tally)
        {
            m_tally->m_live -= 1;
        }

        m_tally = _other.m_tally;
        m_value = _other.m_value;

        if (m_tally)
        {
            m_tally->m_live += 1;
        }

        return *this;
    }

    DGtTally* m_tally;
    int       m_value;
};

// DGtArena
//   struct: what a DGtAllocator counts: the blocks it has given and not yet
// taken back, and every block it has given.
struct DGtArena
{
    long m_live;
    long m_given;
};

// DGtAllocator
//   class: an allocator with state: the arena it counts in. Two compare equal
// where they count in the same arena.
template<typename Type>
class DGtAllocator
{
public:
    // value_type
    //   type: what it allocates.
    typedef Type value_type;

    // pointer
    //   type: a pointer to one.
    typedef Type* pointer;

    // const_pointer
    //   type: a pointer to one, to read.
    typedef const Type* const_pointer;

    // reference
    //   type: a reference to one.
    typedef Type& reference;

    // const_reference
    //   type: a reference to one, to read.
    typedef const Type& const_reference;

    // size_type
    //   type: counts.
    typedef std::size_t size_type;

    // difference_type
    //   type: distances.
    typedef std::ptrdiff_t difference_type;

    // rebind
    //   struct: the allocator for another type, in the same arena.
    template<typename Other>
    struct rebind
    {
        typedef DGtAllocator<Other> other;
    };

    /**
     * @brief Makes an allocator that counts nowhere.
     */
    DGtAllocator() D_NOEXCEPT
        : m_arena(D_NULLPTR)
    {}

    /**
     * @brief Makes an allocator that counts in an arena.
     *
     * @param[in,out] _arena  the arena.
     */
    explicit
    DGtAllocator(
        DGtArena* _arena
    ) D_NOEXCEPT
        : m_arena(_arena)
    {}

    /**
     * @brief Makes an allocator for this type from one for another, in the
     *        same arena.
     *
     * @param[in] _other  the allocator.
     */
    template<typename Other>
    DGtAllocator(
        const DGtAllocator<Other>& _other
    ) D_NOEXCEPT
        : m_arena(_other.arena())
    {}

    /**
     * @brief Allocates room for a number of values, counting the block.
     *
     * @param[in] _count  the values.
     * @return the room.
     */
    pointer allocate(
        size_type _count
    )
    {
        // the block is counted in the arena
        if (m_arena)
        {
            m_arena->m_live  += 1;
            m_arena->m_given += 1;
        }

        return static_cast<pointer>(::operator new(_count * sizeof(Type)));
    }

    /**
     * @brief Takes back a block, counting it.
     *
     * @param[in] _block  the block.
     * @param[in] _count  its values.
     */
    void deallocate(
        pointer   _block,
        size_type _count
    ) D_NOEXCEPT
    {
        (void)_count;

        // the block leaves the arena's count
        if (m_arena)
        {
            m_arena->m_live -= 1;
        }

        ::operator delete(static_cast<void*>(_block));

        return;
    }

#if !D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Constructs a value as a copy, as C++98's allocator does.
     *
     * @param[in] _at     where.
     * @param[in] _value  the value.
     */
    void construct(
        pointer         _at,
        const_reference _value
    )
    {
        ::new (static_cast<void*>(_at)) Type(_value);

        return;
    }

    /**
     * @brief Destroys a value, as C++98's allocator does.
     *
     * @param[in] _at  where.
     */
    void destroy(
        pointer _at
    )
    {
        _at->~Type();

        return;
    }

    /**
     * @brief The most values an allocation could hold.
     *
     * @return the count.
     */
    size_type max_size() const D_NOEXCEPT
    {
        return (static_cast<size_type>(-1) / sizeof(Type));
    }
#endif  // !D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief The arena it counts in.
     *
     * @return the arena; NULL for none.
     */
    DGtArena* arena() const D_NOEXCEPT
    {
        return m_arena;
    }

private:
    DGtArena* m_arena;
};

/**
 * @brief Whether two allocators count in the same arena.
 *
 * @param[in] _first   one allocator.
 * @param[in] _second  the other.
 * @return `true` if they do.
 */
template<typename First,
         typename Second>
static
bool
operator==(
    const DGtAllocator<First>&  _first,
    const DGtAllocator<Second>& _second
) D_NOEXCEPT
{
    return (_first.arena() == _second.arena());
}

/**
 * @brief Whether two allocators count in different arenas.
 *
 * @param[in] _first   one allocator.
 * @param[in] _second  the other.
 * @return `true` if they do.
 */
template<typename First,
         typename Second>
static
bool
operator!=(
    const DGtAllocator<First>&  _first,
    const DGtAllocator<Second>& _second
) D_NOEXCEPT
{
    return !(_first == _second);
}

// DGtGraph
//   type: the graph most tests use: int vertices and int edges.
typedef DGraph<int, int> DGtGraph;

// DGtCountedGraph
//   type: a graph of counted values.
typedef DGraph<DGtCounted, DGtCounted> DGtCountedGraph;

// DGtArenaGraph
//   type: a graph of counted values, allocating from an arena.
typedef DGraph<DGtCounted, DGtCounted, DGtAllocator<char> > DGtArenaGraph;

/**
 * @brief Whether a vertex's value is 8: a test find_vertex takes.
 *
 * @param[in] _vertex  the vertex; unread.
 * @param[in] _value   its value.
 * @return `true` if it is 8.
 */
static
bool
gt_is_eight(
    DGraphVertexId _vertex,
    const int&     _value
)
{
    (void)_vertex;

    return (_value == 8);
}

/**
 * @brief Whether an edge's value is 'b': a label find_out_edge follows.
 *
 * @param[in] _edge   the edge; unread.
 * @param[in] _value  its label.
 * @return `true` if it is 'b'.
 */
static
bool
gt_is_b(
    DGraphEdgeId _edge,
    const int&   _value
)
{
    (void)_edge;

    return (_value == 'b');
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
tests_graph_handles
  The handles.
  Tests the following:
  - a default handle names nothing; a made one carries its slot and
    generation
  - equality and order compare slot, then generation
*/
bool
tests_graph_handles()
{
    const DGraphVertexId none;
    const DGraphVertexId a(3u,
                           1u);
    const DGraphVertexId b(3u,
                           2u);
    const DGraphVertexId c(4u,
                           1u);

    D_TEST_REQUIRE(none.is_none());
    D_TEST_REQUIRE( (none.index() == 0u) &&
                    (none.generation() == 0u) );
    D_TEST_REQUIRE( (!a.is_none())     &&
                    (a.index() == 3u)  &&
                    (a.generation() == 1u) );
    D_TEST_REQUIRE( (a == a)  &&
                    (a != b)  &&
                    (!(a != a)) );
    D_TEST_REQUIRE( (a < b)  &&
                    (b < c)  &&
                    (!(b < a)) );

    return true;
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
/*
tests_graph_hash
  Handles as keys, from C++11.
  Tests the following:
  - std::hash gives a handle the same value each time
  - an unordered set keeps one entry for each handle, however often given
*/
bool
tests_graph_hash()
{
    const DGraphVertexId               a(3u,
                                         1u);
    const DGraphVertexId               b(3u,
                                         2u);
    std::unordered_set<DGraphVertexId> seen;

    D_TEST_REQUIRE(std::hash<DGraphVertexId>()(a) ==
                   std::hash<DGraphVertexId>()(a));
    seen.insert(a);
    seen.insert(b);
    seen.insert(a);
    D_TEST_REQUIRE( (seen.size() == 2u)    &&
                    (seen.count(a) == 1u)  &&
                    (seen.count(DGraphVertexId(4u,
                                               1u)) == 0u) );

    return true;
}
#else
/*
tests_graph_hash
  Handles as keys: skipped below C++11, which has neither std::hash nor an
  unordered container.
*/
bool
tests_graph_hash()
{
    D_TEST_SKIP("std::hash is from C++11");
}
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
tests_graph_kinds
  The kinds.
  Tests the following:
  - normalize_flags drops what is outside the mask, loops beside acyclic,
    and parallel beside acyclic and undirected together
  - a graph keeps the normalized kind, and its queries say what it is
*/
bool
tests_graph_kinds()
{
    const unsigned int undirected =
        static_cast<unsigned int>(DGraphFlag::undirected);
    const unsigned int parallel   =
        static_cast<unsigned int>(DGraphFlag::parallel);
    const unsigned int loops      =
        static_cast<unsigned int>(DGraphFlag::loops);
    const unsigned int acyclic    =
        static_cast<unsigned int>(DGraphFlag::acyclic);

    D_TEST_REQUIRE(DGtGraph::normalize_flags(0x30u | loops) == loops);
    D_TEST_REQUIRE(DGtGraph::normalize_flags(acyclic | loops) == acyclic);
    D_TEST_REQUIRE(DGtGraph::normalize_flags(acyclic | parallel) ==
                   (acyclic | parallel));
    D_TEST_REQUIRE(DGtGraph::normalize_flags(acyclic | undirected |
                                             parallel) ==
                   (acyclic | undirected));

    const DGtGraph directed;
    const DGtGraph forest(undirected | acyclic | parallel | loops);

    D_TEST_REQUIRE( (directed.is_directed())             &&
                    (!directed.allows_parallel_edges())  &&
                    (!directed.allows_self_loops())      &&
                    (!directed.keeps_acyclic()) );
    D_TEST_REQUIRE(forest.flags() == (undirected | acyclic));
    D_TEST_REQUIRE( (!forest.is_directed())            &&
                    (forest.keeps_acyclic())           &&
                    (!forest.allows_parallel_edges())  &&
                    (!forest.allows_self_loops()) );
    D_TEST_REQUIRE( (directed.empty())               &&
                    (directed.vertex_count() == 0u)  &&
                    (directed.edge_bound() == 0u) );

    return true;
}

/*
tests_graph_vertices
  Vertices.
  Tests the following:
  - a vertex carries a copy of its value, at an address that holds while
    hundreds more are added
  - removal takes its edges, says whether it removed, and its handle never
    names again, even once its slot is reused
  - vertex_of_index, degrees, and find_vertex
*/
bool
tests_graph_vertices()
{
    DGtGraph             graph(static_cast<unsigned int>(DGraphFlag::loops));
    const DGraphVertexId a     = *graph.add_vertex(5);
    const DGraphVertexId b     = *graph.add_vertex(8);
    const int*           where = graph.vertex_data(a);
    DGraphVertexId       last;

    D_TEST_REQUIRE( (where != D_NULLPTR) &&
                    (*where == 5) );
    D_TEST_REQUIRE(graph.vertex(b) == 8);

    // hundreds more, across many blocks
    for (int at = 0; at < 300; ++at)
    {
        last = *graph.add_vertex(at);
    }

    D_TEST_REQUIRE(graph.vertex_data(a) == where);
    D_TEST_REQUIRE( (graph.vertex_count() == 302u) &&
                    (graph.vertex_bound() == 302u) );
    D_TEST_REQUIRE(graph.find_vertex(gt_is_eight) == b);
    D_TEST_REQUIRE(graph.vertex_of_index(b.index()) == b);

    (void)graph.add_edge(a,
                         b);
    (void)graph.add_edge(b,
                         a);
    (void)graph.add_edge(a,
                         a);
    D_TEST_REQUIRE( (graph.out_degree(a) == 2u)  &&
                    (graph.in_degree(a) == 2u)   &&
                    (graph.degree(a) == 4u) );
    D_TEST_REQUIRE(graph.remove_vertex(a));
    D_TEST_REQUIRE( (graph.edge_count() == 0u) &&
                    (graph.degree(b) == 0u) );
    D_TEST_REQUIRE(!graph.remove_vertex(a));
    D_TEST_REQUIRE(!graph.contains(a));
    D_TEST_REQUIRE(graph.vertex_data(a) == D_NULLPTR);
    D_TEST_REQUIRE(graph.vertex_of_index(a.index()).is_none());

    // the freed slot comes back under a new generation, last in order
    const DGraphVertexId again = *graph.add_vertex(1);

    D_TEST_REQUIRE( (again.index() == a.index()) &&
                    (again.generation() != a.generation()) );
    D_TEST_REQUIRE(!graph.contains(a));
    D_TEST_REQUIRE(graph.last_vertex() == again);
    D_TEST_REQUIRE(graph.prev_vertex(again) == last);
    D_TEST_REQUIRE(graph.vertex_of_index(9999u).is_none());

    return true;
}

/*
tests_graph_edges
  Edges.
  Tests the following:
  - an edge keeps its endpoints, in the order given, and its value
  - each refusal: invalid_handle, self_loop, duplicate, cycle
  - find, has, count, opposite, find_out_edge, and removal
*/
bool
tests_graph_edges()
{
    DGtGraph             graph;
    const DGraphVertexId a = *graph.add_vertex(0);
    const DGraphVertexId b = *graph.add_vertex(1);
    const DGraphVertexId c = *graph.add_vertex(2);

    DGtGraph::edge_result e = graph.add_edge(a,
                                             b,
                                             'a');

    D_TEST_REQUIRE(e.has_value());
    D_TEST_REQUIRE( (graph.source(*e) == a)  &&
                    (graph.target(*e) == b)  &&
                    (graph.edge(*e) == 'a') );
    D_TEST_REQUIRE( (graph.opposite(*e,
                                    b) == a) &&
                    (graph.opposite(*e,
                                    c).is_none()) );
    D_TEST_REQUIRE(gt_refused(graph.add_edge(a,
                                             a),
                              DGraphError::self_loop));
    D_TEST_REQUIRE(gt_refused(graph.add_edge(a,
                                             b),
                              DGraphError::duplicate));
    D_TEST_REQUIRE(graph.add_edge(b,
                                  a).has_value());
    D_TEST_REQUIRE(graph.add_edge(a,
                                  c,
                                  'b').has_value());
    D_TEST_REQUIRE( (graph.find_edge(a,
                                     b) == *e)  &&
                    (graph.has_edge(b,
                                    a))         &&
                    (!graph.has_edge(c,
                                     a))        &&
                    (graph.count_edges(a,
                                       b) == 1u) );
    D_TEST_REQUIRE(graph.target(graph.find_out_edge(a,
                                                    gt_is_b)) == c);

    // a removed endpoint is no endpoint
    D_TEST_REQUIRE(graph.remove_vertex(c));
    D_TEST_REQUIRE(gt_refused(graph.add_edge(a,
                                             c),
                              DGraphError::invalid_handle));
    D_TEST_REQUIRE(graph.remove_edge(*e));
    D_TEST_REQUIRE( (!graph.remove_edge(*e))            &&
                    (!graph.contains(*e))               &&
                    (graph.edge_data(*e) == D_NULLPTR)  &&
                    (graph.source(*e).is_none()) );

    DGtGraph             dag(static_cast<unsigned int>(DGraphFlag::acyclic));
    const DGraphVertexId x = *dag.add_vertex(0);
    const DGraphVertexId y = *dag.add_vertex(1);
    const DGraphVertexId z = *dag.add_vertex(2);

    D_TEST_REQUIRE(dag.add_edge(x,
                                y).has_value());
    D_TEST_REQUIRE(dag.add_edge(y,
                                z).has_value());
    D_TEST_REQUIRE(gt_refused(dag.add_edge(z,
                                           x),
                              DGraphError::cycle));
    D_TEST_REQUIRE(gt_refused(dag.add_edge(z,
                                           z),
                              DGraphError::cycle));
    D_TEST_REQUIRE(dag.edge_count() == 2u);

    DGtGraph             forest(
                             static_cast<unsigned int>(DGraphFlag::undirected) |
                             static_cast<unsigned int>(DGraphFlag::acyclic));
    const DGraphVertexId p = *forest.add_vertex(0);
    const DGraphVertexId q = *forest.add_vertex(1);
    const DGraphVertexId r = *forest.add_vertex(2);

    D_TEST_REQUIRE(forest.add_edge(p,
                                   q).has_value());
    D_TEST_REQUIRE(forest.add_edge(r,
                                   q).has_value());
    D_TEST_REQUIRE(gt_refused(forest.add_edge(q,
                                              p),
                              DGraphError::duplicate));
    D_TEST_REQUIRE(gt_refused(forest.add_edge(p,
                                              r),
                              DGraphError::cycle));

    return true;
}

/*
tests_graph_reconnect
  Moving and turning edges.
  Tests the following:
  - reconnect keeps the handle and value, and leaves its own endpoints as
    they are
  - its refusals leave the graph unchanged
  - reverse turns a directed edge, refuses one whose turn closes a cycle,
    and refuses an undirected graph
*/
bool
tests_graph_reconnect()
{
    DGtGraph             graph(static_cast<unsigned int>(DGraphFlag::acyclic));
    const DGraphVertexId a  = *graph.add_vertex(0);
    const DGraphVertexId b  = *graph.add_vertex(1);
    const DGraphVertexId c  = *graph.add_vertex(2);
    const DGraphEdgeId   ab = *graph.add_edge(a,
                                              b,
                                              7);
    const DGraphEdgeId   bc = *graph.add_edge(b,
                                              c,
                                              8);

    D_TEST_REQUIRE(graph.reconnect_edge(ab,
                                        a,
                                        c).has_value());
    D_TEST_REQUIRE( (graph.source(ab) == a)  &&
                    (graph.target(ab) == c)  &&
                    (graph.edge(ab) == 7)    &&
                    (graph.in_degree(b) == 0u) );
    D_TEST_REQUIRE(graph.reconnect_edge(ab,
                                        a,
                                        c).has_value());
    D_TEST_REQUIRE(gt_refused(graph.reconnect_edge(ab,
                                                   b,
                                                   b),
                              DGraphError::cycle));
    D_TEST_REQUIRE(gt_refused(graph.reconnect_edge(ab,
                                                   b,
                                                   c),
                              DGraphError::duplicate));
    D_TEST_REQUIRE(gt_refused(graph.reconnect_edge(ab,
                                                   c,
                                                   b),
                              DGraphError::cycle));
    D_TEST_REQUIRE( (graph.source(ab) == a) &&
                    (graph.target(ab) == c) );

    // with a>b back, a reaches c two ways, and c>a would close a cycle
    D_TEST_REQUIRE(graph.add_edge(a,
                                  b).has_value());
    D_TEST_REQUIRE(gt_refused(graph.reverse_edge(ab),
                              DGraphError::cycle));
    D_TEST_REQUIRE(graph.reverse_edge(bc).has_value());
    D_TEST_REQUIRE(graph.source(bc) == c);
    D_TEST_REQUIRE(graph.remove_vertex(b));
    D_TEST_REQUIRE(gt_refused(graph.reconnect_edge(bc,
                                                   a,
                                                   c),
                              DGraphError::invalid_handle));
    D_TEST_REQUIRE(gt_refused(graph.reverse_edge(bc),
                              DGraphError::invalid_handle));

    DGtGraph             plain(
                             static_cast<unsigned int>(DGraphFlag::undirected));
    const DGraphVertexId p  = *plain.add_vertex(0);
    const DGraphVertexId q  = *plain.add_vertex(1);
    const DGraphEdgeId   pq = *plain.add_edge(p,
                                              q);

    D_TEST_REQUIRE(gt_refused(plain.reverse_edge(pq),
                              DGraphError::not_directed));
    D_TEST_REQUIRE(plain.reconnect_edge(pq,
                                        q,
                                        p).has_value());
    D_TEST_REQUIRE(plain.source(pq) == q);

    return true;
}

/*
tests_graph_walks
  Walks.
  Tests the following:
  - vertices() and edges() in the order added, past removals
  - out_edges and in_edges in a directed graph; incident_edges once each
  - in an undirected graph out- and in-walks give every edge at a vertex
    once, a self-loop once, then the edges it was given second
*/
bool
tests_graph_walks()
{
    DGtGraph             graph;
    const DGraphVertexId a = *graph.add_vertex(0);
    const DGraphVertexId b = *graph.add_vertex(1);
    const DGraphVertexId c = *graph.add_vertex(2);
    const DGraphEdgeId   e = *graph.add_edge(a,
                                             b);
    const DGraphEdgeId   f = *graph.add_edge(c,
                                             a);
    const DGraphEdgeId   g = *graph.add_edge(a,
                                             c);
    std::vector<int>     order;

    // the vertices, past a removal
    D_TEST_REQUIRE(graph.remove_vertex(b));

    for (DGtGraph::vertex_iterator at = graph.vertices().begin();
         at != graph.vertices().end();
         ++at)
    {
        order.push_back(graph.vertex(*at));
    }

    D_TEST_REQUIRE( (order.size() == 2u)  &&
                    (order[0] == 0)       &&
                    (order[1] == 2) );
    D_TEST_REQUIRE( (graph.first_edge() == f)       &&
                    (graph.next_edge(f) == g)       &&
                    (graph.next_edge(g).is_none())  &&
                    (graph.prev_edge(g) == f) );
    D_TEST_REQUIRE(!graph.contains(e));

    DGtGraph::incident_range out = graph.out_edges(a);
    DGtGraph::incident_iterator step = out.begin();

    D_TEST_REQUIRE( (*step == g) &&
                    (++step == out.end()) );
    D_TEST_REQUIRE( (*graph.in_edges(a).begin() == f) &&
                    (graph.in_edges(c).begin() != graph.in_edges(c).end()) );

    DGtGraph::incident_iterator both = graph.incident_edges(a).begin();

    D_TEST_REQUIRE(*both++ == g);
    D_TEST_REQUIRE( (*both == f) &&
                    (++both == graph.incident_edges(a).end()) );

    DGtGraph                  ring(
        static_cast<unsigned int>(DGraphFlag::undirected) |
        static_cast<unsigned int>(DGraphFlag::parallel) |
        static_cast<unsigned int>(DGraphFlag::loops));
    const DGraphVertexId      p  = *ring.add_vertex(0);
    const DGraphVertexId      q  = *ring.add_vertex(1);
    const DGraphEdgeId        qp = *ring.add_edge(q,
                                                  p);
    const DGraphEdgeId        pp = *ring.add_edge(p,
                                                  p);
    const DGraphEdgeId        pq = *ring.add_edge(p,
                                                  q);
    std::vector<DGraphEdgeId> seen;

    // every edge at p, once each, whichever walk
    for (DGtGraph::incident_iterator at = ring.in_edges(p).begin();
         at != ring.in_edges(p).end();
         ++at)
    {
        seen.push_back(*at);
    }

    D_TEST_REQUIRE( (seen.size() == 3u)  &&
                    (seen[0] == pp)      &&
                    (seen[1] == pq)      &&
                    (seen[2] == qp) );
    D_TEST_REQUIRE( (ring.out_degree(p) == 4u) &&
                    (ring.degree(p) == 4u) );
    D_TEST_REQUIRE(ring.next_out_edge(q,
                                      pp).is_none());

    // the walk a range-for makes: begin() to end(), each edge once
    const DGtGraph::edge_range edges = ring.edges();
    std::size_t                count = 0u;

    for (DGtGraph::edge_iterator at = edges.begin();
         at != edges.end();
         ++at)
    {
        count += (ring.contains(*at)) ? 1u : 0u;
    }

    D_TEST_REQUIRE(count == 3u);

    return true;
}

/*
tests_graph_lifetime
  The values' lifetimes, and copies.
  Tests the following:
  - every value made is destroyed: by removal, clear and the destructor
  - a copy keeps every handle and the order, its values copies; changing it
    leaves the source alone; assignment and swap exchange whole graphs
*/
bool
tests_graph_lifetime()
{
    DGtTally tally = { 0, 0, 0 };

    {
        DGtCountedGraph      graph(
            static_cast<unsigned int>(DGraphFlag::parallel));
        const DGraphVertexId a = *graph.add_vertex(DGtCounted(&tally,
                                                              1));
        const DGraphVertexId b = *graph.add_vertex(DGtCounted(&tally,
                                                              2));
        const DGraphVertexId c = *graph.add_vertex(DGtCounted(&tally,
                                                              3));
        const DGraphEdgeId   e = *graph.add_edge(a,
                                                 b,
                                                 DGtCounted(&tally,
                                                            4));

        (void)graph.add_edge(b,
                             c,
                             DGtCounted(&tally,
                                        5));
        D_TEST_REQUIRE(tally.m_live == 5);
        D_TEST_REQUIRE(graph.remove_vertex(c));
        D_TEST_REQUIRE(tally.m_live == 3);

        DGtCountedGraph copy(graph);

        D_TEST_REQUIRE(tally.m_live == 6);
        D_TEST_REQUIRE( (copy.contains(a))             &&
                        (!copy.contains(c))            &&
                        (copy.contains(e))             &&
                        (copy.vertex(b).m_value == 2)  &&
                        (copy.first_vertex() == a) );
        D_TEST_REQUIRE(copy.remove_vertex(a));
        D_TEST_REQUIRE( (graph.contains(a)) &&
                        (graph.edge_count() == 1u) );

        DGtCountedGraph other(
                            static_cast<unsigned int>(DGraphFlag::undirected));

        (void)other.add_vertex(DGtCounted(&tally,
                                          9));
        other = graph;
        D_TEST_REQUIRE( (other.is_directed())         &&
                        (other.vertex_count() == 2u)  &&
                        (other.contains(e)) );
        other.swap(copy);
        D_TEST_REQUIRE( (other.vertex_count() == 1u) &&
                        (copy.vertex_count() == 2u) );
        swap(other,
             copy);
        D_TEST_REQUIRE(other.vertex_count() == 2u);
        copy.clear();
        D_TEST_REQUIRE( (copy.empty()) &&
                        (!copy.contains(b)) );
    }

    D_TEST_REQUIRE(tally.m_live == 0);

    return true;
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
/*
tests_graph_moves
  Moving whole graphs, from C++11.
  Tests the following:
  - a move construction takes the values and handles, and leaves the source
    empty, of its kind
  - a move assignment does the same, and destroys what the target held
  - a move assignment between allocators that differ and stay moves each
    value into the target's storage, the target keeping its allocator
  - every value made is destroyed, and every block goes back
*/
bool
tests_graph_moves()
{
    DGtTally tally  = { 0, 0, 0 };
    DGtArena first  = { 0, 0 };
    DGtArena second = { 0, 0 };

    {
        DGtCountedGraph      graph(
            static_cast<unsigned int>(DGraphFlag::parallel));
        const DGraphVertexId a = *graph.add_vertex(DGtCounted(&tally,
                                                              1));
        const DGraphVertexId b = *graph.add_vertex(DGtCounted(&tally,
                                                              2));
        const DGraphEdgeId   e = *graph.add_edge(a,
                                                 b,
                                                 DGtCounted(&tally,
                                                            3));
        DGtCountedGraph      moved(std::move(graph));

        D_TEST_REQUIRE( (moved.contains(e))             &&
                        (moved.vertex(b).m_value == 2)  &&
                        (moved.allows_parallel_edges()) );
        D_TEST_REQUIRE( (graph.empty())        &&
                        (graph.is_directed())  &&
                        (graph.allows_parallel_edges()) );
        D_TEST_REQUIRE(tally.m_live == 3);

        DGtCountedGraph target(
                            static_cast<unsigned int>(DGraphFlag::undirected));

        (void)target.add_vertex(DGtCounted(&tally,
                                           9));
        target = std::move(moved);
        D_TEST_REQUIRE( (target.contains(e))             &&
                        (target.is_directed())           &&
                        (target.vertex(a).m_value == 1)  &&
                        (moved.empty()) );
        D_TEST_REQUIRE(tally.m_live == 3);
    }

    D_TEST_REQUIRE(tally.m_live == 0);

    {
        DGtArenaGraph        graph(0u,
                                   DGtAllocator<char>(&first));
        const DGraphVertexId a = *graph.add_vertex(DGtCounted(&tally,
                                                              1));
        const DGraphVertexId b = *graph.add_vertex(DGtCounted(&tally,
                                                              2));
        const DGraphEdgeId   e = *graph.add_edge(a,
                                                 b,
                                                 DGtCounted(&tally,
                                                            3));
        DGtArenaGraph        target(0u,
                                    DGtAllocator<char>(&second));

        target = std::move(graph);
        D_TEST_REQUIRE( (target.get_allocator().arena() == &second) &&
                        (second.m_given > 0) );
        D_TEST_REQUIRE( (target.contains(e))             &&
                        (target.vertex(a).m_value == 1)  &&
                        (target.edge(e).m_value == 3) );
    }

    D_TEST_REQUIRE( (first.m_live == 0) &&
                    (second.m_live == 0) );
    D_TEST_REQUIRE(tally.m_live == 0);

    return true;
}
#else
/*
tests_graph_moves
  Moving whole graphs: skipped below C++11, which has no rvalue references.
*/
bool
tests_graph_moves()
{
    D_TEST_SKIP("moving is from C++11");
}
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
/*
tests_graph_safety
  Exception safety, where exceptions are on.
  Tests the following:
  - a value's copy that throws in add_vertex or add_edge leaves the graph as
    it was, its bounds included
  - one that throws partway through a copy leaves nothing alive of the copy
  - one that throws in an assignment leaves the target as it was
*/
bool
tests_graph_safety()
{
    DGtTally tally = { 0, 0, 0 };

    {
        DGtCountedGraph      graph;
        const DGraphVertexId a = *graph.add_vertex(DGtCounted(&tally,
                                                              1));
        const DGraphVertexId b = *graph.add_vertex(DGtCounted(&tally,
                                                              2));
        bool                 threw = false;

        tally.m_copies   = 0;
        tally.m_throw_at = 1;

        try
        {
            (void)graph.add_vertex(DGtCounted(&tally,
                                              3));
        }
        catch (int)
        {
            threw = true;
        }

        D_TEST_REQUIRE(threw);
        D_TEST_REQUIRE( (graph.vertex_count() == 2u)  &&
                        (graph.vertex_bound() == 2u)  &&
                        (graph.last_vertex() == b) );

        threw          = false;
        tally.m_copies = 0;

        try
        {
            (void)graph.add_edge(a,
                                 b,
                                 DGtCounted(&tally,
                                            4));
        }
        catch (int)
        {
            threw = true;
        }

        D_TEST_REQUIRE(threw);
        D_TEST_REQUIRE( (graph.edge_count() == 0u)  &&
                        (graph.edge_bound() == 0u)  &&
                        (graph.out_degree(a) == 0u) );

        (void)graph.add_vertex(DGtCounted(&tally,
                                          5));
        threw            = false;
        tally.m_copies   = 0;
        tally.m_throw_at = 2;

        try
        {
            DGtCountedGraph copy(graph);
        }
        catch (int)
        {
            threw = true;
        }

        D_TEST_REQUIRE(threw);
        D_TEST_REQUIRE(tally.m_live == 3);

        DGtCountedGraph target;

        (void)target.add_vertex(DGtCounted(&tally,
                                           6));
        threw          = false;
        tally.m_copies = 0;

        try
        {
            target = graph;
        }
        catch (int)
        {
            threw = true;
        }

        D_TEST_REQUIRE(threw);
        D_TEST_REQUIRE( (target.vertex_count() == 1u) &&
                        (target.vertex(target.first_vertex()).m_value == 6) );
        tally.m_throw_at = 0;
    }

    D_TEST_REQUIRE(tally.m_live == 0);

    return true;
}
#else
/*
tests_graph_safety
  Exception safety: skipped where exceptions are off.
*/
bool
tests_graph_safety()
{
    D_TEST_SKIP("exceptions are off");
}
#endif  // D_ENV_CPP98_HAS_EXCEPTION

/*
tests_graph_allocator
  Allocators.
  Tests the following:
  - every block a graph's storage takes comes from its allocator, and goes
    back to it
  - a copy over another allocator allocates from that one, keeping handles
*/
bool
tests_graph_allocator()
{
    DGtArena first  = { 0, 0 };
    DGtArena second = { 0, 0 };
    DGtTally tally  = { 0, 0, 0 };

    {
        DGtArenaGraph        graph(0u,
                                   DGtAllocator<char>(&first));
        const DGraphVertexId a = *graph.add_vertex(DGtCounted(&tally,
                                                              1));
        const DGraphVertexId b = *graph.add_vertex(DGtCounted(&tally,
                                                              2));
        const DGraphEdgeId   e = *graph.add_edge(a,
                                                 b,
                                                 DGtCounted(&tally,
                                                            3));

        D_TEST_REQUIRE( (first.m_given > 0) &&
                        (first.m_live > 0) );
        D_TEST_REQUIRE(graph.get_allocator().arena() == &first);

        DGtArenaGraph copy(graph,
                           DGtAllocator<char>(&second));

        D_TEST_REQUIRE( (second.m_given > 0) &&
                        (copy.get_allocator().arena() == &second) );
        D_TEST_REQUIRE( (copy.contains(e)) &&
                        (copy.vertex(b).m_value == 2) );
    }

    D_TEST_REQUIRE( (first.m_live == 0) &&
                    (second.m_live == 0) );
    D_TEST_REQUIRE(tally.m_live == 0);

    return true;
}

/*
tests_graph_bare
  A graph of structure alone.
  Tests the following:
  - a graph whose vertices and edges hold no value adds, finds and removes
    them as any graph does
  - a copy of it keeps every handle
*/
bool
tests_graph_bare()
{
    DGraph<>             bare;
    const DGraphVertexId x = *bare.add_vertex();
    const DGraphVertexId y = *bare.add_vertex();
    const DGraphEdgeId   e = *bare.add_edge(x,
                                            y);
    const DGraph<>       copy(bare);

    D_TEST_REQUIRE( (bare.has_edge(x,
                                   y))           &&
                    (!bare.has_edge(y,
                                    x))          &&
                    (bare.vertex_count() == 2u)  &&
                    (bare.edge_count() == 1u) );
    D_TEST_REQUIRE( (copy.contains(x))  &&
                    (copy.contains(e))  &&
                    (copy.target(e) == y) );
    D_TEST_REQUIRE(bare.remove_vertex(y));
    D_TEST_REQUIRE( (!bare.contains(e))        &&
                    (bare.edge_count() == 0u)  &&
                    (bare.contains(x))         &&
                    (copy.contains(e)) );

    return true;
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
/*
tests_graph_emplace
  Emplacing and moving in, from C++11.
  Tests the following:
  - emplace_vertex and emplace_edge build a value from its constructor's
    arguments
  - add_vertex moves an rvalue in
*/
bool
tests_graph_emplace()
{
    DGraph<std::string, std::string> words;
    const DGraphVertexId             a = *words.emplace_vertex(3u,
                                                               'z');
    std::string                      name("moved");
    const DGraphVertexId             b = *words.add_vertex(std::move(name));
    const DGraphEdgeId               e = *words.emplace_edge(a,
                                                             b,
                                                             2u,
                                                             'q');

    D_TEST_REQUIRE( (words.vertex(a) == "zzz")    &&
                    (words.vertex(b) == "moved")  &&
                    (words.edge(e) == "qq") );

    return true;
}
#else
/*
tests_graph_emplace
  Emplacing and moving in: skipped below C++11, which has neither variadic
  templates nor rvalue references.
*/
bool
tests_graph_emplace()
{
    D_TEST_SKIP("emplacing is from C++11");
}
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // testing
NS_END  // djinterp
