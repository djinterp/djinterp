/*******************************************************************************
* djinterp [container]                                                 graph.hpp
*
*   DGraph<Vertex, Edge, Allocator, Options> is a general graph whose vertices
* and edges carry values of any type: directed or undirected, simple or
* allowing parallel edges, with or without self-loops, and, where asked,
* refusing any edge that would close a cycle. It is the C graph's design
* (c/container/graph/graph.h) made a template: the same handles, the same
* kinds, the same order of iteration, with each value constructed and
* destroyed as C++ requires. Its Options say the rest a graph can be made to
* be: its kind fixed in its type, a value of its own, the width of its
* indices, bounds on its vertices, its parallel edges and its depth, an index
* of each vertex's neighbours, and a lock policy.
*   Vertices and edges are named by DGraphVertexId and DGraphEdgeId, an index
* and a generation: a handle stays valid while its element lives, however the
* graph grows, and is never mistaken for a later element in a reused slot. A
* handle's index is below vertex_bound() (or edge_bound()), so a vector the
* caller keys by it attaches anything to the graph without changing it.
*   Values never move: each lives in a block of 64 that is never reallocated,
* so a reference to a vertex's value stays good while the vertex lives, as
* with std::list.
*   Nothing throws but what the allocator and the values' own constructors
* throw, and where they throw the graph is left as it was. An operation the
* graph refuses (a self-loop it does not allow, a second edge in a simple
* graph, an edge that would close a cycle, a handle that names nothing, a
* bound reached) returns re_std::unexpected with a DGraphError.
*   On an acyclic graph, parent, children, root, depth and depth_from read it
* as a forest: an edge runs from its source to its target, and on an
* undirected graph from the end it was added from.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/graph/graph.hpp"
*
*     typedef djinterp::DGraph<std::string, double> roads_type;
*
*     roads_type            roads(djinterp::DGraphFlag::undirected);
*     roads_type::vertex_id a = *roads.add_vertex("Ames");
*     roads_type::vertex_id b = *roads.add_vertex("Boone");
*     roads_type::edge_result e = roads.add_edge(a, b, 25.5);
*
*     if (e.has_value())
*     {
*         roads.edge(*e) += 1.0;
*     }
*
*   Iterate with vertices(), edges(), out_edges(v), in_edges(v),
* incident_edges(v) and children(v), or step by handle with first_vertex()
* and next_vertex(v) and their kin, as the C graph does. graph_traverse.hpp,
* graph_algo.hpp and graph_path.hpp search, order and measure a DGraph.
*
* OPTIONS
* -------
*   The kind each graph is made with: DGraphFlag::undirected, ::parallel,
* ::loops and ::acyclic, OR-ed together; DGraphFlag::directed, 0, is the
* default. The flags, DGraphDefaultOptions and DGraphKind are in a header of
* their own, graph_options.hpp, which this one includes.
*   Options, the fourth parameter, is a struct as DGraphDefaultOptions is,
* best made by deriving from it and hiding the members that change:
*     fixes_kind, kind  the kind fixed in the type, so that every graph of it
*                       is of that kind and asking which is a constant;
*                       DGraphKind<Flags, Base> sets both
*     property_type     a value the graph itself carries, property()'s
*     index_type        the unsigned integer, of 8 to 32 bits, of the slots'
*                       indices and generations: a narrower one keeps less
*                       for each vertex and edge, and caps how many there are
*     lock_policy       DNullLockPolicy, or a policy that locks
*                       (sync/lock_policy.hpp): each call then holds the
*                       graph's lock while it runs
*     adjacency_index   DGraphNoIndex, or DGraphSortedIndex: each vertex
*                       keeps its neighbours sorted, so that find_edge,
*                       has_edge, count_edges and the check of each new edge
*                       search them rather than walk them
*     max_vertices      the most vertices; 0 for no bound
*     max_parallel      the most edges that join two vertices the same way,
*                       where parallel edges are allowed; 0 for no bound
*     max_depth         the longest path, in edges, an acyclic graph keeps;
*                       0 for no bound, and only a type fixed acyclic sets one
*   From C++11 the kinds have names: DDigraph, DSimpleGraph, DMultidigraph,
* DMultigraph, DPseudograph, DMultipseudograph, DDag, DForest, DTreeGraph,
* DWeightedDigraph, DWeightedGraph, DLabeledGraph and DPropertyGraph, each a
* DGraph with its kind fixed. Below C++11, DGraph<V, E, A, DGraphKind<F> >
* says the same.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++98; moving,
* emplacing, the kinds' names, the bounds' intervals and std::hash for the
* handles exist from C++11, as the lock policies that lock do.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/graph/graph.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HANDLES
    -------
    1.  Tags
         1.  DGraphVertexTag
         2.  DGraphEdgeTag
    2.  The handle
         1.  DGraphHandle
         2.  DGraphVertexId
         3.  DGraphEdgeId
2.  ERRORS
    ------
    1.  Errors
         1.  DGraphError
3.  INTERNALS
    ---------
    1.  Constants
         1.  GRAPH_NIL
         2.  GRAPH_LIMIT
         3.  GRAPH_BLOCK_SHIFT
         4.  GRAPH_BLOCK_SIZE
         5.  GRAPH_FREE
         6.  GRAPH_LIVE
         7.  GRAPH_RETIRED
         8.  GRAPH_WALK_OUT
         9.  GRAPH_WALK_IN
         10. GRAPH_WALK_BOTH
    2.  Indices
         1.  DGraphIndexTraits
    3.  Allocators
         1.  graph_rebind_helper
         2.  graph_allocator_helper
    4.  Slots
         1.  DGraphVertexSlot
         2.  DGraphEdgeSlot
         3.  DGraphPool
    5.  Storage
         1.  DGraphStore
         2.  DGraphStore<DGraphNoData, Allocator>
    6.  Guards
         1.  DGraphSlotGuard
         2.  DGraphUndo
    7.  Placement
         1.  DGraphCopyValue
    8.  Kinds and bounds
         1.  graph_kind_helper
         2.  graph_bound_helper
    9.  Adjacency
         1.  DGraphAdjacency
         2.  DGraphAdjacency<DGraphNoIndex, Index, Allocator>
         3.  DGraphAdjacency<DGraphSortedIndex, Index, Allocator>
4.  ITERATION
    ---------
    1.  Iterators
         1.  DGraphVertexIterator
         2.  DGraphEdgeIterator
         3.  DGraphIncidentIterator
         4.  DGraphChildIterator
    2.  Ranges
         1.  DGraphRange
5.  THE GRAPH
    ---------
    1.  DGraph
         1.  DGraph
    2.  Kinds
         1.  DDigraph
         2.  DSimpleGraph
         3.  DMultidigraph
         4.  DMultigraph
         5.  DPseudograph
         6.  DMultipseudograph
         7.  DDag
         8.  DForest
         9.  DTreeGraph
         10. DWeightedDigraph
         11. DWeightedGraph
         12. DLabeledGraph
         13. DPropertyGraph
    3.  Free functions
         1.  swap
    4.  Hashing
         1.  std::hash<djinterp::DGraphHandle<Tag>>
*/

#ifndef DJINTERP_CONTAINER_GRAPH_HPP
#define DJINTERP_CONTAINER_GRAPH_HPP 1

// djinterp
#include "../../djinterp.hpp"               // framework root
#include "../../sync/lock_policy.hpp"       // DNullLockPolicy
#include "../traits/interval_protocol.hpp"  // DClosedBounds
#include "./graph_options.hpp"              // DGraphDefaultOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"      // re_std::uint32_t
#include "../../../../re_std/cpp/expected/expected.hpp"    // re_std::expected
#include "../../../../re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected
// std
#include <algorithm>   // std::swap, before C++11
#include <cassert>     // assert
#include <cstddef>     // std::size_t, std::ptrdiff_t
#include <functional>  // std::less; std::hash from C++11
#include <iterator>    // std::input_iterator_tag
#include <limits>      // std::numeric_limits
#include <map>         // std::map
#include <memory>      // std::allocator, std::allocator_traits
#include <utility>     // std::swap, std::forward, std::move
#include <vector>      // std::vector
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <type_traits>  // std::is_same, std::is_empty
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


NS_DJINTERP


//==============================================================================
// 1.  HANDLES
//==============================================================================

// 1.1    Tags
//------------------------------------------------------------------------------
// 1.1.1
// DGraphVertexTag
//   struct: marks a DGraphHandle that names a vertex.
struct DGraphVertexTag
{};

// 1.1.2
// DGraphEdgeTag
//   struct: marks a DGraphHandle that names an edge.
struct DGraphEdgeTag
{};

// 1.2    The handle
//------------------------------------------------------------------------------
// 1.2.1
// DGraphHandle
//   class: names a vertex or an edge of a graph: its slot and the generation
// of the slot's occupant. Generation 0 is never given, so a default handle
// names nothing.
template<typename Tag>
class DGraphHandle
{
public:
    /**
     * @brief Makes the handle that names nothing.
     */
    DGraphHandle() D_NOEXCEPT
        : m_index(0u),
          m_generation(0u)
    {}

    /**
     * @brief Makes a handle of a slot and a generation.
     *
     * @param[in] _index       the slot.
     * @param[in] _generation  the occupant's generation; 0 names nothing.
     */
    DGraphHandle(
        re_std::uint32_t _index,
        re_std::uint32_t _generation
    ) D_NOEXCEPT
        : m_index(_index),
          m_generation(_generation)
    {}

    /**
     * @brief The slot the handle names.
     *
     * @return the index, below the graph's bound for a handle it gave.
     */
    D_NODISCARD
    re_std::uint32_t index() const D_NOEXCEPT
    {
        return m_index;
    }

    /**
     * @brief The generation of the occupant the handle names.
     *
     * @return the generation; 0 for the handle that names nothing.
     */
    D_NODISCARD
    re_std::uint32_t generation() const D_NOEXCEPT
    {
        return m_generation;
    }

    /**
     * @brief Whether the handle is the one that names nothing.
     *
     * @note It says nothing of whether an element lives at it: the graph's
     *       contains does.
     *
     * @return `true` if its generation is 0.
     */
    D_NODISCARD
    bool is_none() const D_NOEXCEPT
    {
        return (m_generation == 0u);
    }

    /**
     * @brief Whether two handles name the same element.
     *
     * @param[in] _other  the other handle.
     * @return `true` if their slots and generations are equal.
     */
    D_NODISCARD
    bool operator==(
        const DGraphHandle& _other
    ) const D_NOEXCEPT
    {
        return ( (m_index == _other.m_index) &&
                 (m_generation == _other.m_generation) );
    }

    /**
     * @brief Whether two handles name different elements.
     *
     * @param[in] _other  the other handle.
     * @return `true` if their slots or generations differ.
     */
    D_NODISCARD
    bool operator!=(
        const DGraphHandle& _other
    ) const D_NOEXCEPT
    {
        return !(*this == _other);
    }

    /**
     * @brief Orders handles by slot, then by generation, so that a handle can
     *        key an ordered container.
     *
     * @param[in] _other  the other handle.
     * @return `true` if this handle comes first.
     */
    D_NODISCARD
    bool operator<(
        const DGraphHandle& _other
    ) const D_NOEXCEPT
    {
        return ( (m_index < _other.m_index) ||
                 ( (m_index == _other.m_index) &&
                   (m_generation < _other.m_generation) ) );
    }

private:
    re_std::uint32_t m_index;
    re_std::uint32_t m_generation;
};

// 1.2.2
// DGraphVertexId
//   type: a vertex's handle.
typedef DGraphHandle<DGraphVertexTag> DGraphVertexId;

// 1.2.3
// DGraphEdgeId
//   type: an edge's handle.
typedef DGraphHandle<DGraphEdgeTag> DGraphEdgeId;


//==============================================================================
// 2.  ERRORS
//==============================================================================

// 2.1    Errors
//------------------------------------------------------------------------------
// 2.1.1
// DGraphError
//   struct: why a graph, or an algorithm over one, refused an operation:
// the error of every re_std::expected the graph headers return.
struct DGraphError
{
    enum value
    {
        invalid_handle = 1,  // a handle that must name something live does
                             // not
        self_loop,           // a self-loop the graph does not allow
        duplicate,           // an edge more between two vertices than the
                             // graph allows: a second in a simple graph, or
                             // one past its bound on parallel edges
        cycle,               // a cycle forbids it: the edge would close one,
                             // or the graph has one
        not_directed,        // the operation needs a directed graph
        invalid_weight,      // a weight that is not finite, or is negative
                             // where none may be
        invalid_argument,    // an argument outside its domain
        unreached,           // the vertex is not reached from the paths'
                             // source
        full,                // the graph is full: its bound on vertices,
                             // or its indices, are spent
        too_deep             // the edge would make a path longer than the
                             // graph's bound on depth
    };
};


//==============================================================================
// 3.  INTERNALS
//==============================================================================
//   What a graph is made of. None of it is part of the interface.

// 3.1    Constants
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.1.1
    // GRAPH_NIL
    //   constant: the 32-bit index that names no slot: what the searches keep
    // for none, and a graph of 32-bit indices' nil (DGraphIndexTraits).
    const re_std::uint32_t GRAPH_NIL = 0xFFFFFFFFu;

    // 3.1.2
    // GRAPH_LIMIT
    //   constant: the most slots a pool of 32-bit indices makes, so that an
    // index never reaches GRAPH_NIL.
    const re_std::uint32_t GRAPH_LIMIT = 0xFFFFFFFEu;

    // 3.1.3
    // GRAPH_BLOCK_SHIFT
    //   constant: log2 of GRAPH_BLOCK_SIZE.
    const re_std::uint32_t GRAPH_BLOCK_SHIFT = 6u;

    // 3.1.4
    // GRAPH_BLOCK_SIZE
    //   constant: the values a block holds.
    const re_std::uint32_t GRAPH_BLOCK_SIZE = 64u;

    // 3.1.5
    // GRAPH_FREE
    //   constant: the state of a slot on its pool's free list.
    const re_std::uint32_t GRAPH_FREE = 0u;

    // 3.1.6
    // GRAPH_LIVE
    //   constant: the state of a slot an element holds.
    const re_std::uint32_t GRAPH_LIVE = 1u;

    // 3.1.7
    // GRAPH_RETIRED
    //   constant: the state of a slot whose generations are spent, which is
    // never used again.
    const re_std::uint32_t GRAPH_RETIRED = 2u;

    // 3.1.8
    // GRAPH_WALK_OUT
    //   constant: a walk of the edges that leave a vertex.
    const re_std::uint32_t GRAPH_WALK_OUT = 0u;

    // 3.1.9
    // GRAPH_WALK_IN
    //   constant: a walk of the edges that enter a vertex.
    const re_std::uint32_t GRAPH_WALK_IN = 1u;

    // 3.1.10
    // GRAPH_WALK_BOTH
    //   constant: a walk of every edge at a vertex, each once.
    const re_std::uint32_t GRAPH_WALK_BOTH = 2u;

NS_END  // internal

// 3.2    Indices
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.2.1
    // DGraphIndexTraits
    //   trait: what a graph whose slots count in Index makes of it: the index
    // that names no slot, the most slots a pool makes, and the last
    // generation a slot gives before it retires. Index is unsigned, of 8 to
    // 32 bits, so that every index and generation fits a handle's.
    template<typename Index>
    struct DGraphIndexTraits
    {
        D_STATIC_ASSERT((!std::numeric_limits<Index>::is_signed),
                        "a graph's index type is unsigned");
        D_STATIC_ASSERT( ( (std::numeric_limits<Index>::digits >= 8) &&
                           (std::numeric_limits<Index>::digits <= 32) ),
                        "a graph's index type has 8 to 32 bits");

        // the index that names no slot, ending every list
        static const Index nil = static_cast<Index>(~static_cast<Index>(0u));

        // the most slots a pool makes, so that an index never reaches nil
        static const Index limit = static_cast<Index>(nil - 1u);

        // the generation after which a slot is never used again
        static const Index last_generation = nil;
    };

    // the static members' definitions, which an odr-use needs
    template<typename Index>
    const Index DGraphIndexTraits<Index>::nil;

    template<typename Index>
    const Index DGraphIndexTraits<Index>::limit;

    template<typename Index>
    const Index DGraphIndexTraits<Index>::last_generation;

NS_END  // internal

// 3.3    Allocators
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.3.1
    // graph_rebind_helper
    //   trait: an allocator for another element type: allocator_traits from
    // C++11, the allocator's own rebind below it.
    template<typename Allocator,
             typename Type>
    struct graph_rebind_helper
    {
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
        typedef typename std::allocator_traits<Allocator>::
            template rebind_alloc<Type> type;
#else
        typedef typename Allocator::template rebind<Type>::other type;
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
    };

    // 3.3.2
    // graph_allocator_helper
    //   trait: the allocator as a graph uses it: whether it goes with a
    // graph's contents on copy assignment, move assignment and swap, whether
    // any two of it compare equal, and the calls that allocate, construct,
    // destroy, free, and choose a copy's allocator. From C++11 each answer is
    // allocator_traits' (is_always_equal from C++17; before it, whether the
    // allocator is empty, as the standard library assumed). Below C++11 the
    // calls go to the allocator itself; an allocator stays on a copy
    // assignment and goes on a swap; nothing moves; and no two are assumed
    // equal.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    template<typename Allocator>
    struct graph_allocator_helper
    {
        typedef std::allocator_traits<Allocator> traits;
        typedef typename traits::value_type      value_type;

        static const bool on_copy =
            traits::propagate_on_container_copy_assignment::value;
        static const bool on_move =
            traits::propagate_on_container_move_assignment::value;
        static const bool on_swap = traits::propagate_on_container_swap::value;
#if D_ENV_LANG_IS_CPP17_OR_HIGHER
        static const bool always_equal = traits::is_always_equal::value;
#else
        static const bool always_equal = std::is_empty<Allocator>::value;
#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER

        D_STATIC_ASSERT((std::is_same<typename traits::pointer,
                                      value_type*>::value),
                        "a graph's allocator must give plain pointers");

        /**
         * @brief Allocates room for values.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _count      how many values.
         * @return the room, raw.
         */
        static value_type* allocate(
            Allocator&  _allocator,
            std::size_t _count
        )
        {
            return traits::allocate(_allocator,
                                    _count);
        }

        /**
         * @brief Frees room allocate gave.
         *
         * @param[in,out] _allocator  the allocator it came from.
         * @param[in]     _block      the room.
         * @param[in]     _count      how many values it was for.
         */
        static void deallocate(
            Allocator&  _allocator,
            value_type* _block,
            std::size_t _count
        ) D_NOEXCEPT
        {
            traits::deallocate(_allocator,
                               _block,
                               _count);

            return;
        }

        /**
         * @brief Constructs a value in place.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where, which holds no value.
         * @param[in]     _args       what value_type's constructor takes.
         */
        template<typename... Args>
        static void construct(
            Allocator&  _allocator,
            value_type* _at,
            Args&&...   _args
        )
        {
            traits::construct(_allocator,
                              _at,
                              std::forward<Args>(_args)...);

            return;
        }

        /**
         * @brief Destroys a value in place.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where, which holds a value.
         */
        static void destroy(
            Allocator&  _allocator,
            value_type* _at
        ) D_NOEXCEPT
        {
            traits::destroy(_allocator,
                            _at);

            return;
        }

        /**
         * @brief The allocator a copy construction gives the copy.
         *
         * @param[in] _allocator  the source's allocator.
         * @return select_on_container_copy_construction's choice.
         */
        static Allocator select(
            const Allocator& _allocator
        )
        {
            return traits::select_on_container_copy_construction(_allocator);
        }
    };
#else
    template<typename Allocator>
    struct graph_allocator_helper
    {
        typedef typename Allocator::value_type value_type;

        static const bool on_copy      = false;
        static const bool on_move      = false;
        static const bool on_swap      = true;
        static const bool always_equal = false;

        /**
         * @brief Allocates room for values.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _count      how many values.
         * @return the room, raw.
         */
        static value_type* allocate(
            Allocator&  _allocator,
            std::size_t _count
        )
        {
            return _allocator.allocate(_count);
        }

        /**
         * @brief Frees room allocate gave.
         *
         * @param[in,out] _allocator  the allocator it came from.
         * @param[in]     _block      the room.
         * @param[in]     _count      how many values it was for.
         */
        static void deallocate(
            Allocator&  _allocator,
            value_type* _block,
            std::size_t _count
        ) D_NOEXCEPT
        {
            _allocator.deallocate(_block,
                                  _count);

            return;
        }

        /**
         * @brief Constructs a value in place, as a copy.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where, which holds no value.
         * @param[in]     _value      the value to copy.
         */
        static void construct(
            Allocator&        _allocator,
            value_type*       _at,
            const value_type& _value
        )
        {
            _allocator.construct(_at,
                                 _value);

            return;
        }

        /**
         * @brief Destroys a value in place.
         *
         * @param[in,out] _allocator  the allocator.
         * @param[in]     _at         where, which holds a value.
         */
        static void destroy(
            Allocator&  _allocator,
            value_type* _at
        ) D_NOEXCEPT
        {
            _allocator.destroy(_at);

            return;
        }

        /**
         * @brief The allocator a copy construction gives the copy.
         *
         * @param[in] _allocator  the source's allocator.
         * @return the source's allocator.
         */
        static Allocator select(
            const Allocator& _allocator
        )
        {
            return _allocator;
        }
    };
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

NS_END  // internal

// 3.4    Slots
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.4.1
    // DGraphVertexSlot
    //   struct: a vertex's slot: its generation and state, its links in the
    // live or free list, its two edge lists, and the acyclic check's mark,
    // each an Index.
    template<typename Index>
    struct DGraphVertexSlot
    {
        Index m_generation;
        Index m_state;
        Index m_prev;
        Index m_next;
        Index m_out_first;
        Index m_out_last;
        Index m_in_first;
        Index m_in_last;
        Index m_out_count;
        Index m_in_count;
        Index m_mark;
    };

    // 3.4.2
    // DGraphEdgeSlot
    //   struct: an edge's slot: its generation and state, its links in the
    // live or free list, its endpoints, and its links in their lists, each an
    // Index.
    template<typename Index>
    struct DGraphEdgeSlot
    {
        Index m_generation;
        Index m_state;
        Index m_prev;
        Index m_next;
        Index m_source;
        Index m_target;
        Index m_out_prev;
        Index m_out_next;
        Index m_in_prev;
        Index m_in_next;
    };

    // 3.4.3
    // DGraphPool
    //   struct: a pool's lists: its live elements in the order they were
    // added, and its free slots.
    template<typename Index>
    struct DGraphPool
    {
        Index m_count;
        Index m_first;
        Index m_last;
        Index m_free;
    };

NS_END  // internal

// 3.5    Storage
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.5.1
    // DGraphStore
    //   class: where a pool's values live: blocks of GRAPH_BLOCK_SIZE values,
    // each allocated once and never moved. It allocates and frees the blocks
    // and constructs and destroys a slot's value when told to; which slots
    // hold a value is its owner's to know.
    template<typename Type,
             typename Allocator>
    class DGraphStore
    {
    private:
        typedef typename graph_rebind_helper<Allocator, Type>::type
            value_allocator;
        typedef typename graph_rebind_helper<Allocator, Type*>::type
            table_allocator;
        typedef graph_allocator_helper<value_allocator> value_helper;

    public:
        /**
         * @brief Makes a store without blocks.
         *
         * @param[in] _allocator  the allocator its blocks come from.
         */
        explicit
        DGraphStore(
            const Allocator& _allocator
        )
            : m_allocator(_allocator),
              m_blocks(table_allocator(_allocator))
        {}

        /**
         * @brief Frees the blocks, whose values must be destroyed already.
         */
        ~DGraphStore()
        {
            // each block, as the allocator gave it
            for (std::size_t block = 0u; block < m_blocks.size(); ++block)
            {
                m_deallocate(m_blocks[block]);
            }
        }

        /**
         * @brief Allocates the blocks every slot below a bound needs.
         *
         * @param[in] _bound  one past the greatest slot to cover.
         * @post Where the allocator throws, the store is as it was.
         */
        void reserve(
            re_std::uint32_t _bound
        )
        {
            const std::size_t needed =
                static_cast<std::size_t>(_bound >> GRAPH_BLOCK_SHIFT) +
                (((_bound & (GRAPH_BLOCK_SIZE - 1u)) != 0u) ? 1u : 0u);

            // the table grows first, and by doubling, so that adding a block
            // to it cannot throw
            if (m_blocks.capacity() < needed)
            {
                m_blocks.reserve(
                    (needed > (2u * m_blocks.capacity()))
                        ? needed
                        : (2u * m_blocks.capacity()));
            }

            // each block still missing
            while (m_blocks.size() < needed)
            {
                m_blocks.push_back(m_allocate());
            }

            return;
        }

        /**
         * @brief The address of a slot's value.
         *
         * @param[in] _index  the slot, which reserve covered.
         * @return the address, which holds while the store lives.
         */
        D_NODISCARD
        Type* at(
            re_std::uint32_t _index
        ) D_NOEXCEPT
        {
            return m_blocks[_index >> GRAPH_BLOCK_SHIFT] +
                   (_index & (GRAPH_BLOCK_SIZE - 1u));
        }

        /**
         * @brief The address of a slot's value, to read.
         *
         * @param[in] _index  the slot, which reserve covered.
         * @return the address.
         */
        D_NODISCARD
        const Type* at(
            re_std::uint32_t _index
        ) const D_NOEXCEPT
        {
            return m_blocks[_index >> GRAPH_BLOCK_SHIFT] +
                   (_index & (GRAPH_BLOCK_SIZE - 1u));
        }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
        /**
         * @brief Constructs a slot's value through the allocator.
         *
         * @param[in] _index  the slot, which reserve covered and which holds
         *                    no value.
         * @param[in] _args   what Type's constructor takes.
         */
        template<typename... Args>
        void construct(
            re_std::uint32_t _index,
            Args&&...        _args
        )
        {
            value_helper::construct(m_allocator,
                                    at(_index),
                                    std::forward<Args>(_args)...);

            return;
        }
#else
        /**
         * @brief Constructs a slot's value through the allocator, as a copy.
         *
         * @param[in] _index  the slot, which reserve covered and which holds
         *                    no value.
         * @param[in] _value  the value to copy.
         */
        void construct(
            re_std::uint32_t _index,
            const Type&      _value
        )
        {
            value_helper::construct(m_allocator,
                                    at(_index),
                                    _value);

            return;
        }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Destroys a slot's value through the allocator.
         *
         * @param[in] _index  the slot, which holds a value.
         */
        void destroy(
            re_std::uint32_t _index
        ) D_NOEXCEPT
        {
            value_helper::destroy(m_allocator,
                                  at(_index));

            return;
        }

        /**
         * @brief Exchanges two stores' blocks, and their allocators where the
         *        allocator propagates on a swap.
         *
         * @param[in,out] _other  the other store.
         */
        void swap(
            DGraphStore& _other
        ) D_NOEXCEPT
        {
            m_blocks.swap(_other.m_blocks);

            // the allocator goes with the blocks where it propagates
            if (value_helper::on_swap)
            {
                std::swap(m_allocator,
                          _other.m_allocator);
            }

            return;
        }

    private:
        D_DELETED_FN(DGraphStore(const DGraphStore&))
        D_DELETED_FN(DGraphStore& operator=(const DGraphStore&))

        /**
         * @brief Allocates one block.
         *
         * @return the block, raw.
         */
        Type* m_allocate()
        {
            return value_helper::allocate(m_allocator,
                                          GRAPH_BLOCK_SIZE);
        }

        /**
         * @brief Frees one block.
         *
         * @param[in] _block  the block, as m_allocate gave it.
         */
        void m_deallocate(
            Type* _block
        ) D_NOEXCEPT
        {
            value_helper::deallocate(m_allocator,
                                     _block,
                                     GRAPH_BLOCK_SIZE);

            return;
        }

        value_allocator                     m_allocator;
        std::vector<Type*, table_allocator> m_blocks;
    };

    // 3.5.2
    // DGraphStore<DGraphNoData, Allocator>
    //   class: where values that carry nothing live: nowhere. Every slot's
    // value is one shared empty object.
    template<typename Allocator>
    class DGraphStore<DGraphNoData, Allocator>
    {
    public:
        /**
         * @brief Makes the store, which allocates nothing.
         *
         * @param[in] _allocator  unused.
         */
        explicit
        DGraphStore(
            const Allocator& _allocator
        ) D_NOEXCEPT
            : m_none()
        {
            (void)_allocator;
        }

        /**
         * @brief Allocates nothing, there being nothing to keep.
         *
         * @param[in] _bound  unused.
         */
        void reserve(
            re_std::uint32_t _bound
        ) D_NOEXCEPT
        {
            (void)_bound;

            return;
        }

        /**
         * @brief The shared empty value.
         *
         * @param[in] _index  unused.
         * @return the one empty object every slot shares.
         */
        D_NODISCARD
        DGraphNoData* at(
            re_std::uint32_t _index
        ) D_NOEXCEPT
        {
            (void)_index;

            return &m_none;
        }

        /**
         * @brief The shared empty value, to read.
         *
         * @param[in] _index  unused.
         * @return the one empty object every slot shares.
         */
        D_NODISCARD
        const DGraphNoData* at(
            re_std::uint32_t _index
        ) const D_NOEXCEPT
        {
            (void)_index;

            return &m_none;
        }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
        /**
         * @brief Constructs nothing.
         *
         * @param[in] _index  unused.
         */
        template<typename... Args>
        void construct(
            re_std::uint32_t _index,
            Args&&...
        ) D_NOEXCEPT
        {
            (void)_index;

            return;
        }
#else
        /**
         * @brief Constructs nothing.
         *
         * @param[in] _index  unused.
         * @param[in] _value  unused.
         */
        void construct(
            re_std::uint32_t    _index,
            const DGraphNoData& _value
        ) D_NOEXCEPT
        {
            (void)_index;
            (void)_value;

            return;
        }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

        /**
         * @brief Destroys nothing.
         *
         * @param[in] _index  unused.
         */
        void destroy(
            re_std::uint32_t _index
        ) D_NOEXCEPT
        {
            (void)_index;

            return;
        }

        /**
         * @brief Exchanges nothing, there being nothing to exchange.
         *
         * @param[in,out] _other  unused.
         */
        void swap(
            DGraphStore& _other
        ) D_NOEXCEPT
        {
            (void)_other;

            return;
        }

    private:
        D_DELETED_FN(DGraphStore(const DGraphStore&))
        D_DELETED_FN(DGraphStore& operator=(const DGraphStore&))

        DGraphNoData m_none;
    };

NS_END  // internal

// 3.6    Guards
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.6.1
    // DGraphSlotGuard
    //   class: removes a slot appended for a value, unless dismissed: what
    // leaves a graph unchanged when the value's construction throws.
    template<typename Slots>
    class DGraphSlotGuard
    {
    public:
        /**
         * @brief Arms the guard over a slot vector, or not.
         *
         * @param[in,out] _slots  the slots.
         * @param[in]     _armed  whether a slot was appended, to be removed.
         */
        DGraphSlotGuard(
            Slots& _slots,
            bool   _armed
        ) D_NOEXCEPT
            : m_slots(&_slots),
              m_armed(_armed)
        {}

        /**
         * @brief Removes the appended slot, if still armed.
         */
        ~DGraphSlotGuard()
        {
            // the value was never made: its slot goes
            if (m_armed)
            {
                m_slots->pop_back();
            }
        }

        /**
         * @brief Keeps the appended slot: its value was made.
         */
        void dismiss() D_NOEXCEPT
        {
            m_armed = false;

            return;
        }

    private:
        D_DELETED_FN(DGraphSlotGuard(const DGraphSlotGuard&))
        D_DELETED_FN(DGraphSlotGuard& operator=(const DGraphSlotGuard&))

        Slots* m_slots;
        bool   m_armed;
    };

    // 3.6.2
    // DGraphUndo
    //   class: calls one of its owner's member functions on the way out,
    // unless dismissed: what destroys the values a copy constructor made
    // before one of them threw, since the owner's destructor never runs.
    template<typename Owner>
    class DGraphUndo
    {
    public:
        // action_type
        //   type: the member function that undoes.
        typedef void (Owner::*action_type)();

        /**
         * @brief Arms the guard.
         *
         * @param[in,out] _owner   the object to undo.
         * @param[in]     _action  its member function that undoes, which must
         *                         not throw.
         */
        DGraphUndo(
            Owner&      _owner,
            action_type _action
        ) D_NOEXCEPT
            : m_owner(&_owner),
              m_action(_action),
              m_armed(true)
        {}

        /**
         * @brief Undoes, if still armed.
         */
        ~DGraphUndo()
        {
            // the work did not finish: what it did goes
            if (m_armed)
            {
                (m_owner->*m_action)();
            }
        }

        /**
         * @brief Keeps the work: it finished.
         */
        void dismiss() D_NOEXCEPT
        {
            m_armed = false;

            return;
        }

    private:
        D_DELETED_FN(DGraphUndo(const DGraphUndo&))
        D_DELETED_FN(DGraphUndo& operator=(const DGraphUndo&))

        Owner*      m_owner;
        action_type m_action;
        bool        m_armed;
    };

NS_END  // internal

// 3.7    Placement
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.7.1
    // DGraphCopyValue
    //   class: what a placement constructs a slot's value as: a copy of a
    // value.
    template<typename Type>
    class DGraphCopyValue
    {
    public:
        /**
         * @brief Remembers the value to copy.
         *
         * @param[in] _value  the value, which must outlive the placement.
         */
        explicit
        DGraphCopyValue(
            const Type& _value
        ) D_NOEXCEPT
            : m_value(&_value)
        {}

        /**
         * @brief Constructs the copy in a store's slot.
         *
         * @param[in,out] _store  the store.
         * @param[in]     _index  the slot.
         */
        template<typename Store>
        void operator()(
            Store&           _store,
            re_std::uint32_t _index
        ) const
        {
            _store.construct(_index,
                             *m_value);

            return;
        }

    private:
        const Type* m_value;
    };

NS_END  // internal

// 3.8    Kinds and bounds
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.8.1
    // graph_kind_helper
    //   trait: whether Options fixes a graph's kind, and the kind it fixes,
    // normalized as DGraph::normalize_flags normalizes: within the mask, an
    // acyclic graph without self-loops, and an undirected acyclic one without
    // parallel edges.
    template<typename Options>
    struct graph_kind_helper
    {
        static const bool fixed = Options::fixes_kind;

        // the flags that normalizing reads
        static const unsigned int undirected =
            static_cast<unsigned int>(DGraphFlag::undirected);
        static const unsigned int parallel   =
            static_cast<unsigned int>(DGraphFlag::parallel);
        static const unsigned int loops      =
            static_cast<unsigned int>(DGraphFlag::loops);
        static const unsigned int acyclic    =
            static_cast<unsigned int>(DGraphFlag::acyclic);
        static const unsigned int masked     =
            (Options::kind & static_cast<unsigned int>(DGraphFlag::mask));

        // acyclic drops self-loops, and, beside undirected, parallel edges
        static const unsigned int dropped =
            ((masked & acyclic) == 0u)
                ? 0u
                : ( loops |
                    (((masked & undirected) != 0u) ? parallel : 0u) );

        // the kind fixed, normalized
        static const unsigned int flags = (masked & ~dropped);
    };

    // 3.8.2
    // graph_bound_helper
    //   trait: the bounds Options sets, as a graph keeps them: the most slots
    // its index type allows, the most vertices (the bound, where it is
    // below that), and the bounds on parallel edges and depth, 0 for none.
    template<typename Options>
    struct graph_bound_helper
    {
        typedef typename Options::index_type index_type;

        // the most slots a pool makes
        static const std::size_t limit =
            static_cast<std::size_t>(DGraphIndexTraits<index_type>::limit);

        // the most vertices
        static const std::size_t vertices =
            ( (Options::max_vertices == 0u) ||
              (Options::max_vertices > limit) ) ? limit
                                                : Options::max_vertices;

        // the most edges joining two vertices the same way, and the longest
        // path: 0 for no bound
        static const std::size_t parallel = Options::max_parallel;
        static const std::size_t depth    = Options::max_depth;
    };

    // the static members' definitions, which an odr-use needs
    template<typename Options>
    const bool graph_kind_helper<Options>::fixed;

    template<typename Options>
    const unsigned int graph_kind_helper<Options>::undirected;

    template<typename Options>
    const unsigned int graph_kind_helper<Options>::parallel;

    template<typename Options>
    const unsigned int graph_kind_helper<Options>::loops;

    template<typename Options>
    const unsigned int graph_kind_helper<Options>::acyclic;

    template<typename Options>
    const unsigned int graph_kind_helper<Options>::masked;

    template<typename Options>
    const unsigned int graph_kind_helper<Options>::dropped;

    template<typename Options>
    const unsigned int graph_kind_helper<Options>::flags;

    template<typename Options>
    const std::size_t graph_bound_helper<Options>::limit;

    template<typename Options>
    const std::size_t graph_bound_helper<Options>::vertices;

    template<typename Options>
    const std::size_t graph_bound_helper<Options>::parallel;

    template<typename Options>
    const std::size_t graph_bound_helper<Options>::depth;

NS_END  // internal

// 3.9    Adjacency
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.9.1
    // DGraphAdjacency
    //   class: the index a graph keeps of each vertex's neighbours, as Policy
    // says: DGraphNoIndex or DGraphSortedIndex, and no other. Its slots are
    // Index values; its storage is from Allocator, rebound.
    // forward declarations
    template<typename Policy,
             typename Index,
             typename Allocator>
    class DGraphAdjacency;

    // 3.9.2
    // DGraphAdjacency<DGraphNoIndex, Index, Allocator>
    //   class: no index: each call does nothing, and the graph walks its edge
    // lists instead.
    template<typename Index,
             typename Allocator>
    class DGraphAdjacency<DGraphNoIndex, Index, Allocator>
    {
    public:
        // is_indexed
        //   constant: whether find answers; here it never does.
        static const bool is_indexed = false;

        /**
         * @brief Makes no index.
         *
         * @param[in] _allocator  the graph's allocator; unused.
         */
        explicit
        DGraphAdjacency(
            const Allocator& _allocator
        ) D_NOEXCEPT
        {
            (void)_allocator;
        }

        /**
         * @brief Does nothing: there are no lists to make.
         *
         * @param[in] _bound  the vertex slots to cover; unused.
         */
        void prepare_vertices(
            std::size_t _bound
        ) D_NOEXCEPT
        {
            (void)_bound;

            return;
        }

        /**
         * @brief Does nothing: there is no room to make.
         *
         * @param[in] _source      the edge's source slot; unused.
         * @param[in] _target      its target slot; unused.
         * @param[in] _undirected  whether the graph is undirected; unused.
         */
        void prepare_edge(
            Index _source,
            Index _target,
            bool  _undirected
        ) D_NOEXCEPT
        {
            (void)_source;
            (void)_target;
            (void)_undirected;

            return;
        }

        /**
         * @brief Does nothing: there is nothing to enter an edge in.
         *
         * @param[in] _source      the edge's source slot; unused.
         * @param[in] _target      its target slot; unused.
         * @param[in] _edge        its slot; unused.
         * @param[in] _undirected  whether the graph is undirected; unused.
         */
        void link(
            Index _source,
            Index _target,
            Index _edge,
            bool  _undirected
        ) D_NOEXCEPT
        {
            (void)_source;
            (void)_target;
            (void)_edge;
            (void)_undirected;

            return;
        }

        /**
         * @brief Does nothing: there is nothing to take an edge from.
         *
         * @param[in] _source      the edge's source slot; unused.
         * @param[in] _target      its target slot; unused.
         * @param[in] _edge        its slot; unused.
         * @param[in] _undirected  whether the graph is undirected; unused.
         */
        void unlink(
            Index _source,
            Index _target,
            Index _edge,
            bool  _undirected
        ) D_NOEXCEPT
        {
            (void)_source;
            (void)_target;
            (void)_edge;
            (void)_undirected;

            return;
        }

        /**
         * @brief Finds nothing: the graph never asks an index it does not
         *        keep.
         *
         * @param[in]  _from     the vertex whose neighbours are searched.
         * @param[in]  _to       the neighbour sought; unused.
         * @param[in]  _ignored  an edge left out; unused.
         * @param[out] _single   set to nil.
         * @return 0.
         */
        std::size_t find(
            Index  _from,
            Index  _to,
            Index  _ignored,
            Index& _single
        ) const D_NOEXCEPT
        {
            (void)_from;
            (void)_to;
            (void)_ignored;
            _single = DGraphIndexTraits<Index>::nil;

            return 0u;
        }

        /**
         * @brief Does nothing: there are no lists to empty.
         */
        void clear() D_NOEXCEPT
        {
            return;
        }

        /**
         * @brief Does nothing: there is nothing to exchange.
         *
         * @param[in,out] _other  the other index; unused.
         */
        void swap(
            DGraphAdjacency& _other
        ) D_NOEXCEPT
        {
            (void)_other;

            return;
        }

    private:
        D_DELETED_FN(DGraphAdjacency(const DGraphAdjacency&))
        D_DELETED_FN(DGraphAdjacency& operator=(const DGraphAdjacency&))
    };

    // 3.9.3
    // DGraphAdjacency<DGraphSortedIndex, Index, Allocator>
    //   class: for each vertex slot, the vertex's neighbours, each with the
    // edge that joins them, sorted by neighbour and, among the edges to one
    // neighbour, in the order they were entered. A directed edge is entered
    // under its source; an undirected one under both ends. Room is made
    // before an edge is entered, so entering and taking out never throw.
    template<typename Index,
             typename Allocator>
    class DGraphAdjacency<DGraphSortedIndex, Index, Allocator>
    {
    private:
        // entry
        //   struct: a neighbour and the edge that joins it.
        struct entry
        {
            Index m_neighbour;
            Index m_edge;
        };

        // entry_less
        //   struct: orders an entry and a neighbour sought, either way round,
        // by neighbour.
        struct entry_less
        {
            /**
             * @brief Whether an entry's neighbour comes before one sought.
             *
             * @param[in] _entry      the entry.
             * @param[in] _neighbour  the neighbour sought.
             * @return `true` if the entry's is less.
             */
            bool operator()(
                const entry& _entry,
                Index        _neighbour
            ) const D_NOEXCEPT
            {
                return (_entry.m_neighbour < _neighbour);
            }

            /**
             * @brief Whether a neighbour sought comes before an entry's.
             *
             * @param[in] _neighbour  the neighbour sought.
             * @param[in] _entry      the entry.
             * @return `true` if the one sought is less.
             */
            bool operator()(
                Index        _neighbour,
                const entry& _entry
            ) const D_NOEXCEPT
            {
                return (_neighbour < _entry.m_neighbour);
            }
        };

        typedef typename graph_rebind_helper<Allocator, entry>::type
            entry_allocator;
        typedef std::vector<entry, entry_allocator> list_type;
        typedef typename graph_rebind_helper<Allocator, list_type>::type
            list_allocator;

    public:
        // is_indexed
        //   constant: whether find answers; here it does.
        static const bool is_indexed = true;

        /**
         * @brief Makes an index of no vertices.
         *
         * @param[in] _allocator  the graph's allocator, to rebind.
         */
        explicit
        DGraphAdjacency(
            const Allocator& _allocator
        )
            : m_allocator(_allocator),
              m_lists(list_allocator(_allocator))
        {}

        /**
         * @brief Makes a list for each vertex slot below a bound that has none.
         *
         * @note A throw leaves the lists made so far, each empty.
         *
         * @param[in] _bound  the vertex slots to cover.
         */
        void prepare_vertices(
            std::size_t _bound
        )
        {
            // each slot still without a list
            while (m_lists.size() < _bound)
            {
                m_lists.push_back(list_type(entry_allocator(m_allocator)));
            }

            return;
        }

        /**
         * @brief Makes room for the entries link makes of an edge, so that
         *        link cannot throw.
         *
         * @param[in] _source      the edge's source slot.
         * @param[in] _target      its target slot.
         * @param[in] _undirected  whether the graph is undirected.
         */
        void prepare_edge(
            Index _source,
            Index _target,
            bool  _undirected
        )
        {
            m_room(m_lists[_source]);

            // an undirected edge is entered under its other end too
            if ( (_undirected) &&
                 (_source != _target) )
            {
                m_room(m_lists[_target]);
            }

            return;
        }

        /**
         * @brief Enters an edge, after the edges already entered between the
         *        same two vertices.
         *
         * @pre prepare_edge made room for it.
         *
         * @param[in] _source      the edge's source slot.
         * @param[in] _target      its target slot.
         * @param[in] _edge        its slot.
         * @param[in] _undirected  whether the graph is undirected.
         */
        void link(
            Index _source,
            Index _target,
            Index _edge,
            bool  _undirected
        ) D_NOEXCEPT
        {
            m_insert(m_lists[_source],
                     _target,
                     _edge);

            // an undirected edge is entered under its other end too
            if ( (_undirected) &&
                 (_source != _target) )
            {
                m_insert(m_lists[_target],
                         _source,
                         _edge);
            }

            return;
        }

        /**
         * @brief Takes an edge out.
         *
         * @param[in] _source      the edge's source slot.
         * @param[in] _target      its target slot.
         * @param[in] _edge        its slot.
         * @param[in] _undirected  whether the graph is undirected.
         */
        void unlink(
            Index _source,
            Index _target,
            Index _edge,
            bool  _undirected
        ) D_NOEXCEPT
        {
            m_erase(m_lists[_source],
                    _target,
                    _edge);

            // an undirected edge is entered under its other end too
            if ( (_undirected) &&
                 (_source != _target) )
            {
                m_erase(m_lists[_target],
                        _source,
                        _edge);
            }

            return;
        }

        /**
         * @brief Counts the edges entered under a vertex to a neighbour.
         *
         * @param[in]  _from     the vertex whose neighbours are searched.
         * @param[in]  _to       the neighbour sought.
         * @param[in]  _ignored  an edge left out, or nil.
         * @param[out] _single   the first edge counted, in the order entered;
         *                       nil where none was.
         * @return how many were counted.
         */
        std::size_t find(
            Index  _from,
            Index  _to,
            Index  _ignored,
            Index& _single
        ) const D_NOEXCEPT
        {
            const list_type&                    list  = m_lists[_from];
            typename list_type::const_iterator  at    =
                std::lower_bound(list.begin(),
                                 list.end(),
                                 _to,
                                 entry_less());
            std::size_t                         found = 0u;

            _single = DGraphIndexTraits<Index>::nil;

            // each entry for the neighbour, but the edge left out
            for (; ( (at != list.end()) &&
                     (at->m_neighbour == _to) ); ++at)
            {
                if (at->m_edge == _ignored)
                {
                    continue;
                }

                if (found == 0u)
                {
                    _single = at->m_edge;
                }

                found += 1u;
            }

            return found;
        }

        /**
         * @brief Empties every list, keeping its room.
         */
        void clear() D_NOEXCEPT
        {
            for (std::size_t index = 0u; index < m_lists.size(); ++index)
            {
                m_lists[index].clear();
            }

            return;
        }

        /**
         * @brief Exchanges two indices' lists and allocators.
         *
         * @param[in,out] _other  the other index.
         */
        void swap(
            DGraphAdjacency& _other
        ) D_NOEXCEPT
        {
            m_lists.swap(_other.m_lists);
            std::swap(m_allocator,
                      _other.m_allocator);

            return;
        }

    private:
        D_DELETED_FN(DGraphAdjacency(const DGraphAdjacency&))
        D_DELETED_FN(DGraphAdjacency& operator=(const DGraphAdjacency&))

        /**
         * @brief Makes room for one more entry in a list, doubling it when it
         *        is full.
         *
         * @param[in,out] _list  the list.
         */
        static void m_room(
            list_type& _list
        )
        {
            // a full list doubles, so that each entry costs O(1) on average
            if (_list.size() == _list.capacity())
            {
                _list.reserve((_list.capacity() == 0u)
                                  ? 4u
                                  : (2u * _list.capacity()));
            }

            return;
        }

        /**
         * @brief Enters a neighbour and an edge after the entries for the
         *        same neighbour.
         *
         * @pre The list has room.
         *
         * @param[in,out] _list       the list.
         * @param[in]     _neighbour  the neighbour.
         * @param[in]     _edge       the edge.
         */
        static void m_insert(
            list_type& _list,
            Index      _neighbour,
            Index      _edge
        ) D_NOEXCEPT
        {
            const entry made = { _neighbour,
                                 _edge };

            _list.insert(std::upper_bound(_list.begin(),
                                          _list.end(),
                                          _neighbour,
                                          entry_less()),
                         made);

            return;
        }

        /**
         * @brief Takes the entry of a neighbour and an edge out of a list.
         *
         * @param[in,out] _list       the list.
         * @param[in]     _neighbour  the neighbour.
         * @param[in]     _edge       the edge.
         */
        static void m_erase(
            list_type& _list,
            Index      _neighbour,
            Index      _edge
        ) D_NOEXCEPT
        {
            typename list_type::iterator at =
                std::lower_bound(_list.begin(),
                                 _list.end(),
                                 _neighbour,
                                 entry_less());

            // the entry for the neighbour that names the edge
            for (; ( (at != _list.end()) &&
                     (at->m_neighbour == _neighbour) ); ++at)
            {
                if (at->m_edge == _edge)
                {
                    _list.erase(at);

                    return;
                }
            }

            return;
        }

        Allocator                              m_allocator;
        std::vector<list_type, list_allocator> m_lists;
    };

NS_END  // internal


//==============================================================================
// 4.  ITERATION
//==============================================================================
//   The iterators hold handles, not places in storage, so a graph may grow
// while one walks it. Removing the element an iterator is at invalidates that
// iterator, as with std::list: take the next handle first. Used anyway, it
// ends the walk there.

// 4.1    Iterators
//------------------------------------------------------------------------------
// 4.1.1
// DGraphVertexIterator
//   class: walks a graph's vertices in the order they were added.
template<typename Graph>
class DGraphVertexIterator
{
public:
    // iterator_category
    //   type: an input iterator, its reference a handle by value.
    typedef std::input_iterator_tag iterator_category;

    // value_type
    //   type: a vertex's handle.
    typedef DGraphVertexId value_type;

    // difference_type
    //   type: a distance between two places in the walk.
    typedef std::ptrdiff_t difference_type;

    // pointer
    //   type: none, a handle being given by value.
    typedef void pointer;

    // reference
    //   type: the handle, by value.
    typedef DGraphVertexId reference;

    /**
     * @brief Makes an iterator past the end of nothing.
     */
    DGraphVertexIterator() D_NOEXCEPT
        : m_graph(D_NULLPTR),
          m_current()
    {}

    /**
     * @brief Makes an iterator at a vertex of a graph.
     *
     * @param[in] _graph    the graph.
     * @param[in] _current  the vertex; the handle that names nothing for the
     *                      end.
     */
    DGraphVertexIterator(
        const Graph*   _graph,
        DGraphVertexId _current
    ) D_NOEXCEPT
        : m_graph(_graph),
          m_current(_current)
    {}

    /**
     * @brief The vertex the iterator is at.
     *
     * @return its handle.
     */
    D_NODISCARD
    reference operator*() const D_NOEXCEPT
    {
        return m_current;
    }

    /**
     * @brief Moves to the vertex added next.
     *
     * @return this iterator.
     */
    DGraphVertexIterator& operator++() D_NOEXCEPT
    {
        m_current = m_graph->next_vertex(m_current);

        return *this;
    }

    /**
     * @brief Moves to the vertex added next.
     *
     * @return a copy of this iterator before it moved.
     */
    DGraphVertexIterator operator++(int) D_NOEXCEPT
    {
        const DGraphVertexIterator before = *this;

        ++(*this);

        return before;
    }

    /**
     * @brief Whether two iterators are at the same place.
     *
     * @param[in] _other  the other iterator.
     * @return `true` if they are at the same vertex, or both at the end.
     */
    D_NODISCARD
    bool operator==(
        const DGraphVertexIterator& _other
    ) const D_NOEXCEPT
    {
        return (m_current == _other.m_current);
    }

    /**
     * @brief Whether two iterators are at different places.
     *
     * @param[in] _other  the other iterator.
     * @return `true` if they are at different vertices.
     */
    D_NODISCARD
    bool operator!=(
        const DGraphVertexIterator& _other
    ) const D_NOEXCEPT
    {
        return !(*this == _other);
    }

private:
    const Graph*   m_graph;
    DGraphVertexId m_current;
};

// 4.1.2
// DGraphEdgeIterator
//   class: walks a graph's edges in the order they were added.
template<typename Graph>
class DGraphEdgeIterator
{
public:
    // iterator_category
    //   type: an input iterator, its reference a handle by value.
    typedef std::input_iterator_tag iterator_category;

    // value_type
    //   type: an edge's handle.
    typedef DGraphEdgeId value_type;

    // difference_type
    //   type: a distance between two places in the walk.
    typedef std::ptrdiff_t difference_type;

    // pointer
    //   type: none, a handle being given by value.
    typedef void pointer;

    // reference
    //   type: the handle, by value.
    typedef DGraphEdgeId reference;

    /**
     * @brief Makes an iterator past the end of nothing.
     */
    DGraphEdgeIterator() D_NOEXCEPT
        : m_graph(D_NULLPTR),
          m_current()
    {}

    /**
     * @brief Makes an iterator at an edge of a graph.
     *
     * @param[in] _graph    the graph.
     * @param[in] _current  the edge; the handle that names nothing for the
     *                      end.
     */
    DGraphEdgeIterator(
        const Graph* _graph,
        DGraphEdgeId _current
    ) D_NOEXCEPT
        : m_graph(_graph),
          m_current(_current)
    {}

    /**
     * @brief The edge the iterator is at.
     *
     * @return its handle.
     */
    D_NODISCARD
    reference operator*() const D_NOEXCEPT
    {
        return m_current;
    }

    /**
     * @brief Moves to the edge added next.
     *
     * @return this iterator.
     */
    DGraphEdgeIterator& operator++() D_NOEXCEPT
    {
        m_current = m_graph->next_edge(m_current);

        return *this;
    }

    /**
     * @brief Moves to the edge added next.
     *
     * @return a copy of this iterator before it moved.
     */
    DGraphEdgeIterator operator++(int) D_NOEXCEPT
    {
        const DGraphEdgeIterator before = *this;

        ++(*this);

        return before;
    }

    /**
     * @brief Whether two iterators are at the same place.
     *
     * @param[in] _other  the other iterator.
     * @return `true` if they are at the same edge, or both at the end.
     */
    D_NODISCARD
    bool operator==(
        const DGraphEdgeIterator& _other
    ) const D_NOEXCEPT
    {
        return (m_current == _other.m_current);
    }

    /**
     * @brief Whether two iterators are at different places.
     *
     * @param[in] _other  the other iterator.
     * @return `true` if they are at different edges.
     */
    D_NODISCARD
    bool operator!=(
        const DGraphEdgeIterator& _other
    ) const D_NOEXCEPT
    {
        return !(*this == _other);
    }

private:
    const Graph* m_graph;
    DGraphEdgeId m_current;
};

// 4.1.3
// DGraphIncidentIterator
//   class: walks a vertex's edges: those leaving it, those entering it, or
// every edge at it once, as the walk it was made with says.
template<typename Graph>
class DGraphIncidentIterator
{
public:
    // iterator_category
    //   type: an input iterator, its reference a handle by value.
    typedef std::input_iterator_tag iterator_category;

    // value_type
    //   type: an edge's handle.
    typedef DGraphEdgeId value_type;

    // difference_type
    //   type: a distance between two places in the walk.
    typedef std::ptrdiff_t difference_type;

    // pointer
    //   type: none, a handle being given by value.
    typedef void pointer;

    // reference
    //   type: the handle, by value.
    typedef DGraphEdgeId reference;

    /**
     * @brief Makes an iterator past the end of nothing.
     */
    DGraphIncidentIterator() D_NOEXCEPT
        : m_graph(D_NULLPTR),
          m_vertex(),
          m_current(),
          m_walk(internal::GRAPH_WALK_OUT)
    {}

    /**
     * @brief Makes an iterator at an edge of a vertex's walk.
     *
     * @param[in] _graph    the graph.
     * @param[in] _vertex   the vertex.
     * @param[in] _current  the edge; the handle that names nothing for the
     *                      end.
     * @param[in] _walk     internal::GRAPH_WALK_OUT, _IN or _BOTH.
     */
    DGraphIncidentIterator(
        const Graph*     _graph,
        DGraphVertexId   _vertex,
        DGraphEdgeId     _current,
        re_std::uint32_t _walk
    ) D_NOEXCEPT
        : m_graph(_graph),
          m_vertex(_vertex),
          m_current(_current),
          m_walk(_walk)
    {}

    /**
     * @brief The edge the iterator is at.
     *
     * @return its handle.
     */
    D_NODISCARD
    reference operator*() const D_NOEXCEPT
    {
        return m_current;
    }

    /**
     * @brief Moves to the next edge of the walk.
     *
     * @return this iterator.
     */
    DGraphIncidentIterator& operator++() D_NOEXCEPT
    {
        // the graph's step for the walk this iterator takes
        if (m_walk == internal::GRAPH_WALK_IN)
        {
            m_current = m_graph->next_in_edge(m_vertex,
                                              m_current);
        }
        else if (m_walk == internal::GRAPH_WALK_BOTH)
        {
            m_current = m_graph->next_incident_edge(m_vertex,
                                                    m_current);
        }
        else
        {
            m_current = m_graph->next_out_edge(m_vertex,
                                               m_current);
        }

        return *this;
    }

    /**
     * @brief Moves to the next edge of the walk.
     *
     * @return a copy of this iterator before it moved.
     */
    DGraphIncidentIterator operator++(int) D_NOEXCEPT
    {
        const DGraphIncidentIterator before = *this;

        ++(*this);

        return before;
    }

    /**
     * @brief Whether two iterators are at the same place.
     *
     * @param[in] _other  the other iterator.
     * @return `true` if they are at the same edge, or both at the end.
     */
    D_NODISCARD
    bool operator==(
        const DGraphIncidentIterator& _other
    ) const D_NOEXCEPT
    {
        return (m_current == _other.m_current);
    }

    /**
     * @brief Whether two iterators are at different places.
     *
     * @param[in] _other  the other iterator.
     * @return `true` if they are at different edges.
     */
    D_NODISCARD
    bool operator!=(
        const DGraphIncidentIterator& _other
    ) const D_NOEXCEPT
    {
        return !(*this == _other);
    }

private:
    const Graph*     m_graph;
    DGraphVertexId   m_vertex;
    DGraphEdgeId     m_current;
    re_std::uint32_t m_walk;
};

// 4.1.4
// DGraphChildIterator
//   class: walks a vertex's children: the target of each edge that leaves
// it, in the order the edges were added, self-loops passed over.
template<typename Graph>
class DGraphChildIterator
{
public:
    // iterator_category
    //   type: an input iterator, its reference a handle by value.
    typedef std::input_iterator_tag iterator_category;

    // value_type
    //   type: a vertex's handle.
    typedef DGraphVertexId value_type;

    // difference_type
    //   type: a distance between two places in the walk.
    typedef std::ptrdiff_t difference_type;

    // pointer
    //   type: none, a handle being given by value.
    typedef void pointer;

    // reference
    //   type: the handle, by value.
    typedef DGraphVertexId reference;

    /**
     * @brief Makes an iterator past the end of nothing.
     */
    DGraphChildIterator() D_NOEXCEPT
        : m_graph(D_NULLPTR),
          m_parent(),
          m_edge()
    {}

    /**
     * @brief Makes an iterator at an edge to one of a vertex's children.
     *
     * @param[in] _graph   the graph.
     * @param[in] _parent  the vertex whose children are walked.
     * @param[in] _edge    the edge to the child; the handle that names
     *                     nothing for the end.
     */
    DGraphChildIterator(
        const Graph*   _graph,
        DGraphVertexId _parent,
        DGraphEdgeId   _edge
    ) D_NOEXCEPT
        : m_graph(_graph),
          m_parent(_parent),
          m_edge(_edge)
    {}

    /**
     * @brief The child the iterator is at.
     *
     * @return its handle.
     */
    D_NODISCARD
    reference operator*() const D_NOEXCEPT
    {
        return m_graph->target(m_edge);
    }

    /**
     * @brief The edge that joins the parent to the child the iterator is at.
     *
     * @return its handle.
     */
    D_NODISCARD
    DGraphEdgeId edge() const D_NOEXCEPT
    {
        return m_edge;
    }

    /**
     * @brief Moves to the next child.
     *
     * @return this iterator.
     */
    DGraphChildIterator& operator++() D_NOEXCEPT
    {
        m_edge = m_graph->next_child_edge(m_parent,
                                          m_edge);

        return *this;
    }

    /**
     * @brief Moves to the next child.
     *
     * @return a copy of this iterator before it moved.
     */
    DGraphChildIterator operator++(int) D_NOEXCEPT
    {
        const DGraphChildIterator before = *this;

        ++(*this);

        return before;
    }

    /**
     * @brief Whether two iterators are at the same place.
     *
     * @param[in] _other  the other iterator.
     * @return `true` if they are at the same edge, or both at the end.
     */
    D_NODISCARD
    bool operator==(
        const DGraphChildIterator& _other
    ) const D_NOEXCEPT
    {
        return (m_edge == _other.m_edge);
    }

    /**
     * @brief Whether two iterators are at different places.
     *
     * @param[in] _other  the other iterator.
     * @return `true` if they are at different edges.
     */
    D_NODISCARD
    bool operator!=(
        const DGraphChildIterator& _other
    ) const D_NOEXCEPT
    {
        return !(*this == _other);
    }

private:
    const Graph*   m_graph;
    DGraphVertexId m_parent;
    DGraphEdgeId   m_edge;
};

// 4.2    Ranges
//------------------------------------------------------------------------------
// 4.2.1
// DGraphRange
//   class: a pair of iterators, for a range-based for loop from C++11 and an
// explicit loop at every level.
template<typename Iterator>
class DGraphRange
{
public:
    // iterator
    //   type: the iterators the range holds.
    typedef Iterator iterator;

    /**
     * @brief Makes a range.
     *
     * @param[in] _begin  where it starts.
     * @param[in] _end    where it ends.
     */
    DGraphRange(
        Iterator _begin,
        Iterator _end
    ) D_NOEXCEPT
        : m_begin(_begin),
          m_end(_end)
    {}

    /**
     * @brief Where the range starts.
     *
     * @return the first iterator.
     */
    D_NODISCARD
    Iterator begin() const D_NOEXCEPT
    {
        return m_begin;
    }

    /**
     * @brief Where the range ends.
     *
     * @return the iterator past the last element.
     */
    D_NODISCARD
    Iterator end() const D_NOEXCEPT
    {
        return m_end;
    }

    /**
     * @brief Whether the range has no element.
     *
     * @return `true` if it starts where it ends.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        return (m_begin == m_end);
    }

private:
    Iterator m_begin;
    Iterator m_end;
};


//==============================================================================
// 5.  THE GRAPH
//==============================================================================

// 5.1    DGraph
//------------------------------------------------------------------------------
// 5.1.1
// DGraph
//   class: a graph whose vertices carry Vertex values and whose edges carry
// Edge values, its storage from Allocator rebound to each thing it keeps, the
// rest of what it is from Options (DGraphDefaultOptions names each choice).
// Allocators behave as with the standard containers: copy construction asks
// select_on_container_copy_construction, assignment and swap follow the
// propagate_on_container_* traits, and two graphs swap only where their
// allocators compare equal or propagate on a swap.
//   Under a lock policy that locks, each call holds the graph's lock while it
// runs, a reading call the read lock and a changing one the write lock; a
// call over two graphs takes both, the one at the lower address first. A
// call that fails to lock, which a noexcept call cannot report, ends the
// program. Two calls are two holds: what a thread read with one may change
// before the next. Steps, ranges and the searches over a graph lock at each
// call they make, and a predicate the graph calls must not call the graph.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
class DGraph
{
private:
    typedef internal::DGraphIndexTraits<typename Options::index_type>
        index_traits;
    typedef internal::DGraphVertexSlot<typename Options::index_type>
        vertex_slot;
    typedef internal::DGraphEdgeSlot<typename Options::index_type>
        edge_slot;
    typedef internal::DGraphPool<typename Options::index_type>
        pool_type;
    typedef typename internal::graph_rebind_helper<Allocator,
                                                   vertex_slot>::type
        vertex_slot_allocator;
    typedef typename internal::graph_rebind_helper<Allocator,
                                                   edge_slot>::type
        edge_slot_allocator;
    typedef typename internal::graph_rebind_helper<
                Allocator,
                typename Options::index_type>::type
        index_allocator;
    typedef std::vector<vertex_slot, vertex_slot_allocator> vertex_slots;
    typedef std::vector<edge_slot, edge_slot_allocator>     edge_slots;
    typedef std::vector<typename Options::index_type,
                        index_allocator>                    index_vector;
    typedef internal::DGraphStore<Vertex, Allocator>        vertex_store;
    typedef internal::DGraphStore<Edge, Allocator>          edge_store;
    typedef internal::graph_allocator_helper<Allocator>     propagation;
    typedef internal::graph_kind_helper<Options>            kind_helper;
    typedef internal::graph_bound_helper<Options>           bound_helper;
    typedef internal::DGraphAdjacency<typename Options::adjacency_index,
                                      typename Options::index_type,
                                      Allocator>            adjacency;

    // a bound on depth needs paths that end, which only an acyclic kind
    // fixed in the type promises
    D_STATIC_ASSERT( ( (Options::max_depth == 0u) ||
                       ( (kind_helper::fixed) &&
                         ((kind_helper::flags &
                           kind_helper::acyclic) != 0u) ) ),
                    "a bound on a graph's depth needs a type fixed acyclic");

public:
    // vertex_type
    //   type: the value each vertex carries.
    typedef Vertex vertex_type;

    // edge_type
    //   type: the value each edge carries.
    typedef Edge edge_type;

    // allocator_type
    //   type: the allocator the graph rebinds for its storage.
    typedef Allocator allocator_type;

    // options_type
    //   type: the options the graph was made with.
    typedef Options options_type;

    // property_type
    //   type: the value the graph itself carries.
    typedef typename Options::property_type property_type;

    // index_type
    //   type: the unsigned integer of the slots' indices and generations.
    typedef typename Options::index_type index_type;

    // lock_policy_type
    //   type: what each call locks, and how.
    typedef typename Options::lock_policy lock_policy_type;

    // mutex_type
    //   type: the graph's lock.
    typedef typename lock_policy_type::mutex_type mutex_type;

    // read_lock_type
    //   type: what a reading call holds.
    typedef typename lock_policy_type::read_lock_type read_lock_type;

    // write_lock_type
    //   type: what a changing call holds.
    typedef typename lock_policy_type::write_lock_type write_lock_type;

    // size_type
    //   type: counts and bounds.
    typedef std::size_t size_type;

    // vertex_id
    //   type: a vertex's handle.
    typedef DGraphVertexId vertex_id;

    // edge_id
    //   type: an edge's handle.
    typedef DGraphEdgeId edge_id;

    // error_type
    //   type: why an operation was refused.
    typedef DGraphError::value error_type;

    // vertex_result
    //   type: a vertex's handle, or why none was made.
    typedef re_std::expected<vertex_id, error_type> vertex_result;

    // edge_result
    //   type: an edge's handle, or why none was made.
    typedef re_std::expected<edge_id, error_type> edge_result;

    // void_result
    //   type: done, or why not.
    typedef re_std::expected<void, error_type> void_result;

    // depth_result
    //   type: a count of edges along a path, or why there is none.
    typedef re_std::expected<size_type, error_type> depth_result;

    // vertex_iterator
    //   type: walks the vertices in the order they were added.
    typedef DGraphVertexIterator<DGraph> vertex_iterator;

    // edge_iterator
    //   type: walks the edges in the order they were added.
    typedef DGraphEdgeIterator<DGraph> edge_iterator;

    // incident_iterator
    //   type: walks a vertex's edges.
    typedef DGraphIncidentIterator<DGraph> incident_iterator;

    // child_iterator
    //   type: walks a vertex's children.
    typedef DGraphChildIterator<DGraph> child_iterator;

    // vertex_range
    //   type: every vertex, for a range-based for loop.
    typedef DGraphRange<vertex_iterator> vertex_range;

    // edge_range
    //   type: every edge, for a range-based for loop.
    typedef DGraphRange<edge_iterator> edge_range;

    // incident_range
    //   type: a vertex's edges, for a range-based for loop.
    typedef DGraphRange<incident_iterator> incident_range;

    // child_range
    //   type: a vertex's children, for a range-based for loop.
    typedef DGraphRange<child_iterator> child_range;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // size_interval
    //   type: the vertices a graph holds, as the interval protocol states it.
    typedef DClosedBounds<size_type,
                          0u,
                          bound_helper::vertices> size_interval;

    // depth_interval
    //   type: the length of the paths a graph keeps, as the interval protocol
    // states it.
    typedef DClosedBounds<size_type,
                          0u,
                          (bound_helper::depth == 0u)
                              ? bound_helper::limit
                              : bound_helper::depth> depth_interval;

    // multiplicity_interval
    //   type: the edges that join two vertices the same way, as the interval
    // protocol states it: at most one where the type fixes a simple kind.
    typedef DClosedBounds<size_type,
                          0u,
                          ( (kind_helper::fixed) &&
                            ((kind_helper::flags &
                              kind_helper::parallel) == 0u) )
                              ? 1u
                              : ( (bound_helper::parallel == 0u)
                                      ? bound_helper::limit
                                      : bound_helper::parallel )>
        multiplicity_interval;
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Makes an empty graph: directed and simple, or the kind the type
     *        fixes.
     */
    DGraph()
        : m_allocator(),
          m_flags(m_kind_of(DGraphFlag::directed)),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u),
          m_property(),
          m_adjacency(m_allocator),
          m_mutex()
    {}

    /**
     * @brief Makes an empty graph of a kind.
     *
     * @note The kind kept is normalize_flags(_flags). A type that fixes its
     *       kind has no graph made with flags: it does not compile.
     *
     * @param[in] _flags      DGraphFlag values, OR-ed.
     * @param[in] _allocator  the allocator to rebind for the storage.
     */
    explicit
    DGraph(
        unsigned int          _flags,
        const allocator_type& _allocator = allocator_type()
    )
        : m_allocator(_allocator),
          m_flags(m_kind_of(_flags)),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u),
          m_property(),
          m_adjacency(m_allocator),
          m_mutex()
    {
        D_STATIC_ASSERT((!kind_helper::fixed),
                        "a graph whose type fixes its kind takes no flags");
    }

    /**
     * @brief Makes an empty graph over an allocator: directed and simple, or
     *        the kind the type fixes.
     *
     * @param[in] _allocator  the allocator to rebind for the storage.
     */
    explicit
    DGraph(
        const allocator_type& _allocator
    )
        : m_allocator(_allocator),
          m_flags(m_kind_of(DGraphFlag::directed)),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u),
          m_property(),
          m_adjacency(m_allocator),
          m_mutex()
    {}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Makes a copy of a graph: its kind, its property, and every
     *        vertex and edge under the same handle, each value copied.
     *
     * @note A handle of the source names the matching element of the copy,
     *       and the copy iterates in the source's order. The source is read
     *       under its read lock.
     *
     * @param[in] _other  the graph to copy.
     * @post Where the allocator or a value's copy throws, everything made so
     *       far is destroyed and freed.
     */
    DGraph(
        const DGraph& _other
    )
        : DGraph(copy_tag(),
                 _other,
                 D_NULLPTR,
                 read_lock_type(_other.m_mutex))
    {}

    /**
     * @brief Makes a copy of a graph over an allocator.
     *
     * @param[in] _other      the graph to copy.
     * @param[in] _allocator  the allocator to rebind for the storage.
     * @post Where the allocator or a value's copy throws, everything made so
     *       far is destroyed and freed.
     */
    DGraph(
        const DGraph&         _other,
        const allocator_type& _allocator
    )
        : DGraph(copy_tag(),
                 _other,
                 &_allocator,
                 read_lock_type(_other.m_mutex))
    {}

    /**
     * @brief Takes another graph's contents, leaving it empty and of its
     *        kind.
     *
     * @param[in,out] _other  the graph to take from.
     * @post Handles of _other name the same elements, now in this graph.
     */
    DGraph(
        DGraph&& _other
    ) D_NOEXCEPT
        : DGraph(move_tag(),
                 _other,
                 D_NULLPTR,
                 write_lock_type(_other.m_mutex))
    {}

    /**
     * @brief Takes another graph's contents over an allocator: by taking its
     *        storage where the allocators compare equal, else by moving each
     *        value into storage of this one.
     *
     * @param[in,out] _other      the graph to take from; on the second path
     *                            its values are left moved from.
     * @param[in]     _allocator  the allocator to rebind for the storage.
     * @post On the second path, where the allocator or a value's move
     *       throws, everything made so far is destroyed and freed.
     */
    DGraph(
        DGraph&&              _other,
        const allocator_type& _allocator
    )
        : DGraph(move_tag(),
                 _other,
                 &_allocator,
                 write_lock_type(_other.m_mutex))
    {}
#else
    /**
     * @brief Makes a copy of a graph: its kind, its property, and every
     *        vertex and edge under the same handle, each value copied.
     *
     * @note A handle of the source names the matching element of the copy,
     *       and the copy iterates in the source's order. Below C++11 the
     *       source's kind, allocator and property are read before its lock
     *       is taken: no lock policy there locks.
     *
     * @param[in] _other  the graph to copy.
     * @post Where the allocator or a value's copy throws, everything made so
     *       far is destroyed and freed.
     */
    DGraph(
        const DGraph& _other
    )
        : m_allocator(propagation::select(_other.m_allocator)),
          m_flags(_other.m_flags),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u),
          m_property(_other.m_property),
          m_adjacency(m_allocator),
          m_mutex()
    {
        read_lock_type guard(_other.m_mutex);

        m_transfer(_other);
    }

    /**
     * @brief Makes a copy of a graph over an allocator.
     *
     * @param[in] _other      the graph to copy.
     * @param[in] _allocator  the allocator to rebind for the storage.
     * @post Where the allocator or a value's copy throws, everything made so
     *       far is destroyed and freed.
     */
    DGraph(
        const DGraph&         _other,
        const allocator_type& _allocator
    )
        : m_allocator(_allocator),
          m_flags(_other.m_flags),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u),
          m_property(_other.m_property),
          m_adjacency(m_allocator),
          m_mutex()
    {
        read_lock_type guard(_other.m_mutex);

        m_transfer(_other);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Destroys every value and frees the storage.
     */
    ~DGraph()
    {
        m_destroy_values();
    }

    /**
     * @brief Replaces the graph's contents, kind and property with a copy of
     *        another's.
     *
     * @note The graph keeps its allocator, unless the allocator propagates
     *       on copy assignment.
     *
     * @param[in] _other  the graph to copy.
     * @return this graph.
     * @post Where the copy throws, this graph is unchanged.
     */
    DGraph& operator=(
        const DGraph& _other
    )
    {
        // the copy is made first, so a throw leaves this graph as it was
        if (this != &_other)
        {
            DGraph copy(_other,
                        m_assign_allocator(_other));

            swap(copy);
        }

        return *this;
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Takes another graph's contents, kind and property.
     *
     * @note Where the allocators compare equal or propagate on move
     *       assignment, the storage changes hands; otherwise each value is
     *       moved into storage of this graph's allocator.
     *
     * @param[in,out] _other  the graph to take from.
     * @return this graph.
     */
    DGraph& operator=(
        DGraph&& _other
    ) D_NOEXCEPT_IF(propagation::on_move || propagation::always_equal)
    {
        // what this graph held goes with the temporary
        if (this != &_other)
        {
            DGraph taken(std::move(_other),
                         (propagation::on_move) ? _other.m_allocator
                                                : m_allocator);

            swap(taken);
        }

        return *this;
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Exchanges two graphs' contents, kinds and properties.
     *
     * @pre The allocators compare equal, or propagate on a swap.
     *
     * @param[in,out] _other  the other graph.
     * @post Handles keep naming their elements, now in the other graph.
     */
    void swap(
        DGraph& _other
    ) D_NOEXCEPT
    {
        // a graph swapped with itself is as it was, its lock taken never
        if (this == &_other)
        {
            return;
        }

        // the lower address first, so that two swaps cannot deadlock
        DGraph* const first  = (std::less<DGraph*>()(this,
                                                     &_other)) ? this
                                                               : &_other;
        DGraph* const second = (first == this) ? &_other
                                               : this;

        write_lock_type first_guard(first->m_mutex);
        write_lock_type second_guard(second->m_mutex);

        m_swap(_other);

        return;
    }

    /**
     * @brief The allocator the graph rebinds for its storage.
     *
     * @return a copy of it.
     */
    D_NODISCARD
    allocator_type get_allocator() const
    {
        read_lock_type guard(m_mutex);

        return m_allocator;
    }

    /**
     * @brief The kind a graph keeps of the flags asked for: those it
     *        understands, without a pair that contradicts itself.
     *
     * @param[in] _flags  DGraphFlag values, OR-ed.
     * @return the flags inside DGraphFlag::mask, with DGraphFlag::loops
     *         dropped beside DGraphFlag::acyclic (a self-loop is a cycle),
     *         and DGraphFlag::parallel dropped beside both DGraphFlag::acyclic
     *         and DGraphFlag::undirected (two edges joining the same two
     *         vertices are a cycle there).
     */
    D_NODISCARD
    static unsigned int normalize_flags(
        unsigned int _flags
    ) D_NOEXCEPT
    {
        const unsigned int acyclic    =
            static_cast<unsigned int>(DGraphFlag::acyclic);
        const unsigned int undirected =
            static_cast<unsigned int>(DGraphFlag::undirected);
        unsigned int       flags      =
            (_flags & static_cast<unsigned int>(DGraphFlag::mask));

        // an acyclic graph refuses self-loops, which are cycles
        if ((flags & acyclic) != 0u)
        {
            flags &= ~static_cast<unsigned int>(DGraphFlag::loops);

            // and, undirected, parallel edges, which are cycles too
            if ((flags & undirected) != 0u)
            {
                flags &= ~static_cast<unsigned int>(DGraphFlag::parallel);
            }
        }

        return flags;
    }

    /**
     * @brief Whether the type fixes the kind of every graph of it.
     *
     * @return `true` if Options fixes it.
     */
    D_NODISCARD
    static bool fixes_kind() D_NOEXCEPT
    {
        return kind_helper::fixed;
    }

    /**
     * @brief The kind the graph keeps.
     *
     * @return its DGraphFlag values, OR-ed.
     */
    D_NODISCARD
    unsigned int flags() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_flags;
    }

    /**
     * @brief Whether the graph is directed.
     *
     * @return `true` unless it keeps DGraphFlag::undirected.
     */
    D_NODISCARD
    bool is_directed() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return !m_has(DGraphFlag::undirected);
    }

    /**
     * @brief Whether two edges may join the same vertices.
     *
     * @return `true` if the graph keeps DGraphFlag::parallel.
     */
    D_NODISCARD
    bool allows_parallel_edges() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_has(DGraphFlag::parallel);
    }

    /**
     * @brief Whether an edge may join a vertex to itself.
     *
     * @return `true` if the graph keeps DGraphFlag::loops.
     */
    D_NODISCARD
    bool allows_self_loops() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_has(DGraphFlag::loops);
    }

    /**
     * @brief Whether the graph refuses every edge that would close a cycle.
     *
     * @return `true` if the graph keeps DGraphFlag::acyclic.
     */
    D_NODISCARD
    bool keeps_acyclic() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_has(DGraphFlag::acyclic);
    }

    /**
     * @brief The value the graph itself carries.
     *
     * @note The reference is read outside the graph's lock: under a lock
     *       policy that locks, what it names is the caller's to guard.
     *
     * @return a reference to it.
     */
    D_NODISCARD
    property_type& property() D_NOEXCEPT
    {
        return m_property;
    }

    /**
     * @brief The value the graph itself carries.
     *
     * @return a reference to it.
     */
    D_NODISCARD
    const property_type& property() const D_NOEXCEPT
    {
        return m_property;
    }

    /**
     * @brief The number of vertices.
     *
     * @return the count.
     */
    D_NODISCARD
    size_type vertex_count() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return static_cast<size_type>(m_vertex_pool.m_count);
    }

    /**
     * @brief The number of edges.
     *
     * @return the count.
     */
    D_NODISCARD
    size_type edge_count() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return static_cast<size_type>(m_edge_pool.m_count);
    }

    /**
     * @brief Whether the graph has no vertices, and so no edges.
     *
     * @return `true` if it has none.
     */
    D_NODISCARD
    bool empty() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_vertex_pool.m_count == 0u);
    }

    /**
     * @brief One past the greatest index a vertex handle of the graph can
     *        have: the size of a vector keyed by vertex index.
     *
     * @note It never shrinks: removing and clearing keep the slots they free.
     *
     * @return the bound.
     */
    D_NODISCARD
    size_type vertex_bound() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_vertex_slots.size();
    }

    /**
     * @brief One past the greatest index an edge handle of the graph can
     *        have: the size of a vector keyed by edge index.
     *
     * @return the bound, which never shrinks.
     */
    D_NODISCARD
    size_type edge_bound() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_edge_slots.size();
    }

    /**
     * @brief The most vertices a graph holds: its options' bound, where it
     *        sets one below the most slots its index type allows.
     *
     * @return the count: at most 2^32 - 2, for 32-bit indices.
     */
    D_NODISCARD
    static size_type max_vertex_count() D_NOEXCEPT
    {
        return bound_helper::vertices;
    }

    /**
     * @brief The most edge slots a graph makes, and so the most edges it
     *        holds.
     *
     * @return the count: 2^32 - 2, for 32-bit indices.
     */
    D_NODISCARD
    static size_type max_edge_count() D_NOEXCEPT
    {
        return bound_helper::limit;
    }

    /**
     * @brief The most edges that join two vertices the same way, where the
     *        graph allows parallel edges.
     *
     * @return the count; 0 for no bound.
     */
    D_NODISCARD
    static size_type max_parallel_edges() D_NOEXCEPT
    {
        return bound_helper::parallel;
    }

    /**
     * @brief The longest path, in edges, the graph keeps.
     *
     * @return the count; 0 for no bound.
     */
    D_NODISCARD
    static size_type max_depth() D_NOEXCEPT
    {
        return bound_helper::depth;
    }

    /**
     * @brief Makes room for a number of vertices and of edges in all, so
     *        that adding up to those counts allocates nothing.
     *
     * @param[in] _vertices  the vertices to make room for.
     * @param[in] _edges     the edges to make room for.
     * @return done; DGraphError::full if a count passes max_vertex_count or
     *         max_edge_count, with nothing reserved.
     * @post Where the allocator throws, the graph's contents are unchanged.
     */
    void_result reserve(
        size_type _vertices,
        size_type _edges
    )
    {
        write_lock_type guard(m_mutex);

        // neither pool makes more slots than its cap
        if ( (_vertices > max_vertex_count()) ||
             (_edges > max_edge_count()) )
        {
            return re_std::unexpected<error_type>(DGraphError::full);
        }

        m_vertex_slots.reserve(_vertices);
        m_edge_slots.reserve(_edges);
        m_vertex_store.reserve(static_cast<re_std::uint32_t>(_vertices));
        m_edge_store.reserve(static_cast<re_std::uint32_t>(_edges));

        return void_result();
    }

    /**
     * @brief Removes every vertex and edge, destroying their values, and keeps
     *        the room.
     *
     * @post Every handle of the graph names nothing, and no later element
     *       takes one over.
     */
    void clear() D_NOEXCEPT
    {
        write_lock_type guard(m_mutex);

        // each edge, then each vertex, from the front of its list
        while (m_edge_pool.m_first != index_traits::nil)
        {
            m_edge_store.destroy(m_edge_pool.m_first);
            m_release(m_edge_slots,
                      m_edge_pool,
                      m_edge_pool.m_first);
        }

        while (m_vertex_pool.m_first != index_traits::nil)
        {
            m_vertex_store.destroy(m_vertex_pool.m_first);
            m_release(m_vertex_slots,
                      m_vertex_pool,
                      m_vertex_pool.m_first);
        }

        m_adjacency.clear();

        return;
    }

    /**
     * @brief Adds a vertex carrying a copy of a value.
     *
     * @param[in] _value  the value.
     * @return the new vertex's handle, which iterates last; DGraphError::full
     *         if the graph holds max_vertex_count vertices, or has made as
     *         many slots as its index type allows and has none free.
     * @post Where the allocator or the value's copy throws, the graph is
     *       unchanged.
     */
    vertex_result add_vertex(
        const vertex_type& _value = vertex_type()
    )
    {
        write_lock_type guard(m_mutex);

        return m_add_vertex(internal::DGraphCopyValue<vertex_type>(_value));
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Adds a vertex carrying a value moved in.
     *
     * @param[in,out] _value  the value, left moved from.
     * @return the new vertex's handle, or DGraphError::full, as the copying
     *         add_vertex gives them.
     * @post Where the allocator or the value's move throws, the graph is
     *       unchanged.
     */
    vertex_result add_vertex(
        vertex_type&& _value
    )
    {
        write_lock_type guard(m_mutex);

        return m_add_vertex(
                   [&](vertex_store& _store, re_std::uint32_t _index)
                   {
                       _store.construct(_index,
                                        std::move(_value));
                   });
    }

    /**
     * @brief Adds a vertex carrying a value constructed in place.
     *
     * @param[in] _args  what vertex_type's constructor takes.
     * @return the new vertex's handle, or DGraphError::full, as add_vertex
     *         gives them.
     * @post Where the allocator or the constructor throws, the graph is
     *       unchanged.
     */
    template<typename... Args>
    vertex_result emplace_vertex(
        Args&&... _args
    )
    {
        write_lock_type guard(m_mutex);

        return m_add_vertex(
                   [&](vertex_store& _store, re_std::uint32_t _index)
                   {
                       _store.construct(_index,
                                        std::forward<Args>(_args)...);
                   });
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Removes a vertex, and every edge at it.
     *
     * @param[in] _vertex  the vertex.
     * @return `true` if it removed it; `false` if _vertex names no vertex of
     *         the graph, which is unchanged.
     * @post _vertex, its edges' handles, and references to their values are
     *       invalid.
     */
    bool remove_vertex(
        vertex_id _vertex
    ) D_NOEXCEPT
    {
        write_lock_type guard(m_mutex);

        // removing what is not there changes nothing
        if (!m_contains(_vertex))
        {
            return false;
        }

        const index_type index = m_at(_vertex);

        // each edge leaving it, then each edge entering it
        while (m_vertex_slots[index].m_out_first != index_traits::nil)
        {
            m_destroy_edge(m_vertex_slots[index].m_out_first);
        }

        while (m_vertex_slots[index].m_in_first != index_traits::nil)
        {
            m_destroy_edge(m_vertex_slots[index].m_in_first);
        }

        m_vertex_store.destroy(index);
        m_release(m_vertex_slots,
                  m_vertex_pool,
                  index);

        return true;
    }

    /**
     * @brief Whether a handle names a vertex of the graph.
     *
     * @param[in] _vertex  the handle.
     * @return `true` if it does.
     */
    D_NODISCARD
    bool contains(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_contains(_vertex);
    }

    /**
     * @brief A vertex's value.
     *
     * @param[in] _vertex  the vertex.
     * @pre m_contains(_vertex).
     * @return the value, which stays at its address while the vertex lives.
     */
    D_NODISCARD
    vertex_type& vertex(
        vertex_id _vertex
    ) D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        assert(m_contains(_vertex));

        return *m_vertex_store.at(_vertex.index());
    }

    /**
     * @brief A vertex's value, to read.
     *
     * @param[in] _vertex  the vertex.
     * @pre m_contains(_vertex).
     * @return the value.
     */
    D_NODISCARD
    const vertex_type& vertex(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        assert(m_contains(_vertex));

        return *m_vertex_store.at(_vertex.index());
    }

    /**
     * @brief The address of a vertex's value, or NULL for a handle that names
     *        no vertex: the checked form of vertex.
     *
     * @param[in] _vertex  the vertex.
     * @return the address, which holds while the vertex lives; NULL if
     *         _vertex names no vertex of the graph.
     */
    D_NODISCARD
    vertex_type* vertex_data(
        vertex_id _vertex
    ) D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_vertex)) ? m_vertex_store.at(_vertex.index())
                                   : D_NULLPTR;
    }

    /**
     * @brief The address of a vertex's value, to read, or NULL for a handle
     *        that names no vertex.
     *
     * @param[in] _vertex  the vertex.
     * @return the address; NULL if _vertex names no vertex of the graph.
     */
    D_NODISCARD
    const vertex_type* vertex_data(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_vertex)) ? m_vertex_store.at(_vertex.index())
                                   : D_NULLPTR;
    }

    /**
     * @brief The handle of the vertex that holds a slot.
     *
     * @param[in] _index  the slot.
     * @return its vertex's handle; the handle that names nothing if no vertex
     *         holds it, or it is not below vertex_bound.
     */
    D_NODISCARD
    vertex_id vertex_of_index(
        size_type _index
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        // only a live slot names a vertex
        if ( (_index >= m_vertex_slots.size()) ||
             (m_vertex_slots[_index].m_state != internal::GRAPH_LIVE) )
        {
            return vertex_id();
        }

        return m_vertex_id(static_cast<index_type>(_index));
    }

    /**
     * @brief The number of edges that leave a vertex: in an undirected graph,
     *        its degree.
     *
     * @param[in] _vertex  the vertex.
     * @return the count; 0 if _vertex names no vertex of the graph.
     */
    D_NODISCARD
    size_type out_degree(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        // what is not there has no edges
        if (!m_contains(_vertex))
        {
            return 0u;
        }

        const vertex_slot& slot = m_vertex_slots[m_at(_vertex)];

        return (m_is_directed())
                   ? static_cast<size_type>(slot.m_out_count)
                   : (static_cast<size_type>(slot.m_out_count) +
                      static_cast<size_type>(slot.m_in_count));
    }

    /**
     * @brief The number of edges that enter a vertex: in an undirected graph,
     *        its degree.
     *
     * @param[in] _vertex  the vertex.
     * @return the count; 0 if _vertex names no vertex of the graph.
     */
    D_NODISCARD
    size_type in_degree(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        // what is not there has no edges
        if (!m_contains(_vertex))
        {
            return 0u;
        }

        const vertex_slot& slot = m_vertex_slots[m_at(_vertex)];

        return (m_is_directed())
                   ? static_cast<size_type>(slot.m_in_count)
                   : (static_cast<size_type>(slot.m_out_count) +
                      static_cast<size_type>(slot.m_in_count));
    }

    /**
     * @brief A vertex's degree: the ends of edges at it, a self-loop counted
     *        twice.
     *
     * @param[in] _vertex  the vertex.
     * @return the degree; 0 if _vertex names no vertex of the graph.
     */
    D_NODISCARD
    size_type degree(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        // what is not there has no edges
        if (!m_contains(_vertex))
        {
            return 0u;
        }

        const vertex_slot& slot = m_vertex_slots[m_at(_vertex)];

        return (static_cast<size_type>(slot.m_out_count) +
                static_cast<size_type>(slot.m_in_count));
    }

    /**
     * @brief The first vertex, in the order they were added, a test accepts.
     *
     * @param[in] _predicate  called as _predicate(vertex_id,
     *                        const vertex_type&) until it returns `true`.
     * @return the vertex's handle; the handle that names nothing if the test
     *         accepts none.
     */
    template<typename Predicate>
    D_NODISCARD
    vertex_id find_vertex(
        Predicate _predicate
    ) const
    {
        read_lock_type guard(m_mutex);

        // each vertex in turn
        for (index_type index = m_vertex_pool.m_first;
             index != index_traits::nil;
             index = m_vertex_slots[index].m_next)
        {
            if (_predicate(m_vertex_id(index),
                           *m_vertex_store.at(index)))
            {
                return m_vertex_id(index);
            }
        }

        return vertex_id();
    }

    /**
     * @brief Adds an edge from one vertex to another, carrying a copy of a
     *        value.
     *
     * @note In an undirected graph the edge joins its endpoints both ways,
     *       and keeps them in the order given.
     *
     * @param[in] _from   its source.
     * @param[in] _to     its target.
     * @param[in] _value  its value.
     * @return the edge's handle, which iterates last among the graph's edges
     *         and among each endpoint's; else DGraphError::invalid_handle if
     *         an endpoint names no vertex of the graph, ::self_loop for a
     *         self-loop in a graph without DGraphFlag::loops, ::duplicate if
     *         the graph is simple and an edge joins the two that way already,
     *         or max_parallel_edges do, ::cycle if the graph keeps acyclic and
     *         the edge would close a cycle, ::too_deep if it would make a path
     *         longer than max_depth, or ::full if the graph has made
     *         max_edge_count slots and has none free.
     * @post Where the allocator or the value's copy throws, the graph is
     *       unchanged.
     */
    edge_result add_edge(
        vertex_id        _from,
        vertex_id        _to,
        const edge_type& _value = edge_type()
    )
    {
        write_lock_type guard(m_mutex);

        return m_add_edge(_from,
                          _to,
                          internal::DGraphCopyValue<edge_type>(_value));
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief Adds an edge from one vertex to another, carrying a value moved
     *        in.
     *
     * @param[in]     _from   its source.
     * @param[in]     _to     its target.
     * @param[in,out] _value  its value, left moved from where the edge is
     *                        made.
     * @return the edge's handle, or why none was made, as the copying
     *         add_edge gives them.
     * @post Where the allocator or the value's move throws, the graph is
     *       unchanged.
     */
    edge_result add_edge(
        vertex_id   _from,
        vertex_id   _to,
        edge_type&& _value
    )
    {
        write_lock_type guard(m_mutex);

        return m_add_edge(
                   _from,
                   _to,
                   [&](edge_store& _store, re_std::uint32_t _index)
                   {
                       _store.construct(_index,
                                        std::move(_value));
                   });
    }

    /**
     * @brief Adds an edge from one vertex to another, carrying a value
     *        constructed in place.
     *
     * @param[in] _from  its source.
     * @param[in] _to    its target.
     * @param[in] _args  what edge_type's constructor takes.
     * @return the edge's handle, or why none was made, as add_edge gives
     *         them.
     * @post Where the allocator or the constructor throws, the graph is
     *       unchanged.
     */
    template<typename... Args>
    edge_result emplace_edge(
        vertex_id _from,
        vertex_id _to,
        Args&&... _args
    )
    {
        write_lock_type guard(m_mutex);

        return m_add_edge(
                   _from,
                   _to,
                   [&](edge_store& _store, re_std::uint32_t _index)
                   {
                       _store.construct(_index,
                                        std::forward<Args>(_args)...);
                   });
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Removes an edge, destroying its value.
     *
     * @param[in] _edge  the edge.
     * @return `true` if it removed it; `false` if _edge names no edge of the
     *         graph, which is unchanged.
     * @post _edge, and references to its value, are invalid.
     */
    bool remove_edge(
        edge_id _edge
    ) D_NOEXCEPT
    {
        write_lock_type guard(m_mutex);

        // removing what is not there changes nothing
        if (!m_contains(_edge))
        {
            return false;
        }

        m_destroy_edge(m_at(_edge));

        return true;
    }

    /**
     * @brief Whether a handle names an edge of the graph.
     *
     * @param[in] _edge  the handle.
     * @return `true` if it does.
     */
    D_NODISCARD
    bool contains(
        edge_id _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_contains(_edge);
    }

    /**
     * @brief An edge's value.
     *
     * @param[in] _edge  the edge.
     * @pre m_contains(_edge).
     * @return the value, which stays at its address while the edge lives.
     */
    D_NODISCARD
    edge_type& edge(
        edge_id _edge
    ) D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        assert(m_contains(_edge));

        return *m_edge_store.at(_edge.index());
    }

    /**
     * @brief An edge's value, to read.
     *
     * @param[in] _edge  the edge.
     * @pre m_contains(_edge).
     * @return the value.
     */
    D_NODISCARD
    const edge_type& edge(
        edge_id _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        assert(m_contains(_edge));

        return *m_edge_store.at(_edge.index());
    }

    /**
     * @brief The address of an edge's value, or NULL for a handle that names
     *        no edge: the checked form of edge.
     *
     * @param[in] _edge  the edge.
     * @return the address, which holds while the edge lives; NULL if _edge
     *         names no edge of the graph.
     */
    D_NODISCARD
    edge_type* edge_data(
        edge_id _edge
    ) D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_edge)) ? m_edge_store.at(_edge.index())
                                 : D_NULLPTR;
    }

    /**
     * @brief The address of an edge's value, to read, or NULL for a handle
     *        that names no edge.
     *
     * @param[in] _edge  the edge.
     * @return the address; NULL if _edge names no edge of the graph.
     */
    D_NODISCARD
    const edge_type* edge_data(
        edge_id _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_edge)) ? m_edge_store.at(_edge.index())
                                 : D_NULLPTR;
    }

    /**
     * @brief The handle of the edge that holds a slot.
     *
     * @param[in] _index  the slot.
     * @return its edge's handle; the handle that names nothing if no edge
     *         holds it, or it is not below edge_bound.
     */
    D_NODISCARD
    edge_id edge_of_index(
        size_type _index
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        // only a live slot names an edge
        if ( (_index >= m_edge_slots.size()) ||
             (m_edge_slots[_index].m_state != internal::GRAPH_LIVE) )
        {
            return edge_id();
        }

        return m_edge_id(static_cast<index_type>(_index));
    }

    /**
     * @brief An edge's source: the endpoint it was given first.
     *
     * @param[in] _edge  the edge.
     * @return the source's handle; the handle that names nothing if _edge
     *         names no edge of the graph.
     */
    D_NODISCARD
    vertex_id source(
        edge_id _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_edge))
                   ? m_vertex_id(m_edge_slots[m_at(_edge)].m_source)
                   : vertex_id();
    }

    /**
     * @brief An edge's target: the endpoint it was given second.
     *
     * @param[in] _edge  the edge.
     * @return the target's handle; the handle that names nothing if _edge
     *         names no edge of the graph.
     */
    D_NODISCARD
    vertex_id target(
        edge_id _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_edge))
                   ? m_vertex_id(m_edge_slots[m_at(_edge)].m_target)
                   : vertex_id();
    }

    /**
     * @brief Where an edge met at one of its endpoints leads: the other
     *        endpoint, or the same vertex for a self-loop.
     *
     * @param[in] _edge    the edge.
     * @param[in] _vertex  one of its endpoints.
     * @return the other endpoint's handle; the handle that names nothing if
     *         _edge names no edge, or _vertex is not one of its endpoints.
     */
    D_NODISCARD
    vertex_id opposite(
        edge_id   _edge,
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        // a live edge, and a live vertex at one of its ends
        if ( (!m_contains(_edge)) ||
             (!m_contains(_vertex)) )
        {
            return vertex_id();
        }

        const edge_slot& slot = m_edge_slots[m_at(_edge)];

        // the end that is not the vertex given
        if (slot.m_source == m_at(_vertex))
        {
            return m_vertex_id(slot.m_target);
        }

        if (slot.m_target == m_at(_vertex))
        {
            return m_vertex_id(slot.m_source);
        }

        return vertex_id();
    }

    /**
     * @brief The first edge, in the order its endpoints' lists keep, from one
     *        vertex to another.
     *
     * @note In an undirected graph an edge given either way joins the two.
     *       The search walks the shorter of the lists that could hold it.
     *
     * @param[in] _from  the source.
     * @param[in] _to    the target.
     * @return the edge's handle; the handle that names nothing if no edge
     *         joins them that way, or an endpoint names no vertex.
     */
    D_NODISCARD
    edge_id find_edge(
        vertex_id _from,
        vertex_id _to
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        index_type first = index_traits::nil;

        // no edge joins what is not there
        if ( (!m_contains(_from))  ||
             (!m_contains(_to))    ||
             (m_between(m_at(_from),
                        m_at(_to),
                        index_traits::nil,
                        true,
                        first) == 0u) )
        {
            return edge_id();
        }

        return m_edge_id(first);
    }

    /**
     * @brief Whether an edge joins one vertex to another.
     *
     * @param[in] _from  the source.
     * @param[in] _to    the target; in an undirected graph, either way.
     * @return `true` if one does.
     */
    D_NODISCARD
    bool has_edge(
        vertex_id _from,
        vertex_id _to
    ) const D_NOEXCEPT
    {
        return !find_edge(_from,
                          _to).is_none();
    }

    /**
     * @brief The number of edges that join one vertex to another.
     *
     * @param[in] _from  the source.
     * @param[in] _to    the target; in an undirected graph, either way.
     * @return the count; 0 if an endpoint names no vertex.
     */
    D_NODISCARD
    size_type count_edges(
        vertex_id _from,
        vertex_id _to
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        index_type first = index_traits::nil;

        // no edge joins what is not there
        if ( (!m_contains(_from)) ||
             (!m_contains(_to)) )
        {
            return 0u;
        }

        return static_cast<size_type>(m_between(m_at(_from),
                                                m_at(_to),
                                                index_traits::nil,
                                                false,
                                                first));
    }

    /**
     * @brief The first edge leaving a vertex that a test accepts: the edge a
     *        label names, where the values are labels.
     *
     * @param[in] _from       the vertex.
     * @param[in] _predicate  called as _predicate(edge_id, const edge_type&)
     *                        on each edge out_edges gives, until it returns
     *                        `true`.
     * @return the edge's handle; the handle that names nothing if the test
     *         accepts none, or _from names no vertex.
     */
    template<typename Predicate>
    D_NODISCARD
    edge_id find_out_edge(
        vertex_id _from,
        Predicate _predicate
    ) const
    {
        read_lock_type guard(m_mutex);

        // each edge leaving it
        for (edge_id current =
            m_walk_first(_from,
                         m_walk_of(internal::GRAPH_WALK_OUT));
             !current.is_none();
             current =
                 m_walk_next(_from,
                             current,
                             m_walk_of(internal::GRAPH_WALK_OUT)))
        {
            if (_predicate(current,
                           *m_edge_store.at(current.index())))
            {
                return current;
            }
        }

        return edge_id();
    }

    /**
     * @brief Gives an edge new endpoints, keeping its handle and its value.
     *
     * @note The edge is checked as a new one would be, without itself. Given
     *       its own endpoints in its own order, it is left as it is.
     *
     * @param[in] _edge  the edge.
     * @param[in] _from  its new source.
     * @param[in] _to    its new target.
     * @return done; else DGraphError::invalid_handle if _edge names no edge
     *         or an endpoint no vertex, or ::self_loop, ::duplicate,
     *         ::cycle or ::too_deep as add_edge refuses an edge. On a refusal
     *         the graph is unchanged.
     * @post Where the endpoints change, the edge iterates last among its new
     *       endpoints' edges.
     */
    void_result reconnect_edge(
        edge_id   _edge,
        vertex_id _from,
        vertex_id _to
    )
    {
        write_lock_type guard(m_mutex);

        return m_reconnect(_edge,
                           _from,
                           _to);
    }

    /**
     * @brief Turns a directed edge around.
     *
     * @param[in] _edge  the edge.
     * @return done; else DGraphError::invalid_handle if _edge names no edge of
     *         the graph, ::not_directed if the graph is undirected, or
     *         ::duplicate, ::cycle or ::too_deep as reconnect_edge refuses
     *         the turned edge. On a refusal the graph is unchanged.
     */
    void_result reverse_edge(
        edge_id _edge
    )
    {
        write_lock_type guard(m_mutex);

        // a live edge to turn
        if (!m_contains(_edge))
        {
            return re_std::unexpected<error_type>(
                       DGraphError::invalid_handle);
        }

        // an undirected edge has no direction to turn
        if (!m_is_directed())
        {
            return re_std::unexpected<error_type>(DGraphError::not_directed);
        }

        const edge_slot& slot = m_edge_slots[m_at(_edge)];

        return m_reconnect(_edge,
                           m_vertex_id(slot.m_target),
                           m_vertex_id(slot.m_source));
    }

    /**
     * @brief The vertex added first.
     *
     * @return its handle; the handle that names nothing if there are none.
     */
    D_NODISCARD
    vertex_id first_vertex() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_vertex_id_or_none(m_vertex_pool.m_first);
    }

    /**
     * @brief The vertex added last.
     *
     * @return its handle; the handle that names nothing if there are none.
     */
    D_NODISCARD
    vertex_id last_vertex() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_vertex_id_or_none(m_vertex_pool.m_last);
    }

    /**
     * @brief The vertex added after another.
     *
     * @param[in] _vertex  the current vertex.
     * @return its successor's handle; the handle that names nothing if it is
     *         the last, or names no vertex of the graph.
     */
    D_NODISCARD
    vertex_id next_vertex(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_vertex))
                   ? m_vertex_id_or_none(
                         m_vertex_slots[m_at(_vertex)].m_next)
                   : vertex_id();
    }

    /**
     * @brief The vertex added before another.
     *
     * @param[in] _vertex  the current vertex.
     * @return its predecessor's handle; the handle that names nothing if it
     *         is the first, or names no vertex of the graph.
     */
    D_NODISCARD
    vertex_id prev_vertex(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_vertex))
                   ? m_vertex_id_or_none(
                         m_vertex_slots[m_at(_vertex)].m_prev)
                   : vertex_id();
    }

    /**
     * @brief The edge added first.
     *
     * @return its handle; the handle that names nothing if there are none.
     */
    D_NODISCARD
    edge_id first_edge() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_edge_id_or_none(m_edge_pool.m_first);
    }

    /**
     * @brief The edge added last.
     *
     * @return its handle; the handle that names nothing if there are none.
     */
    D_NODISCARD
    edge_id last_edge() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_edge_id_or_none(m_edge_pool.m_last);
    }

    /**
     * @brief The edge added after another.
     *
     * @param[in] _edge  the current edge.
     * @return its successor's handle; the handle that names nothing if it is
     *         the last, or names no edge of the graph.
     */
    D_NODISCARD
    edge_id next_edge(
        edge_id _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_edge))
                   ? m_edge_id_or_none(m_edge_slots[m_at(_edge)].m_next)
                   : edge_id();
    }

    /**
     * @brief The edge added before another.
     *
     * @param[in] _edge  the current edge.
     * @return its predecessor's handle; the handle that names nothing if it
     *         is the first, or names no edge of the graph.
     */
    D_NODISCARD
    edge_id prev_edge(
        edge_id _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_edge))
                   ? m_edge_id_or_none(m_edge_slots[m_at(_edge)].m_prev)
                   : edge_id();
    }

    /**
     * @brief The first edge leaving a vertex: in a directed graph the first
     *        edge whose source it is, in an undirected one the first edge at
     *        it.
     *
     * @param[in] _vertex  the vertex.
     * @return the edge's handle; the handle that names nothing if none
     *         leaves it, or it names no vertex of the graph.
     */
    D_NODISCARD
    edge_id first_out_edge(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_walk_first(_vertex,
                            m_walk_of(internal::GRAPH_WALK_OUT));
    }

    /**
     * @brief The edge leaving a vertex after another.
     *
     * @param[in] _vertex  the vertex.
     * @param[in] _edge    the current edge, one that leaves it.
     * @return the next edge's handle; the handle that names nothing at the
     *         end, where _vertex or _edge names nothing, or where _edge does
     *         not leave _vertex.
     */
    D_NODISCARD
    edge_id next_out_edge(
        vertex_id _vertex,
        edge_id   _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_walk_next(_vertex,
                           _edge,
                           m_walk_of(internal::GRAPH_WALK_OUT));
    }

    /**
     * @brief The first edge entering a vertex: in a directed graph the first
     *        edge whose target it is, in an undirected one the first edge at
     *        it.
     *
     * @param[in] _vertex  the vertex.
     * @return the edge's handle; the handle that names nothing if none
     *         enters it, or it names no vertex of the graph.
     */
    D_NODISCARD
    edge_id first_in_edge(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_walk_first(_vertex,
                            m_walk_of(internal::GRAPH_WALK_IN));
    }

    /**
     * @brief The edge entering a vertex after another.
     *
     * @param[in] _vertex  the vertex.
     * @param[in] _edge    the current edge, one that enters it.
     * @return the next edge's handle; the handle that names nothing at the
     *         end, where _vertex or _edge names nothing, or where _edge does
     *         not enter _vertex.
     */
    D_NODISCARD
    edge_id next_in_edge(
        vertex_id _vertex,
        edge_id   _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_walk_next(_vertex,
                           _edge,
                           m_walk_of(internal::GRAPH_WALK_IN));
    }

    /**
     * @brief The first edge at a vertex, whichever way it goes: the edges it
     *        is the source of, then those it is only the target of, each
     *        once.
     *
     * @param[in] _vertex  the vertex.
     * @return the edge's handle; the handle that names nothing if it has no
     *         edges, or it names no vertex of the graph.
     */
    D_NODISCARD
    edge_id first_incident_edge(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_walk_first(_vertex,
                            internal::GRAPH_WALK_BOTH);
    }

    /**
     * @brief The edge at a vertex after another.
     *
     * @param[in] _vertex  the vertex.
     * @param[in] _edge    the current edge, one at it.
     * @return the next edge's handle; the handle that names nothing at the
     *         end, where _vertex or _edge names nothing, or where _edge is not
     *         at _vertex.
     */
    D_NODISCARD
    edge_id next_incident_edge(
        vertex_id _vertex,
        edge_id   _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return m_walk_next(_vertex,
                           _edge,
                           internal::GRAPH_WALK_BOTH);
    }

    /**
     * @brief The first vertex, in the order they were added, that no edge
     *        from another vertex enters: the first root of the forest an
     *        acyclic graph is.
     *
     * @return its handle; the handle that names nothing if there is none.
     */
    D_NODISCARD
    vertex_id root() const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        // each vertex in turn, until one without a parent
        for (index_type index = m_vertex_pool.m_first;
             index != index_traits::nil;
             index = m_vertex_slots[index].m_next)
        {
            if (m_parent_of(index) == index_traits::nil)
            {
                return m_vertex_id(index);
            }
        }

        return vertex_id();
    }

    /**
     * @brief The root of a vertex's tree: where its parent, its parent's
     *        parent and so on end.
     *
     * @param[in] _vertex  the vertex.
     * @return the root's handle, the vertex's own where it has no parent;
     *         the handle that names nothing if _vertex names no vertex of the
     *         graph, or if its parents close a cycle.
     */
    D_NODISCARD
    vertex_id root(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        // what is not there has no root
        if (!m_contains(_vertex))
        {
            return vertex_id();
        }

        index_type at = m_at(_vertex);

        // up from parent to parent: more steps than vertices close a cycle
        for (size_type step = 0u;
             step < static_cast<size_type>(m_vertex_pool.m_count);
             ++step)
        {
            const index_type above = m_parent_of(at);

            if (above == index_traits::nil)
            {
                return m_vertex_id(at);
            }

            at = above;
        }

        return vertex_id();
    }

    /**
     * @brief A vertex's parent: the source of the first edge, in the order
     *        they entered it, that enters it from another vertex.
     *
     * @note In a forest each vertex has one at most; in a DAG this is the
     *       first of them.
     *
     * @param[in] _vertex  the vertex.
     * @return the parent's handle; the handle that names nothing for a root,
     *         or if _vertex names no vertex of the graph.
     */
    D_NODISCARD
    vertex_id parent(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_vertex))
                   ? m_vertex_id_or_none(m_parent_of(m_at(_vertex)))
                   : vertex_id();
    }

    /**
     * @brief A vertex's children: the target of each edge that leaves it,
     *        in the order the edges were added, self-loops passed over.
     *
     * @param[in] _vertex  the vertex.
     * @return the range; empty if _vertex names no vertex of the graph.
     */
    D_NODISCARD
    child_range children(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        return child_range(child_iterator(this,
                                          _vertex,
                                          first_child_edge(_vertex)),
                           child_iterator(this,
                                          _vertex,
                                          edge_id()));
    }

    /**
     * @brief The first edge from a vertex to one of its children.
     *
     * @param[in] _vertex  the vertex.
     * @return the edge's handle; the handle that names nothing if it has no
     *         child, or if _vertex names no vertex of the graph.
     */
    D_NODISCARD
    edge_id first_child_edge(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        return (m_contains(_vertex))
                   ? m_edge_id_or_none(m_skip_child_loops(
                         m_vertex_slots[m_at(_vertex)].m_out_first))
                   : edge_id();
    }

    /**
     * @brief The edge from a vertex to its next child.
     *
     * @param[in] _vertex  the vertex.
     * @param[in] _edge    an edge from it to a child.
     * @return the next such edge's handle; the handle that names nothing
     *         after the last, or if either handle names nothing of the graph
     *         or _edge does not leave _vertex.
     */
    D_NODISCARD
    edge_id next_child_edge(
        vertex_id _vertex,
        edge_id   _edge
    ) const D_NOEXCEPT
    {
        read_lock_type guard(m_mutex);

        // a live vertex, and a live edge that leaves it
        if ( (!m_contains(_vertex))  ||
             (!m_contains(_edge))    ||
             (m_edge_slots[m_at(_edge)].m_source != m_at(_vertex)) )
        {
            return edge_id();
        }

        return m_edge_id_or_none(m_skip_child_loops(
                   m_edge_slots[m_at(_edge)].m_out_next));
    }

    /**
     * @brief A vertex's depth: the edges along the longest path that ends
     *        at it. On a forest, the edges between it and its root.
     *
     * @param[in] _vertex  the vertex.
     * @return the count, 0 for a vertex no edge from another enters;
     *         DGraphError::invalid_handle if _vertex names no vertex of the
     *         graph, or ::cycle if a cycle leads to it.
     */
    D_NODISCARD
    depth_result depth(
        vertex_id _vertex
    ) const
    {
        read_lock_type guard(m_mutex);

        // what is not there has no depth
        if (!m_contains(_vertex))
        {
            return re_std::unexpected<error_type>(
                       DGraphError::invalid_handle);
        }

        bool            cyclic = false;
        const size_type length = m_longest(m_at(_vertex),
                                           true,
                                           index_traits::nil,
                                           cyclic);

        // a cycle has no longest path
        if (cyclic)
        {
            return re_std::unexpected<error_type>(DGraphError::cycle);
        }

        return depth_result(length);
    }

    /**
     * @brief The edges along the shortest path from one vertex down to
     *        another, following edges from source to target.
     *
     * @param[in] _vertex  the vertex the path ends at.
     * @param[in] _from    the vertex it starts at.
     * @return the count, 0 where they are one vertex;
     *         DGraphError::invalid_handle if either names no vertex of the
     *         graph, or ::unreached if no path leads from _from to _vertex.
     */
    D_NODISCARD
    depth_result depth_from(
        vertex_id _vertex,
        vertex_id _from
    ) const
    {
        read_lock_type guard(m_mutex);

        // both must be there
        if ( (!m_contains(_vertex)) ||
             (!m_contains(_from)) )
        {
            return re_std::unexpected<error_type>(
                       DGraphError::invalid_handle);
        }

        const index_type                sought = m_at(_vertex);
        std::map<index_type, size_type> reached;
        std::vector<index_type>         queue(1u,
                                              m_at(_from));

        reached[m_at(_from)] = 0u;

        // breadth first, each vertex once, until the one sought is met
        for (size_type next = 0u; next < queue.size(); ++next)
        {
            const index_type here     = queue[next];
            const size_type  distance = reached[here];

            if (here == sought)
            {
                return depth_result(distance);
            }

            for (index_type edge = m_vertex_slots[here].m_out_first;
                 edge != index_traits::nil;
                 edge = m_edge_slots[edge].m_out_next)
            {
                const index_type there = m_edge_slots[edge].m_target;

                if (reached.find(there) == reached.end())
                {
                    reached[there] = distance + 1u;
                    queue.push_back(there);
                }
            }
        }

        return re_std::unexpected<error_type>(DGraphError::unreached);
    }

    /**
     * @brief Every vertex, in the order they were added.
     *
     * @return the range.
     */
    D_NODISCARD
    vertex_range vertices() const D_NOEXCEPT
    {
        return vertex_range(vertex_iterator(this,
                                            first_vertex()),
                            vertex_iterator(this,
                                            vertex_id()));
    }

    /**
     * @brief Every edge, in the order they were added.
     *
     * @return the range.
     */
    D_NODISCARD
    edge_range edges() const D_NOEXCEPT
    {
        return edge_range(edge_iterator(this,
                                        first_edge()),
                          edge_iterator(this,
                                        edge_id()));
    }

    /**
     * @brief The edges leaving a vertex, as first_out_edge and next_out_edge
     *        give them.
     *
     * @param[in] _vertex  the vertex.
     * @return the range; empty if it names no vertex of the graph.
     */
    D_NODISCARD
    incident_range out_edges(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        return m_range(_vertex,
                       first_out_edge(_vertex),
                       internal::GRAPH_WALK_OUT);
    }

    /**
     * @brief The edges entering a vertex, as first_in_edge and next_in_edge
     *        give them.
     *
     * @param[in] _vertex  the vertex.
     * @return the range; empty if it names no vertex of the graph.
     */
    D_NODISCARD
    incident_range in_edges(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        return m_range(_vertex,
                       first_in_edge(_vertex),
                       internal::GRAPH_WALK_IN);
    }

    /**
     * @brief Every edge at a vertex, each once, as first_incident_edge and
     *        next_incident_edge give them.
     *
     * @param[in] _vertex  the vertex.
     * @return the range; empty if it names no vertex of the graph.
     */
    D_NODISCARD
    incident_range incident_edges(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        return m_range(_vertex,
                       first_incident_edge(_vertex),
                       internal::GRAPH_WALK_BOTH);
    }

private:
    /**
     * @brief A pool with no element and no free slot.
     *
     * @return the pool.
     */
    static pool_type m_empty_pool() D_NOEXCEPT
    {
        const pool_type pool = { 0u,
                                 index_traits::nil,
                                 index_traits::nil,
                                 index_traits::nil };

        return pool;
    }

    /**
     * @brief The allocator a copy assignment leaves this graph with.
     *
     * @param[in] _other  the graph copied.
     * @return _other's allocator where it propagates on copy assignment;
     *         this graph's otherwise.
     */
    allocator_type m_assign_allocator(
        const DGraph& _other
    ) const
    {
        return (propagation::on_copy) ? _other.m_allocator : m_allocator;
    }

    /**
     * @brief Whether the graph keeps a flag: a constant where the type fixes
     *        the kind.
     *
     * @param[in] _flag  the flag.
     * @return `true` if it does.
     */
    bool m_has(
        DGraphFlag::value _flag
    ) const D_NOEXCEPT
    {
        const unsigned int flag = static_cast<unsigned int>(_flag);

        return (kind_helper::fixed) ? ((kind_helper::flags & flag) != 0u)
                                    : ((m_flags & flag) != 0u);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // copy_tag
    //   struct: selects the copying constructor the public ones delegate to.
    struct copy_tag
    {};

    // move_tag
    //   struct: selects the moving constructor the public ones delegate to.
    struct move_tag
    {};

    /**
     * @brief Makes a copy of a graph while its read lock is held.
     *
     * @param[in] _tag        selects this constructor.
     * @param[in] _other      the graph to copy.
     * @param[in] _allocator  the allocator to rebind; D_NULLPTR for the one
     *                        _other's selects for a copy.
     * @param[in] _lock       _other's read lock, held until this returns.
     */
    DGraph(
        copy_tag              _tag,
        const DGraph&         _other,
        const allocator_type* _allocator,
        const read_lock_type& _lock
    )
        : m_allocator((_allocator != D_NULLPTR)
                          ? *_allocator
                          : propagation::select(_other.m_allocator)),
          m_flags(_other.m_flags),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u),
          m_property(_other.m_property),
          m_adjacency(m_allocator),
          m_mutex()
    {
        (void)_tag;
        (void)_lock;

        m_transfer(_other);
    }

    /**
     * @brief Takes a graph's contents while its write lock is held: its
     *        storage, where no allocator is given or the two compare equal,
     *        else each value moved into storage of the one given.
     *
     * @param[in]     _tag        selects this constructor.
     * @param[in,out] _other      the graph to take from.
     * @param[in]     _allocator  the allocator to rebind; D_NULLPTR for
     *                            _other's own.
     * @param[in]     _lock       _other's write lock, held until this
     *                            returns.
     */
    DGraph(
        move_tag               _tag,
        DGraph&                _other,
        const allocator_type*  _allocator,
        const write_lock_type& _lock
    )
        : m_allocator((_allocator != D_NULLPTR) ? *_allocator
                                                : _other.m_allocator),
          m_flags(_other.m_flags),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u),
          m_property(),
          m_adjacency(m_allocator),
          m_mutex()
    {
        (void)_tag;
        (void)_lock;

        // its own allocator, or one equal: the storage changes hands
        if ( (_allocator == D_NULLPTR) ||
             (m_allocator == _other.m_allocator) )
        {
            m_swap(_other);

            return;
        }

        m_transfer(_other);

        using std::swap;
        swap(m_property,
             _other.m_property);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief The kind a graph of this type keeps of the flags asked for: the
     *        one the type fixes, or the flags normalized.
     *
     * @param[in] _flags  DGraphFlag values, OR-ed.
     * @return the kind.
     */
    static unsigned int m_kind_of(
        unsigned int _flags
    ) D_NOEXCEPT
    {
        return (kind_helper::fixed) ? kind_helper::flags
                                    : normalize_flags(_flags);
    }

    /**
     * @brief Whether the graph is directed, without the lock.
     *
     * @return `true` unless it keeps DGraphFlag::undirected.
     */
    bool m_is_directed() const D_NOEXCEPT
    {
        return !m_has(DGraphFlag::undirected);
    }

    /**
     * @brief A handle's slot, as the index type.
     *
     * @pre The handle names a live element: its index fits.
     *
     * @param[in] _handle  the handle.
     * @return its index.
     */
    template<typename Tag>
    static index_type m_at(
        DGraphHandle<Tag> _handle
    ) D_NOEXCEPT
    {
        return static_cast<index_type>(_handle.index());
    }

    /**
     * @brief Whether a handle names a vertex of the graph, without the lock.
     *
     * @param[in] _vertex  the handle.
     * @return `true` if it does.
     */
    bool m_contains(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        return ( (_vertex.index() < m_vertex_slots.size())  &&
                 (m_vertex_slots[_vertex.index()].m_state ==
                  internal::GRAPH_LIVE)                     &&
                 (static_cast<re_std::uint32_t>(
                      m_vertex_slots[_vertex.index()].m_generation) ==
                  _vertex.generation()) );
    }

    /**
     * @brief Whether a handle names an edge of the graph, without the lock.
     *
     * @param[in] _edge  the handle.
     * @return `true` if it does.
     */
    bool m_contains(
        edge_id _edge
    ) const D_NOEXCEPT
    {
        return ( (_edge.index() < m_edge_slots.size())  &&
                 (m_edge_slots[_edge.index()].m_state ==
                  internal::GRAPH_LIVE)                 &&
                 (static_cast<re_std::uint32_t>(
                      m_edge_slots[_edge.index()].m_generation) ==
                  _edge.generation()) );
    }

    /**
     * @brief Exchanges two graphs' contents, kinds and properties, without
     *        their locks.
     *
     * @param[in,out] _other  the other graph.
     */
    void m_swap(
        DGraph& _other
    ) D_NOEXCEPT
    {
        using std::swap;

        swap(m_flags,
             _other.m_flags);
        m_vertex_slots.swap(_other.m_vertex_slots);
        m_edge_slots.swap(_other.m_edge_slots);
        m_vertex_store.swap(_other.m_vertex_store);
        m_edge_store.swap(_other.m_edge_store);
        swap(m_vertex_pool,
             _other.m_vertex_pool);
        swap(m_edge_pool,
             _other.m_edge_pool);
        m_stack.swap(_other.m_stack);
        swap(m_epoch,
             _other.m_epoch);
        swap(m_property,
             _other.m_property);
        m_adjacency.swap(_other.m_adjacency);

        // the allocator goes with the contents where it propagates
        if (propagation::on_swap)
        {
            swap(m_allocator,
                 _other.m_allocator);
        }

        return;
    }

    /**
     * @brief Gives an edge new endpoints, without the lock: reconnect_edge's
     *        work.
     *
     * @param[in] _edge  the edge.
     * @param[in] _from  its new source.
     * @param[in] _to    its new target.
     * @return as reconnect_edge.
     */
    void_result m_reconnect(
        edge_id   _edge,
        vertex_id _from,
        vertex_id _to
    )
    {
        // a live edge, and live vertices to move it to
        if ( (!m_contains(_edge))  ||
             (!m_contains(_from))  ||
             (!m_contains(_to)) )
        {
            return re_std::unexpected<error_type>(
                       DGraphError::invalid_handle);
        }

        const index_type index = m_at(_edge);

        // given its own endpoints, in its own order, it stays as it is
        if ( (m_edge_slots[index].m_source == m_at(_from)) &&
             (m_edge_slots[index].m_target == m_at(_to)) )
        {
            return void_result();
        }

        const void_result accepted = m_check_edge(m_at(_from),
                                                  m_at(_to),
                                                  index);

        // an edge the graph's kind refuses
        if (!accepted.has_value())
        {
            return accepted;
        }

        m_adjacency.prepare_edge(m_at(_from),
                                 m_at(_to),
                                 !m_is_directed());
        m_unlink_edge(index);
        m_edge_slots[index].m_source = m_at(_from);
        m_edge_slots[index].m_target = m_at(_to);
        m_link_edge(index);

        return void_result();
    }

    /**
     * @brief A vertex's parent: the source of the first edge in its in-list
     *        that is not a self-loop.
     *
     * @param[in] _vertex  the vertex's slot.
     * @return the parent's slot; nil for none.
     */
    index_type m_parent_of(
        index_type _vertex
    ) const D_NOEXCEPT
    {
        // each edge entering it, until one from another vertex
        for (index_type edge = m_vertex_slots[_vertex].m_in_first;
             edge != index_traits::nil;
             edge = m_edge_slots[edge].m_in_next)
        {
            if (m_edge_slots[edge].m_source != _vertex)
            {
                return m_edge_slots[edge].m_source;
            }
        }

        return index_traits::nil;
    }

    /**
     * @brief Passes over the self-loops in an out-list.
     *
     * @param[in] _edge  the edge to start at; nil for none.
     * @return the first edge from there that is not a self-loop; nil for
     *         none.
     */
    index_type m_skip_child_loops(
        index_type _edge
    ) const D_NOEXCEPT
    {
        index_type current = _edge;

        // a self-loop leads to no child
        while ( (current != index_traits::nil) &&
                (m_edge_slots[current].m_source ==
                 m_edge_slots[current].m_target) )
        {
            current = m_edge_slots[current].m_out_next;
        }

        return current;
    }

    // path_frame
    //   struct: a vertex on m_longest's path: its slot, the next edge of
    // its list to follow, and the longest path found from it so far.
    struct path_frame
    {
        index_type m_vertex;
        index_type m_edge;
        size_type  m_best;
    };

    /**
     * @brief The edges along the longest path that ends at a vertex, or that
     *        starts at one, each edge from source to target.
     *
     * @note Each vertex the paths reach is looked at once, its answer kept.
     *
     * @param[in]  _vertex    the vertex's slot.
     * @param[in]  _ending    `true` for the paths that end at it, `false`
     *                        for those that start at it.
     * @param[in]  _ignored   an edge left out; nil for none.
     * @param[out] _cyclic    set to `true` if a cycle was met, and left as it
     *                        was otherwise.
     * @return the count; 0 where a cycle was met.
     */
    size_type m_longest(
        index_type _vertex,
        bool       _ending,
        index_type _ignored,
        bool&      _cyclic
    ) const
    {
        // a vertex's answer, once found; the most a count is, while open
        const size_type                 open  = ~static_cast<size_type>(0u);
        std::map<index_type, size_type> best;
        std::vector<path_frame>         path;
        const path_frame                first = { _vertex,
                                                  m_list_first(_vertex,
                                                               _ending),
                                                  0u };

        best[_vertex] = open;
        path.push_back(first);

        // depth first, each vertex's answer made when its list is done
        while (!path.empty())
        {
            path_frame& top  = path.back();
            bool        went = false;

            while ( (!went) &&
                    (top.m_edge != index_traits::nil) )
            {
                const index_type edge = top.m_edge;
                const edge_slot& slot = m_edge_slots[edge];
                const index_type next = (_ending) ? slot.m_source
                                                  : slot.m_target;

                top.m_edge = (_ending) ? slot.m_in_next
                                       : slot.m_out_next;

                // the edge left out, and self-loops, lead nowhere new
                if ( (edge == _ignored) ||
                     (slot.m_source == slot.m_target) )
                {
                    continue;
                }

                typename std::map<index_type, size_type>::iterator known =
                    best.find(next);

                // a vertex on the path again: a cycle
                if ( (known != best.end()) &&
                     (known->second == open) )
                {
                    _cyclic = true;

                    return 0u;
                }

                // a vertex answered: its path, and this edge
                if (known != best.end())
                {
                    if ((known->second + 1u) > top.m_best)
                    {
                        top.m_best = known->second + 1u;
                    }

                    continue;
                }

                // a vertex not met: it goes on the path
                const path_frame deeper = { next,
                                         m_list_first(next,
                                                      _ending),
                                         0u };

                best[next] = open;
                path.push_back(deeper);
                went = true;
            }

            if (went)
            {
                continue;
            }

            // the vertex's list is done: its answer, given to the one below
            const path_frame done = path.back();

            path.pop_back();
            best[done.m_vertex] = done.m_best;

            if ( (!path.empty()) &&
                 ((done.m_best + 1u) > path.back().m_best) )
            {
                path.back().m_best = done.m_best + 1u;
            }
        }

        return best[_vertex];
    }

    /**
     * @brief The first edge of a vertex's in-list or out-list.
     *
     * @param[in] _vertex  the vertex's slot.
     * @param[in] _in      `true` for the in-list.
     * @return the edge's slot; nil for none.
     */
    index_type m_list_first(
        index_type _vertex,
        bool       _in
    ) const D_NOEXCEPT
    {
        return (_in) ? m_vertex_slots[_vertex].m_in_first
                     : m_vertex_slots[_vertex].m_out_first;
    }

    /**
     * @brief The handle of the vertex in a live slot.
     *
     * @param[in] _index  the slot.
     * @return the handle.
     */
    vertex_id m_vertex_id(
        index_type _index
    ) const D_NOEXCEPT
    {
        return vertex_id(_index,
                         m_vertex_slots[_index].m_generation);
    }

    /**
     * @brief The handle of the edge in a live slot.
     *
     * @param[in] _index  the slot.
     * @return the handle.
     */
    edge_id m_edge_id(
        index_type _index
    ) const D_NOEXCEPT
    {
        return edge_id(_index,
                       m_edge_slots[_index].m_generation);
    }

    /**
     * @brief The handle of the vertex in a slot, or none for nil.
     *
     * @param[in] _index  the slot, or nil.
     * @return the handle.
     */
    vertex_id m_vertex_id_or_none(
        index_type _index
    ) const D_NOEXCEPT
    {
        return (_index == index_traits::nil) ? vertex_id()
                                               : m_vertex_id(_index);
    }

    /**
     * @brief The handle of the edge in a slot, or none for nil.
     *
     * @param[in] _index  the slot, or nil.
     * @return the handle.
     */
    edge_id m_edge_id_or_none(
        index_type _index
    ) const D_NOEXCEPT
    {
        return (_index == index_traits::nil) ? edge_id()
                                               : m_edge_id(_index);
    }

    /**
     * @brief Places a value in a pool: a free slot reused, or a new one
     *        appended, its value constructed, then the slot made live and put
     *        last in the live list.
     *
     * @param[in,out] _slots      the pool's slots.
     * @param[in,out] _store      its values' storage.
     * @param[in,out] _pool       its lists.
     * @param[in]     _construct  what constructs the value in the slot.
     * @return the slot; nil if the pool has made the index type's limit of
     *         slots and has none free.
     *
     * Everything that can throw (appending the slot, allocating its block,
     * constructing the value) happens before the slot leaves the free list
     * or is counted, and a guard removes an appended slot if a later step
     * throws, so a throw leaves the pool as it was.
     */
    template<typename Slots,
             typename Store,
             typename Construct>
    static index_type m_place(
        Slots&           _slots,
        Store&           _store,
        pool_type&       _pool,
        const Construct& _construct
    )
    {
        const bool fresh = (_pool.m_free == index_traits::nil);

        // a fresh slot only below the cap
        if ( (fresh) &&
             (_slots.size() >=
              static_cast<std::size_t>(index_traits::limit)) )
        {
            return index_traits::nil;
        }

        const index_type index =
            (fresh) ? static_cast<index_type>(_slots.size())
                    : _pool.m_free;

        // a fresh slot is appended, to be removed if what follows throws
        if (fresh)
        {
            _slots.push_back(typename Slots::value_type());
        }

        internal::DGraphSlotGuard<Slots> guard(_slots,
                                               fresh);

        _store.reserve(index + 1u);
        _construct(_store,
                   index);
        guard.dismiss();

        typename Slots::value_type& slot = _slots[index];

        // a reused slot's generation moves on; a fresh one's starts at 1
        if (fresh)
        {
            slot.m_generation = 1u;
        }
        else
        {
            _pool.m_free      = slot.m_next;
            slot.m_generation =
                static_cast<index_type>(slot.m_generation + 1u);
        }

        slot.m_state = internal::GRAPH_LIVE;
        slot.m_prev  = _pool.m_last;
        slot.m_next  = index_traits::nil;

        // last in the live list
        if (_pool.m_last != index_traits::nil)
        {
            _slots[_pool.m_last].m_next = index;
        }
        else
        {
            _pool.m_first = index;
        }

        _pool.m_last  = index;
        _pool.m_count = static_cast<index_type>(_pool.m_count + 1u);

        return index;
    }

    /**
     * @brief Gives a live slot back: out of the live list, then onto the free
     *        list, or retired where its generations are spent. Its value must
     *        be destroyed already.
     *
     * @param[in,out] _slots  the pool's slots.
     * @param[in,out] _pool   its lists.
     * @param[in]     _index  the slot.
     */
    template<typename Slots>
    static void m_release(
        Slots&     _slots,
        pool_type& _pool,
        index_type _index
    ) D_NOEXCEPT
    {
        typename Slots::value_type& slot = _slots[_index];

        // its neighbours in the live list close the gap
        if (slot.m_prev != index_traits::nil)
        {
            _slots[slot.m_prev].m_next = slot.m_next;
        }
        else
        {
            _pool.m_first = slot.m_next;
        }

        if (slot.m_next != index_traits::nil)
        {
            _slots[slot.m_next].m_prev = slot.m_prev;
        }
        else
        {
            _pool.m_last = slot.m_prev;
        }

        _pool.m_count = static_cast<index_type>(_pool.m_count - 1u);
        slot.m_prev   = index_traits::nil;

        // a slot whose generations are spent is never used again
        if (slot.m_generation == index_traits::last_generation)
        {
            slot.m_state = internal::GRAPH_RETIRED;
            slot.m_next  = index_traits::nil;

            return;
        }

        slot.m_state = internal::GRAPH_FREE;
        slot.m_next  = _pool.m_free;
        _pool.m_free = _index;

        return;
    }

    /**
     * @brief Adds a vertex, its value made by a placement's constructor.
     *
     * @param[in] _construct  what constructs the value.
     * @return the vertex's handle, or DGraphError::full.
     */
    template<typename Construct>
    vertex_result m_add_vertex(
        const Construct& _construct
    )
    {
        // a bounded graph at its bound takes no more
        if (static_cast<size_type>(m_vertex_pool.m_count) >=
            bound_helper::vertices)
        {
            return re_std::unexpected<error_type>(DGraphError::full);
        }

        // the index's list for the slot, made before anything changes
        m_adjacency.prepare_vertices(m_vertex_slots.size() + 1u);

        const index_type index = m_place(m_vertex_slots,
                                         m_vertex_store,
                                         m_vertex_pool,
                                         _construct);

        // no slot, no vertex
        if (index == index_traits::nil)
        {
            return re_std::unexpected<error_type>(DGraphError::full);
        }

        vertex_slot& slot = m_vertex_slots[index];

        slot.m_out_first = index_traits::nil;
        slot.m_out_last  = index_traits::nil;
        slot.m_in_first  = index_traits::nil;
        slot.m_in_last   = index_traits::nil;
        slot.m_out_count = 0u;
        slot.m_in_count  = 0u;
        slot.m_mark      = 0u;

        return m_vertex_id(index);
    }

    /**
     * @brief Adds an edge, its value made by a placement's constructor, once
     *        the graph's kind accepts it.
     *
     * @param[in] _from       its source.
     * @param[in] _to         its target.
     * @param[in] _construct  what constructs the value.
     * @return the edge's handle, or why none was made, as add_edge gives them.
     */
    template<typename Construct>
    edge_result m_add_edge(
        vertex_id        _from,
        vertex_id        _to,
        const Construct& _construct
    )
    {
        // both endpoints must be live vertices of this graph
        if ( (!m_contains(_from)) ||
             (!m_contains(_to)) )
        {
            return re_std::unexpected<error_type>(
                       DGraphError::invalid_handle);
        }

        const void_result accepted = m_check_edge(m_at(_from),
                                                  m_at(_to),
                                                  index_traits::nil);

        // an edge the graph's kind refuses
        if (!accepted.has_value())
        {
            return re_std::unexpected<error_type>(accepted.error());
        }

        // the index's room, made before anything changes
        m_adjacency.prepare_edge(m_at(_from),
                                 m_at(_to),
                                 !m_is_directed());

        const index_type index = m_place(m_edge_slots,
                                         m_edge_store,
                                         m_edge_pool,
                                         _construct);

        // no slot, no edge
        if (index == index_traits::nil)
        {
            return re_std::unexpected<error_type>(DGraphError::full);
        }

        m_edge_slots[index].m_source = m_at(_from);
        m_edge_slots[index].m_target = m_at(_to);
        m_link_edge(index);

        return m_edge_id(index);
    }

    /**
     * @brief Puts an edge last in its source's out-list and its target's
     *        in-list.
     *
     * @param[in] _edge  the edge's slot, its endpoints set.
     */
    void m_link_edge(
        index_type _edge
    ) D_NOEXCEPT
    {
        edge_slot&   slot     = m_edge_slots[_edge];
        vertex_slot& from_end = m_vertex_slots[slot.m_source];

        slot.m_out_prev = from_end.m_out_last;
        slot.m_out_next = index_traits::nil;

        // after the source's last out-edge, or as its first
        if (from_end.m_out_last != index_traits::nil)
        {
            m_edge_slots[from_end.m_out_last].m_out_next = _edge;
        }
        else
        {
            from_end.m_out_first = _edge;
        }

        from_end.m_out_last  = _edge;
        from_end.m_out_count =
            static_cast<index_type>(from_end.m_out_count + 1u);

        vertex_slot& to_end = m_vertex_slots[slot.m_target];

        slot.m_in_prev = to_end.m_in_last;
        slot.m_in_next = index_traits::nil;

        // after the target's last in-edge, or as its first
        if (to_end.m_in_last != index_traits::nil)
        {
            m_edge_slots[to_end.m_in_last].m_in_next = _edge;
        }
        else
        {
            to_end.m_in_first = _edge;
        }

        to_end.m_in_last  = _edge;
        to_end.m_in_count =
            static_cast<index_type>(to_end.m_in_count + 1u);

        // and in the index
        m_adjacency.link(slot.m_source,
                         slot.m_target,
                         _edge,
                         !m_is_directed());

        return;
    }

    /**
     * @brief Takes an edge out of its source's out-list and its target's
     *        in-list.
     *
     * @param[in] _edge  the edge's slot, which is linked.
     */
    void m_unlink_edge(
        index_type _edge
    ) D_NOEXCEPT
    {
        const edge_slot& slot     = m_edge_slots[_edge];
        vertex_slot&     from_end = m_vertex_slots[slot.m_source];
        vertex_slot&     to_end   = m_vertex_slots[slot.m_target];

        // its neighbours in the out-list close the gap
        if (slot.m_out_prev != index_traits::nil)
        {
            m_edge_slots[slot.m_out_prev].m_out_next = slot.m_out_next;
        }
        else
        {
            from_end.m_out_first = slot.m_out_next;
        }

        if (slot.m_out_next != index_traits::nil)
        {
            m_edge_slots[slot.m_out_next].m_out_prev = slot.m_out_prev;
        }
        else
        {
            from_end.m_out_last = slot.m_out_prev;
        }

        from_end.m_out_count =
            static_cast<index_type>(from_end.m_out_count - 1u);

        // its neighbours in the in-list close the gap
        if (slot.m_in_prev != index_traits::nil)
        {
            m_edge_slots[slot.m_in_prev].m_in_next = slot.m_in_next;
        }
        else
        {
            to_end.m_in_first = slot.m_in_next;
        }

        if (slot.m_in_next != index_traits::nil)
        {
            m_edge_slots[slot.m_in_next].m_in_prev = slot.m_in_prev;
        }
        else
        {
            to_end.m_in_last = slot.m_in_prev;
        }

        to_end.m_in_count =
            static_cast<index_type>(to_end.m_in_count - 1u);

        // and out of the index
        m_adjacency.unlink(slot.m_source,
                           slot.m_target,
                           _edge,
                           !m_is_directed());

        return;
    }

    /**
     * @brief Removes an edge: its value destroyed, its slot unlinked and given
     *        back.
     *
     * @param[in] _edge  the edge's slot, which is live.
     */
    void m_destroy_edge(
        index_type _edge
    ) D_NOEXCEPT
    {
        m_edge_store.destroy(_edge);
        m_unlink_edge(_edge);
        m_release(m_edge_slots,
                  m_edge_pool,
                  _edge);

        return;
    }

    /**
     * @brief The walk a direction asks of the graph: an undirected graph walks
     *        every edge at a vertex.
     *
     * @param[in] _walk  internal::GRAPH_WALK_OUT, _IN or _BOTH.
     * @return the walk to take.
     */
    re_std::uint32_t m_walk_of(
        re_std::uint32_t _walk
    ) const D_NOEXCEPT
    {
        return (m_is_directed()) ? _walk : internal::GRAPH_WALK_BOTH;
    }

    /**
     * @brief The first edge of an in-list, from one on, that is not a
     *        self-loop: where a walk of both lists goes on, a self-loop being
     *        in the out-list too.
     *
     * @param[in] _edge  the in-list edge to start at, or nil.
     * @return the edge, or nil.
     */
    index_type m_skip_loops(
        index_type _edge
    ) const D_NOEXCEPT
    {
        index_type current = _edge;

        // a self-loop was given already, from the out-list
        while ( (current != index_traits::nil) &&
                (m_edge_slots[current].m_source ==
                 m_edge_slots[current].m_target) )
        {
            current = m_edge_slots[current].m_in_next;
        }

        return current;
    }

    /**
     * @brief The first edge of a walk of a vertex's edges.
     *
     * @param[in] _vertex  the vertex.
     * @param[in] _walk    the walk, as m_walk_of gives it.
     * @return the edge's handle, or none.
     */
    edge_id m_walk_first(
        vertex_id        _vertex,
        re_std::uint32_t _walk
    ) const D_NOEXCEPT
    {
        // a walk starts at a live vertex
        if (!m_contains(_vertex))
        {
            return edge_id();
        }

        const vertex_slot& slot = m_vertex_slots[m_at(_vertex)];

        // the in-list alone; the out-list alone, or first
        if (_walk == internal::GRAPH_WALK_IN)
        {
            return m_edge_id_or_none(slot.m_in_first);
        }

        if ( (_walk == internal::GRAPH_WALK_OUT) ||
             (slot.m_out_first != index_traits::nil) )
        {
            return m_edge_id_or_none(slot.m_out_first);
        }

        return m_edge_id_or_none(m_skip_loops(slot.m_in_first));
    }

    /**
     * @brief The edge after another in a walk of a vertex's edges.
     *
     * @param[in] _vertex  the vertex.
     * @param[in] _edge    the current edge.
     * @param[in] _walk    the walk, as m_walk_of gives it.
     * @return the next edge's handle; none at the end, where the vertex or
     *         the edge names nothing, or where the walk does not give the
     *         edge.
     */
    edge_id m_walk_next(
        vertex_id        _vertex,
        edge_id          _edge,
        re_std::uint32_t _walk
    ) const D_NOEXCEPT
    {
        // a live vertex and a live edge
        if ( (!m_contains(_vertex)) ||
             (!m_contains(_edge)) )
        {
            return edge_id();
        }

        const index_type at     = m_at(_vertex);
        const edge_slot& slot   = m_edge_slots[m_at(_edge)];
        const bool       leaves = (slot.m_source == at);
        const bool       enters = (slot.m_target == at);

        // a walk in follows the in-list, from an edge that enters
        if (_walk == internal::GRAPH_WALK_IN)
        {
            return (enters) ? m_edge_id_or_none(slot.m_in_next) : edge_id();
        }

        // an edge that leaves the vertex is in its out-list
        if (leaves)
        {
            // a walk of both lists turns to the in-list at the out-list's end
            if ( (slot.m_out_next == index_traits::nil) &&
                 (_walk == internal::GRAPH_WALK_BOTH) )
            {
                return m_edge_id_or_none(
                           m_skip_loops(m_vertex_slots[at].m_in_first));
            }

            return m_edge_id_or_none(slot.m_out_next);
        }

        // in a walk of both lists, an edge that only enters is in the in-list
        if ( (enters) &&
             (_walk == internal::GRAPH_WALK_BOTH) )
        {
            return m_edge_id_or_none(m_skip_loops(slot.m_in_next));
        }

        return edge_id();
    }

    /**
     * @brief A range over a vertex's walk.
     *
     * @param[in] _vertex  the vertex.
     * @param[in] _first   the walk's first edge, or none.
     * @param[in] _walk    the walk the iterator steps by.
     * @return the range.
     */
    incident_range m_range(
        vertex_id        _vertex,
        edge_id          _first,
        re_std::uint32_t _walk
    ) const D_NOEXCEPT
    {
        return incident_range(incident_iterator(this,
                                                _vertex,
                                                _first,
                                                _walk),
                              incident_iterator(this,
                                                _vertex,
                                                edge_id(),
                                                _walk));
    }

    /**
     * @brief The edges that join one vertex to another, one left out: how
     *        many, and the first the list walked meets.
     *
     * @param[in]  _from        the source's slot.
     * @param[in]  _to          the target's slot.
     * @param[in]  _ignored     an edge not counted, or nil.
     * @param[in]  _first_only  whether to stop at the first edge found.
     * @param[out] _first       receives the first edge found, or nil.
     * @return the edges found: at most 1 where _first_only is set.
     *
     * As the C graph's d_graph_internal_between: a directed graph walks the
     * shorter of the source's out-list and the target's in-list; an undirected
     * one walks both lists of the endpoint with fewer edges.
     */
    size_type m_between(
        index_type  _from,
        index_type  _to,
        index_type  _ignored,
        bool        _first_only,
        index_type& _first
    ) const D_NOEXCEPT
    {
        const vertex_slot& from_end = m_vertex_slots[_from];
        const vertex_slot& to_end   = m_vertex_slots[_to];
        index_type         walked   = _from;
        index_type         sought   = _to;
        re_std::uint32_t   walk     = internal::GRAPH_WALK_BOTH;
        size_type          found    = 0u;

        _first = index_traits::nil;

        // an index answers at once, unless the first of several is asked
        if (adjacency::is_indexed)
        {
            const size_type counted = m_adjacency.find(_from,
                                                       _to,
                                                       _ignored,
                                                       _first);

            if ( (!_first_only) ||
                 (counted < 2u) )
            {
                return counted;
            }

            _first = index_traits::nil;
        }

        // directed: the shorter of the source's out-list and target's in-list
        if (m_is_directed())
        {
            const bool out = (from_end.m_out_count <= to_end.m_in_count);

            walk   = (out) ? internal::GRAPH_WALK_OUT
                           : internal::GRAPH_WALK_IN;
            walked = (out) ? _from : _to;
            sought = (out) ? _to : _from;
        }
        else if ((to_end.m_out_count + to_end.m_in_count) <
                 (from_end.m_out_count + from_end.m_in_count))
        {
            walked = _to;
            sought = _from;
        }

        const vertex_id start = m_vertex_id(walked);

        // each edge of the list walked that leads to the vertex sought
        for (edge_id current = m_walk_first(start,
                                            walk);
             !current.is_none();
             current = m_walk_next(start,
                                   current,
                                   walk))
        {
            const edge_slot& slot  = m_edge_slots[m_at(current)];
            const index_type other = (slot.m_source == walked)
                                         ? slot.m_target
                                         : slot.m_source;

            if ( (m_at(current) == _ignored) ||
                 (other != sought) )
            {
                continue;
            }

            // the first one found is the one a find gives
            if (found == 0u)
            {
                _first = m_at(current);
            }

            found += 1u;

            if (_first_only)
            {
                break;
            }
        }

        return found;
    }

    /**
     * @brief Whether one vertex reaches another along the graph's edges, one
     *        edge left out: the acyclic check.
     *
     * @param[in] _from     the slot the search starts at.
     * @param[in] _to       the slot it looks for.
     * @param[in] _ignored  an edge not followed, or nil.
     * @return `true` if _from reaches _to.
     *
     * An iterative depth-first search on the graph's own stack. Each vertex is
     * marked with the search's epoch as it goes on the stack, so the marks are
     * never cleared, but when the epoch wraps.
     */
    bool m_reaches(
        index_type _from,
        index_type _to,
        index_type _ignored
    )
    {
        // a vertex reaches itself
        if (_from == _to)
        {
            return true;
        }

        m_epoch = static_cast<index_type>(m_epoch + 1u);

        // a wrapped epoch would meet old marks: they are cleared first
        if (m_epoch == 0u)
        {
            for (std::size_t index = 0u;
                 index < m_vertex_slots.size();
                 ++index)
            {
                m_vertex_slots[index].m_mark = 0u;
            }

            m_epoch = 1u;
        }

        const re_std::uint32_t walk = m_walk_of(internal::GRAPH_WALK_OUT);

        m_stack.clear();
        m_stack.push_back(_from);
        m_vertex_slots[_from].m_mark = m_epoch;

        // each vertex reached, until the stack empties or the target is met
        while (!m_stack.empty())
        {
            const vertex_id here = m_vertex_id(m_stack.back());

            m_stack.pop_back();

            // each edge it has, but the one left out
            for (edge_id current = m_walk_first(here,
                                                walk);
                 !current.is_none();
                 current = m_walk_next(here,
                                       current,
                                       walk))
            {
                const edge_slot& slot  = m_edge_slots[m_at(current)];
                const index_type other =
                    (slot.m_source == m_at(here)) ? slot.m_target
                                                  : slot.m_source;

                if (m_at(current) == _ignored)
                {
                    continue;
                }

                // the target met: the search is done
                if (other == _to)
                {
                    return true;
                }

                // a vertex not yet reached goes on the stack, once
                if (m_vertex_slots[other].m_mark != m_epoch)
                {
                    m_vertex_slots[other].m_mark = m_epoch;
                    m_stack.push_back(other);
                }
            }
        }

        return false;
    }

    /**
     * @brief Whether the graph takes an edge from one vertex to another, one
     *        edge left out.
     *
     * @param[in] _from     the source's slot.
     * @param[in] _to       the target's slot.
     * @param[in] _ignored  the edge being reconnected, or nil.
     * @return accepted; else DGraphError::self_loop, ::duplicate, ::cycle or
     *         ::too_deep.
     */
    void_result m_check_edge(
        index_type _from,
        index_type _to,
        index_type _ignored
    )
    {
        index_type first = index_traits::nil;

        // a self-loop is a cycle in an acyclic graph, and needs the loops flag
        if (_from == _to)
        {
            if (m_has(DGraphFlag::acyclic))
            {
                return re_std::unexpected<error_type>(DGraphError::cycle);
            }

            if (!m_has(DGraphFlag::loops))
            {
                return re_std::unexpected<error_type>(DGraphError::self_loop);
            }
        }

        // a simple graph has one edge between two vertices, each way if
        // directed
        if ( (!m_has(DGraphFlag::parallel)) &&
             (m_between(_from,
                        _to,
                        _ignored,
                        true,
                        first) > 0u) )
        {
            return re_std::unexpected<error_type>(DGraphError::duplicate);
        }

        // an acyclic graph refuses an edge whose ends already reach each other
        if ( (m_has(DGraphFlag::acyclic)) &&
             (m_reaches((m_is_directed()) ? _to : _from,
                        (m_is_directed()) ? _from : _to,
                        _ignored)) )
        {
            return re_std::unexpected<error_type>(DGraphError::cycle);
        }

        // a bounded multigraph takes no more edges between two vertices than
        // its bound
        if ( (bound_helper::parallel != 0u)  &&
             (m_has(DGraphFlag::parallel))   &&
             (m_between(_from,
                        _to,
                        _ignored,
                        false,
                        first) >= bound_helper::parallel) )
        {
            return re_std::unexpected<error_type>(DGraphError::duplicate);
        }

        // a graph bounded in depth takes no edge that makes a path longer
        if (bound_helper::depth != 0u)
        {
            bool            cyclic = false;
            const size_type above  = m_longest(_from,
                                               true,
                                               _ignored,
                                               cyclic);
            const size_type below  = m_longest(_to,
                                               false,
                                               _ignored,
                                               cyclic);

            if ( (cyclic) ||
                 ((above + 1u + below) > bound_helper::depth) )
            {
                return re_std::unexpected<error_type>(DGraphError::too_deep);
            }
        }

        return void_result();
    }

    /**
     * @brief Fills an empty graph with another's slots, lists and values: a
     *        copy of each value from a graph given to read, a move of each
     *        from one given to change.
     *
     * @param[in,out] _other  the graph filled from.
     *
     * Each slot copied live is marked free until its value is made, so that
     * a throw, through the undo guard, destroys exactly the values made so
     * far; once all are made, every state is the source's again.
     */
    template<typename Source>
    void m_transfer(
        Source& _other
    )
    {
        m_vertex_slots.assign(_other.m_vertex_slots.begin(),
                              _other.m_vertex_slots.end());
        m_edge_slots.assign(_other.m_edge_slots.begin(),
                            _other.m_edge_slots.end());

        // no value made yet: no slot counts as live, and no mark as set
        for (std::size_t index = 0u; index < m_vertex_slots.size(); ++index)
        {
            m_vertex_slots[index].m_mark = 0u;

            if (m_vertex_slots[index].m_state == internal::GRAPH_LIVE)
            {
                m_vertex_slots[index].m_state = internal::GRAPH_FREE;
            }
        }

        for (std::size_t index = 0u; index < m_edge_slots.size(); ++index)
        {
            if (m_edge_slots[index].m_state == internal::GRAPH_LIVE)
            {
                m_edge_slots[index].m_state = internal::GRAPH_FREE;
            }
        }

        internal::DGraphUndo<DGraph> undo(*this,
                                          &DGraph::m_destroy_values);

        m_vertex_store.reserve(
            static_cast<re_std::uint32_t>(m_vertex_slots.size()));
        m_edge_store.reserve(
            static_cast<re_std::uint32_t>(m_edge_slots.size()));

        // each live vertex's value, then each live edge's, live once made
        for (index_type index = _other.m_vertex_pool.m_first;
             index != index_traits::nil;
             index = _other.m_vertex_slots[index].m_next)
        {
            m_vertex_store.construct(index,
                                     m_pass(*_other.m_vertex_store.at(index)));
            m_vertex_slots[index].m_state = internal::GRAPH_LIVE;
        }

        for (index_type index = _other.m_edge_pool.m_first;
             index != index_traits::nil;
             index = _other.m_edge_slots[index].m_next)
        {
            m_edge_store.construct(index,
                                   m_pass(*_other.m_edge_store.at(index)));
            m_edge_slots[index].m_state = internal::GRAPH_LIVE;
        }

        // the index, each edge entered in the order the edges were added
        m_adjacency.prepare_vertices(m_vertex_slots.size());

        for (index_type index = _other.m_edge_pool.m_first;
             index != index_traits::nil;
             index = _other.m_edge_slots[index].m_next)
        {
            m_adjacency.prepare_edge(m_edge_slots[index].m_source,
                                     m_edge_slots[index].m_target,
                                     !m_is_directed());
            m_adjacency.link(m_edge_slots[index].m_source,
                             m_edge_slots[index].m_target,
                             index,
                             !m_is_directed());
        }

        undo.dismiss();
        m_vertex_pool = _other.m_vertex_pool;
        m_edge_pool   = _other.m_edge_pool;

        return;
    }

    /**
     * @brief How m_transfer passes a value of a graph given to read: as
     *        itself, to be copied.
     *
     * @param[in] _value  the value.
     * @return the value.
     */
    template<typename Type>
    static const Type& m_pass(
        const Type& _value
    ) D_NOEXCEPT
    {
        return _value;
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    /**
     * @brief How m_transfer passes a value of a graph given to change: as an
     *        rvalue, to be moved.
     *
     * @param[in,out] _value  the value.
     * @return the value, as an rvalue.
     */
    template<typename Type>
    static Type&& m_pass(
        Type& _value
    ) D_NOEXCEPT
    {
        return std::move(_value);
    }
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    /**
     * @brief Destroys every value a live slot holds, by slot rather than by
     *        list, so that a graph filled partway is destroyed exactly.
     */
    void m_destroy_values() D_NOEXCEPT
    {
        // each live edge's value, then each live vertex's
        for (std::size_t index = 0u; index < m_edge_slots.size(); ++index)
        {
            if (m_edge_slots[index].m_state == internal::GRAPH_LIVE)
            {
                m_edge_store.destroy(static_cast<re_std::uint32_t>(index));
            }
        }

        for (std::size_t index = 0u; index < m_vertex_slots.size(); ++index)
        {
            if (m_vertex_slots[index].m_state == internal::GRAPH_LIVE)
            {
                m_vertex_store.destroy(static_cast<re_std::uint32_t>(index));
            }
        }

        return;
    }

    allocator_type     m_allocator;
    unsigned int       m_flags;
    vertex_slots       m_vertex_slots;
    edge_slots         m_edge_slots;
    vertex_store       m_vertex_store;
    edge_store         m_edge_store;
    pool_type          m_vertex_pool;
    pool_type          m_edge_pool;
    index_vector       m_stack;
    index_type         m_epoch;
    property_type      m_property;
    adjacency          m_adjacency;
    mutable mutex_type m_mutex;
};

// 5.2    Kinds
//------------------------------------------------------------------------------
//   From C++11, the kinds by name: each a DGraph whose type fixes its kind,
// over the Options given. Below C++11, DGraph<Vertex, Edge, Allocator,
// DGraphKind<Flags, Options> > is each.
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// 5.2.1
// DDigraph
//   alias: directed and simple, without self-loops.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DDigraph =
    DGraph<Vertex,
           Edge,
           Allocator,
           DGraphKind<DGraphFlag::directed, Options>>;

// 5.2.2
// DSimpleGraph
//   alias: undirected and simple, without self-loops.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DSimpleGraph =
    DGraph<Vertex,
           Edge,
           Allocator,
           DGraphKind<DGraphFlag::undirected, Options>>;

// 5.2.3
// DMultidigraph
//   alias: directed, with parallel edges, without self-loops.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DMultidigraph =
    DGraph<Vertex,
           Edge,
           Allocator,
           DGraphKind<DGraphFlag::parallel, Options>>;

// 5.2.4
// DMultigraph
//   alias: undirected, with parallel edges, without self-loops.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DMultigraph =
    DGraph<Vertex,
           Edge,
           Allocator,
           DGraphKind<(DGraphFlag::undirected | DGraphFlag::parallel),
                      Options>>;

// 5.2.5
// DPseudograph
//   alias: undirected and simple, with self-loops.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DPseudograph =
    DGraph<Vertex,
           Edge,
           Allocator,
           DGraphKind<(DGraphFlag::undirected | DGraphFlag::loops),
                      Options>>;

// 5.2.6
// DMultipseudograph
//   alias: undirected, with parallel edges and self-loops: the undirected
// graph that refuses nothing.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DMultipseudograph =
    DGraph<Vertex,
           Edge,
           Allocator,
           DGraphKind<(DGraphFlag::undirected | DGraphFlag::parallel |
                       DGraphFlag::loops),
                      Options>>;

// 5.2.7
// DDag
//   alias: directed and acyclic: no edge closes a cycle.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DDag =
    DGraph<Vertex,
           Edge,
           Allocator,
           DGraphKind<DGraphFlag::acyclic, Options>>;

// 5.2.8
// DForest
//   alias: undirected and acyclic: each of its components a tree.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DForest =
    DGraph<Vertex,
           Edge,
           Allocator,
           DGraphKind<(DGraphFlag::undirected | DGraphFlag::acyclic),
                      Options>>;

// 5.2.9
// DTreeGraph
//   alias: a forest meant to be one tree: the graph refuses every cycle, and
// keeping it connected is the caller's.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DTreeGraph = DForest<Vertex, Edge, Allocator, Options>;

// 5.2.10
// DWeightedDigraph
//   alias: a DDigraph whose edges carry a Weight.
template<typename Weight    = double,
         typename Vertex    = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DWeightedDigraph = DDigraph<Vertex, Weight, Allocator, Options>;

// 5.2.11
// DWeightedGraph
//   alias: a DSimpleGraph whose edges carry a Weight.
template<typename Weight    = double,
         typename Vertex    = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DWeightedGraph = DSimpleGraph<Vertex, Weight, Allocator, Options>;

// 5.2.12
// DLabeledGraph
//   alias: a DSimpleGraph whose edges carry a Label.
template<typename Label     = std::size_t,
         typename Vertex    = DGraphNoData,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DLabeledGraph = DSimpleGraph<Vertex, Label, Allocator, Options>;

// 5.2.13
// DPropertyGraph
//   alias: a DSimpleGraph whose vertices and edges each carry a value.
template<typename Vertex,
         typename Edge,
         typename Allocator = std::allocator<char>,
         typename Options   = DGraphDefaultOptions>
using DPropertyGraph = DSimpleGraph<Vertex, Edge, Allocator, Options>;

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

// 5.3    Free functions
//------------------------------------------------------------------------------
// 5.3.1
/**
 * @brief Exchanges two graphs' contents, as DGraph::swap does: the swap that
 *        `using std::swap; swap(a, b);` finds.
 *
 * @pre The allocators compare equal, or propagate on a swap.
 *
 * @param[in,out] _first   one graph.
 * @param[in,out] _second  the other.
 */
template<typename Vertex,
         typename Edge,
         typename Allocator,
         typename Options>
inline
void
swap(
    DGraph<Vertex, Edge, Allocator, Options>& _first,
    DGraph<Vertex, Edge, Allocator, Options>& _second
) D_NOEXCEPT
{
    _first.swap(_second);

    return;
}

NS_END  // djinterp

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
// 5.4    Hashing
//------------------------------------------------------------------------------
namespace std
{

    // 5.4.1
    // std::hash<djinterp::DGraphHandle<Tag>>
    //   struct: a handle's hash, so that a handle can key an unordered
    // container.
    template<typename Tag>
    struct hash< ::djinterp::DGraphHandle<Tag> >
    {
        /**
         * @brief Hashes a handle's slot and generation together.
         *
         * @param[in] _handle  the handle.
         * @return the hash.
         */
        std::size_t operator()(
            const ::djinterp::DGraphHandle<Tag>& _handle
        ) const D_NOEXCEPT
        {
            const std::size_t slot       =
                static_cast<std::size_t>(_handle.index());
            const std::size_t generation =
                static_cast<std::size_t>(_handle.generation());

            return ( (slot * static_cast<std::size_t>(0x9E3779B1u)) ^
                     (generation + (slot << 6) + (slot >> 2)) );
        }
    };

}  // std
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_CONTAINER_GRAPH_HPP
