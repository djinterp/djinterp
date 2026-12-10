/*******************************************************************************
* djinterp [cpp][container]                                            graph.hpp
*
*   DGraph<Vertex, Edge, Allocator> is a general graph whose vertices and
* edges carry values of any type: directed or undirected, simple or allowing
* parallel edges, with or without self-loops, and, where asked, refusing any
* edge that would close a cycle. It is the C graph's design
* (c/container/graph/graph.h) made a template: the same handles, the same
* kinds, the same order of iteration, with each value constructed and
* destroyed as C++ requires.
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
* graph, an edge that would close a cycle, a handle that names nothing)
* returns re_std::unexpected with a DGraphError.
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
*   Iterate with vertices(), edges(), out_edges(v), in_edges(v) and
* incident_edges(v), or step by handle with first_vertex() and next_vertex(v)
* and their kin, as the C graph does. graph_traverse.hpp, graph_algo.hpp and
* graph_path.hpp search, order and measure a DGraph.
*
* OPTIONS
* -------
*   The kind each graph is made with: DGraphFlag::undirected, ::parallel,
* ::loops and ::acyclic, OR-ed together; DGraphFlag::directed, 0, is the
* default.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_* knob reaches this header. C++98 or later; moving,
* emplacing and std::hash for the handles exist from C++11.
*
*
* path:      /inc/djinterp/cpp/container/graph/graph.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.27
*                                                            revised: 2026.12.09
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
2.  KINDS AND ERRORS
    ----------------
    1.  Kinds
         1.  DGraphFlag
    2.  Errors
         1.  DGraphError
    3.  No value
         1.  DGraphNoData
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
    2.  Allocators
         1.  graph_rebind_helper
         2.  graph_allocator_helper
    3.  Slots
         1.  DGraphVertexSlot
         2.  DGraphEdgeSlot
         3.  DGraphPool
    4.  Storage
         1.  DGraphStore
         2.  DGraphStore<DGraphNoData, Allocator>
    5.  Guards
         1.  DGraphSlotGuard
         2.  DGraphUndo
    6.  Placement
         1.  DGraphCopyValue
4.  ITERATION
    ---------
    1.  Iterators
         1.  DGraphVertexIterator
         2.  DGraphEdgeIterator
         3.  DGraphIncidentIterator
    2.  Ranges
         1.  DGraphRange
5.  THE GRAPH
    ---------
    1.  DGraph
         1.  DGraph
    2.  Free functions
         1.  swap
    3.  Hashing
         1.  std::hash<djinterp::DGraphHandle<Tag>>
*/

#ifndef DJINTERP_CONTAINER_GRAPH_HPP
#define DJINTERP_CONTAINER_GRAPH_HPP 1

// djinterp
#include "../../djinterp.hpp"  // framework root
// std
#include <algorithm>  // std::swap, before C++11
#include <cassert>    // assert
#include <cstddef>    // std::size_t, std::ptrdiff_t
#include <iterator>   // std::input_iterator_tag
#include <memory>     // std::allocator, std::allocator_traits
#include <utility>    // std::swap, std::forward, std::move
#include <vector>     // std::vector
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    #include <functional>   // std::hash
    #include <type_traits>  // std::is_same, std::is_empty
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"      // re_std::uint32_t
#include "../../../../re_std/cpp/expected/expected.hpp"    // re_std::expected
#include "../../../../re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected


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
// 2.  KINDS AND ERRORS
//==============================================================================


// 2.1    Kinds
//------------------------------------------------------------------------------
// 2.1.1
// DGraphFlag
//   struct: the choices a graph is made with, OR-ed together. With none, the
// graph is directed and simple: no two edges join the same vertices the same
// way, and no edge joins a vertex to itself.
struct DGraphFlag
{
    enum value
    {
        directed   = 0x0,  // the default: each edge has a direction
        undirected = 0x1,  // edges join their endpoints both ways
        parallel   = 0x2,  // two edges may join the same vertices
        loops      = 0x4,  // an edge may join a vertex to itself
        acyclic    = 0x8,  // no edge may close a cycle: a directed graph
                           // stays a DAG, an undirected one a forest
        mask       = 0xF   // every flag
    };
};

// 2.2    Errors
//------------------------------------------------------------------------------
// 2.2.1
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
        duplicate,           // a second edge between two vertices, which a
                             // simple graph refuses
        cycle,               // a cycle forbids it: the edge would close one,
                             // or the graph has one
        not_directed,        // the operation needs a directed graph
        invalid_weight,      // a weight that is not finite, or is negative
                             // where none may be
        invalid_argument,    // an argument outside its domain
        unreached,           // the vertex is not reached from the paths'
                             // source
        full                 // the graph's 32-bit indices are spent
    };
};

// 2.3    No value
//------------------------------------------------------------------------------
// 2.3.1
// DGraphNoData
//   struct: the value of a vertex or an edge that carries none, the default
// of both: a graph keeps no storage for it.
struct DGraphNoData
{};


//==============================================================================
// 3.  INTERNALS
//==============================================================================
//   What a graph is made of. None of it is part of the interface.


// 3.1    Constants
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.1.1
    // GRAPH_NIL
    //   constant: the index that names no slot, ending every list.
    const re_std::uint32_t GRAPH_NIL = 0xFFFFFFFFu;

    // 3.1.2
    // GRAPH_LIMIT
    //   constant: the most slots a pool makes, so that an index never reaches
    // GRAPH_NIL.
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

// 3.2    Allocators
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.2.1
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

    // 3.2.2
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

// 3.3    Slots
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.3.1
    // DGraphVertexSlot
    //   struct: a vertex's slot: its generation and state, its links in the
    // live or free list, its two edge lists, and the acyclic check's mark.
    struct DGraphVertexSlot
    {
        re_std::uint32_t m_generation;
        re_std::uint32_t m_state;
        re_std::uint32_t m_prev;
        re_std::uint32_t m_next;
        re_std::uint32_t m_out_first;
        re_std::uint32_t m_out_last;
        re_std::uint32_t m_in_first;
        re_std::uint32_t m_in_last;
        re_std::uint32_t m_out_count;
        re_std::uint32_t m_in_count;
        re_std::uint32_t m_mark;
    };

    // 3.3.2
    // DGraphEdgeSlot
    //   struct: an edge's slot: its generation and state, its links in the
    // live or free list, its endpoints, and its links in their lists.
    struct DGraphEdgeSlot
    {
        re_std::uint32_t m_generation;
        re_std::uint32_t m_state;
        re_std::uint32_t m_prev;
        re_std::uint32_t m_next;
        re_std::uint32_t m_source;
        re_std::uint32_t m_target;
        re_std::uint32_t m_out_prev;
        re_std::uint32_t m_out_next;
        re_std::uint32_t m_in_prev;
        re_std::uint32_t m_in_next;
    };

    // 3.3.3
    // DGraphPool
    //   struct: a pool's lists: its live elements in the order they were
    // added, and its free slots.
    struct DGraphPool
    {
        re_std::uint32_t m_count;
        re_std::uint32_t m_first;
        re_std::uint32_t m_last;
        re_std::uint32_t m_free;
    };

NS_END  // internal

// 3.4    Storage
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.4.1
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

    // 3.4.2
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

// 3.5    Guards
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.5.1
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

    // 3.5.2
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

// 3.6    Placement
//------------------------------------------------------------------------------
NS_INTERNAL

    // 3.6.1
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
// Edge values, its storage from Allocator rebound to each thing it keeps.
// Allocators behave as with the standard containers: copy construction asks
// select_on_container_copy_construction, assignment and swap follow the
// propagate_on_container_* traits, and two graphs swap only where their
// allocators compare equal or propagate on a swap.
template<typename Vertex    = DGraphNoData,
         typename Edge      = DGraphNoData,
         typename Allocator = std::allocator<char> >
class DGraph
{
private:
    typedef internal::DGraphVertexSlot vertex_slot;
    typedef internal::DGraphEdgeSlot   edge_slot;
    typedef typename internal::graph_rebind_helper<Allocator,
                                                   vertex_slot>::type
        vertex_slot_allocator;
    typedef typename internal::graph_rebind_helper<Allocator,
                                                   edge_slot>::type
        edge_slot_allocator;
    typedef typename internal::graph_rebind_helper<Allocator,
                                                   re_std::uint32_t>::type
        index_allocator;
    typedef std::vector<vertex_slot, vertex_slot_allocator> vertex_slots;
    typedef std::vector<edge_slot, edge_slot_allocator>     edge_slots;
    typedef std::vector<re_std::uint32_t, index_allocator>  index_vector;
    typedef internal::DGraphStore<Vertex, Allocator>        vertex_store;
    typedef internal::DGraphStore<Edge, Allocator>          edge_store;
    typedef internal::graph_allocator_helper<Allocator>     propagation;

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

    // vertex_iterator
    //   type: walks the vertices in the order they were added.
    typedef DGraphVertexIterator<DGraph> vertex_iterator;

    // edge_iterator
    //   type: walks the edges in the order they were added.
    typedef DGraphEdgeIterator<DGraph> edge_iterator;

    // incident_iterator
    //   type: walks a vertex's edges.
    typedef DGraphIncidentIterator<DGraph> incident_iterator;

    // vertex_range
    //   type: every vertex, for a range-based for loop.
    typedef DGraphRange<vertex_iterator> vertex_range;

    // edge_range
    //   type: every edge, for a range-based for loop.
    typedef DGraphRange<edge_iterator> edge_range;

    // incident_range
    //   type: a vertex's edges, for a range-based for loop.
    typedef DGraphRange<incident_iterator> incident_range;

    /**
     * @brief Makes an empty directed, simple graph.
     */
    DGraph()
        : m_allocator(),
          m_flags(DGraphFlag::directed),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u)
    {}

    /**
     * @brief Makes an empty graph of a kind.
     *
     * @note The kind kept is normalize_flags(_flags).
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
          m_flags(normalize_flags(_flags)),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u)
    {}

    /**
     * @brief Makes an empty directed, simple graph over an allocator.
     *
     * @param[in] _allocator  the allocator to rebind for the storage.
     */
    explicit
    DGraph(
        const allocator_type& _allocator
    )
        : m_allocator(_allocator),
          m_flags(DGraphFlag::directed),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u)
    {}

    /**
     * @brief Makes a copy of a graph: its kind, and every vertex and edge
     *        under the same handle, each value copied.
     *
     * @note A handle of the source names the matching element of the copy,
     *       and the copy iterates in the source's order.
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
          m_epoch(0u)
    {
        m_transfer(_other);
    }

    /**
     * @brief Makes a copy of a graph over another allocator.
     *
     * @param[in] _other      the graph to copy.
     * @param[in] _allocator  the allocator to rebind for the copy's storage.
     * @post As the copy constructor's.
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
          m_epoch(0u)
    {
        m_transfer(_other);
    }

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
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
        : m_allocator(_other.m_allocator),
          m_flags(_other.m_flags),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u)
    {
        swap(_other);
    }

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
        : m_allocator(_allocator),
          m_flags(_other.m_flags),
          m_vertex_slots(vertex_slot_allocator(m_allocator)),
          m_edge_slots(edge_slot_allocator(m_allocator)),
          m_vertex_store(m_allocator),
          m_edge_store(m_allocator),
          m_vertex_pool(m_empty_pool()),
          m_edge_pool(m_empty_pool()),
          m_stack(index_allocator(m_allocator)),
          m_epoch(0u)
    {
        // equal allocators: the storage changes hands
        if (m_allocator == _other.m_allocator)
        {
            swap(_other);

            return;
        }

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
     * @brief Replaces the graph's contents and kind with a copy of another's.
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
     * @brief Takes another graph's contents and kind.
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
     * @brief Exchanges two graphs' contents and kinds.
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
        std::swap(m_flags,
                  _other.m_flags);
        m_vertex_slots.swap(_other.m_vertex_slots);
        m_edge_slots.swap(_other.m_edge_slots);
        m_vertex_store.swap(_other.m_vertex_store);
        m_edge_store.swap(_other.m_edge_store);
        std::swap(m_vertex_pool,
                  _other.m_vertex_pool);
        std::swap(m_edge_pool,
                  _other.m_edge_pool);
        m_stack.swap(_other.m_stack);
        std::swap(m_epoch,
                  _other.m_epoch);

        // the allocator goes with the contents where it propagates
        if (propagation::on_swap)
        {
            std::swap(m_allocator,
                      _other.m_allocator);
        }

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
     * @brief The kind the graph keeps.
     *
     * @return its DGraphFlag values, OR-ed.
     */
    D_NODISCARD
    unsigned int flags() const D_NOEXCEPT
    {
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
        return m_has(DGraphFlag::acyclic);
    }

    /**
     * @brief The number of vertices.
     *
     * @return the count.
     */
    D_NODISCARD
    size_type vertex_count() const D_NOEXCEPT
    {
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
        return m_edge_slots.size();
    }

    /**
     * @brief The most vertex slots a graph makes, and so the most vertices
     *        it holds.
     *
     * @return 2^32 - 2.
     */
    D_NODISCARD
    static size_type max_vertex_count() D_NOEXCEPT
    {
        return static_cast<size_type>(internal::GRAPH_LIMIT);
    }

    /**
     * @brief The most edge slots a graph makes, and so the most edges it
     *        holds.
     *
     * @return 2^32 - 2.
     */
    D_NODISCARD
    static size_type max_edge_count() D_NOEXCEPT
    {
        return static_cast<size_type>(internal::GRAPH_LIMIT);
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
        // each edge, then each vertex, from the front of its list
        while (m_edge_pool.m_first != internal::GRAPH_NIL)
        {
            m_edge_store.destroy(m_edge_pool.m_first);
            m_release(m_edge_slots,
                      m_edge_pool,
                      m_edge_pool.m_first);
        }

        while (m_vertex_pool.m_first != internal::GRAPH_NIL)
        {
            m_vertex_store.destroy(m_vertex_pool.m_first);
            m_release(m_vertex_slots,
                      m_vertex_pool,
                      m_vertex_pool.m_first);
        }

        return;
    }

    /**
     * @brief Adds a vertex carrying a copy of a value.
     *
     * @param[in] _value  the value.
     * @return the new vertex's handle, which iterates last; DGraphError::full
     *         if the graph has made max_vertex_count slots and has none free.
     * @post Where the allocator or the value's copy throws, the graph is
     *       unchanged.
     */
    vertex_result add_vertex(
        const vertex_type& _value = vertex_type()
    )
    {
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
        return emplace_vertex(std::move(_value));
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
        // removing what is not there changes nothing
        if (!contains(_vertex))
        {
            return false;
        }

        const re_std::uint32_t index = _vertex.index();

        // each edge leaving it, then each edge entering it
        while (m_vertex_slots[index].m_out_first != internal::GRAPH_NIL)
        {
            m_destroy_edge(m_vertex_slots[index].m_out_first);
        }

        while (m_vertex_slots[index].m_in_first != internal::GRAPH_NIL)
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
        return ( (_vertex.index() < m_vertex_slots.size()) &&
                 (m_vertex_slots[_vertex.index()].m_state ==
                  internal::GRAPH_LIVE) &&
                 (m_vertex_slots[_vertex.index()].m_generation ==
                  _vertex.generation()) );
    }

    /**
     * @brief A vertex's value.
     *
     * @param[in] _vertex  the vertex.
     * @pre contains(_vertex).
     * @return the value, which stays at its address while the vertex lives.
     */
    D_NODISCARD
    vertex_type& vertex(
        vertex_id _vertex
    ) D_NOEXCEPT
    {
        assert(contains(_vertex));

        return *m_vertex_store.at(_vertex.index());
    }

    /**
     * @brief A vertex's value, to read.
     *
     * @param[in] _vertex  the vertex.
     * @pre contains(_vertex).
     * @return the value.
     */
    D_NODISCARD
    const vertex_type& vertex(
        vertex_id _vertex
    ) const D_NOEXCEPT
    {
        assert(contains(_vertex));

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
        return (contains(_vertex)) ? m_vertex_store.at(_vertex.index())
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
        return (contains(_vertex)) ? m_vertex_store.at(_vertex.index())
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
        // only a live slot names a vertex
        if ( (_index >= m_vertex_slots.size()) ||
             (m_vertex_slots[_index].m_state != internal::GRAPH_LIVE) )
        {
            return vertex_id();
        }

        return m_vertex_id(static_cast<re_std::uint32_t>(_index));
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
        // what is not there has no edges
        if (!contains(_vertex))
        {
            return 0u;
        }

        const vertex_slot& slot = m_vertex_slots[_vertex.index()];

        return (is_directed())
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
        // what is not there has no edges
        if (!contains(_vertex))
        {
            return 0u;
        }

        const vertex_slot& slot = m_vertex_slots[_vertex.index()];

        return (is_directed())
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
        // what is not there has no edges
        if (!contains(_vertex))
        {
            return 0u;
        }

        const vertex_slot& slot = m_vertex_slots[_vertex.index()];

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
        // each vertex in turn
        for (re_std::uint32_t index = m_vertex_pool.m_first;
             index != internal::GRAPH_NIL;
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
     *         ::cycle if the graph keeps acyclic and the edge would close a
     *         cycle, or ::full if the graph has made max_edge_count slots and
     *         has none free.
     * @post Where the allocator or the value's copy throws, the graph is
     *       unchanged.
     */
    edge_result add_edge(
        vertex_id        _from,
        vertex_id        _to,
        const edge_type& _value = edge_type()
    )
    {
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
        return emplace_edge(_from,
                            _to,
                            std::move(_value));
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
        // removing what is not there changes nothing
        if (!contains(_edge))
        {
            return false;
        }

        m_destroy_edge(_edge.index());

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
        return ( (_edge.index() < m_edge_slots.size()) &&
                 (m_edge_slots[_edge.index()].m_state ==
                  internal::GRAPH_LIVE) &&
                 (m_edge_slots[_edge.index()].m_generation ==
                  _edge.generation()) );
    }

    /**
     * @brief An edge's value.
     *
     * @param[in] _edge  the edge.
     * @pre contains(_edge).
     * @return the value, which stays at its address while the edge lives.
     */
    D_NODISCARD
    edge_type& edge(
        edge_id _edge
    ) D_NOEXCEPT
    {
        assert(contains(_edge));

        return *m_edge_store.at(_edge.index());
    }

    /**
     * @brief An edge's value, to read.
     *
     * @param[in] _edge  the edge.
     * @pre contains(_edge).
     * @return the value.
     */
    D_NODISCARD
    const edge_type& edge(
        edge_id _edge
    ) const D_NOEXCEPT
    {
        assert(contains(_edge));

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
        return (contains(_edge)) ? m_edge_store.at(_edge.index())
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
        return (contains(_edge)) ? m_edge_store.at(_edge.index())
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
        // only a live slot names an edge
        if ( (_index >= m_edge_slots.size()) ||
             (m_edge_slots[_index].m_state != internal::GRAPH_LIVE) )
        {
            return edge_id();
        }

        return m_edge_id(static_cast<re_std::uint32_t>(_index));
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
        return (contains(_edge))
                   ? m_vertex_id(m_edge_slots[_edge.index()].m_source)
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
        return (contains(_edge))
                   ? m_vertex_id(m_edge_slots[_edge.index()].m_target)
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
        // a live edge, and a live vertex at one of its ends
        if ( (!contains(_edge)) ||
             (!contains(_vertex)) )
        {
            return vertex_id();
        }

        const edge_slot& slot = m_edge_slots[_edge.index()];

        // the end that is not the vertex given
        if (slot.m_source == _vertex.index())
        {
            return m_vertex_id(slot.m_target);
        }

        if (slot.m_target == _vertex.index())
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
        re_std::uint32_t first = internal::GRAPH_NIL;

        // no edge joins what is not there
        if ( (!contains(_from)) ||
             (!contains(_to)) ||
             (m_between(_from.index(),
                        _to.index(),
                        internal::GRAPH_NIL,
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
        re_std::uint32_t first = internal::GRAPH_NIL;

        // no edge joins what is not there
        if ( (!contains(_from)) ||
             (!contains(_to)) )
        {
            return 0u;
        }

        return static_cast<size_type>(m_between(_from.index(),
                                                _to.index(),
                                                internal::GRAPH_NIL,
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
        // each edge leaving it
        for (edge_id current = first_out_edge(_from);
             !current.is_none();
             current = next_out_edge(_from,
                                     current))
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
     *         or an endpoint no vertex, or ::self_loop, ::duplicate or
     *         ::cycle as add_edge refuses an edge. On a refusal the graph is
     *         unchanged.
     * @post Where the endpoints change, the edge iterates last among its new
     *       endpoints' edges.
     */
    void_result reconnect_edge(
        edge_id   _edge,
        vertex_id _from,
        vertex_id _to
    )
    {
        // a live edge, and live vertices to move it to
        if ( (!contains(_edge)) ||
             (!contains(_from)) ||
             (!contains(_to)) )
        {
            return re_std::unexpected<error_type>(
                       DGraphError::invalid_handle);
        }

        const re_std::uint32_t index = _edge.index();

        // given its own endpoints, in its own order, it stays as it is
        if ( (m_edge_slots[index].m_source == _from.index()) &&
             (m_edge_slots[index].m_target == _to.index()) )
        {
            return void_result();
        }

        const void_result accepted = m_check_edge(_from.index(),
                                                  _to.index(),
                                                  index);

        // an edge the graph's kind refuses
        if (!accepted.has_value())
        {
            return accepted;
        }

        m_unlink_edge(index);
        m_edge_slots[index].m_source = _from.index();
        m_edge_slots[index].m_target = _to.index();
        m_link_edge(index);

        return void_result();
    }

    /**
     * @brief Turns a directed edge around.
     *
     * @param[in] _edge  the edge.
     * @return done; else DGraphError::invalid_handle if _edge names no edge of
     *         the graph, ::not_directed if the graph is undirected, or
     *         ::duplicate or ::cycle as reconnect_edge refuses the turned
     *         edge. On a refusal the graph is unchanged.
     */
    void_result reverse_edge(
        edge_id _edge
    )
    {
        // a live edge to turn
        if (!contains(_edge))
        {
            return re_std::unexpected<error_type>(
                       DGraphError::invalid_handle);
        }

        // an undirected edge has no direction to turn
        if (!is_directed())
        {
            return re_std::unexpected<error_type>(DGraphError::not_directed);
        }

        const edge_slot& slot = m_edge_slots[_edge.index()];

        return reconnect_edge(_edge,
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
        return (contains(_vertex))
                   ? m_vertex_id_or_none(
                         m_vertex_slots[_vertex.index()].m_next)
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
        return (contains(_vertex))
                   ? m_vertex_id_or_none(
                         m_vertex_slots[_vertex.index()].m_prev)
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
        return (contains(_edge))
                   ? m_edge_id_or_none(m_edge_slots[_edge.index()].m_next)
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
        return (contains(_edge))
                   ? m_edge_id_or_none(m_edge_slots[_edge.index()].m_prev)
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
        return m_walk_next(_vertex,
                           _edge,
                           internal::GRAPH_WALK_BOTH);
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
    static internal::DGraphPool m_empty_pool() D_NOEXCEPT
    {
        const internal::DGraphPool pool = { 0u,
                                            internal::GRAPH_NIL,
                                            internal::GRAPH_NIL,
                                            internal::GRAPH_NIL };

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
     * @brief Whether the graph keeps a flag.
     *
     * @param[in] _flag  the flag.
     * @return `true` if it does.
     */
    bool m_has(
        DGraphFlag::value _flag
    ) const D_NOEXCEPT
    {
        return ((m_flags & static_cast<unsigned int>(_flag)) != 0u);
    }

    /**
     * @brief The handle of the vertex in a live slot.
     *
     * @param[in] _index  the slot.
     * @return the handle.
     */
    vertex_id m_vertex_id(
        re_std::uint32_t _index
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
        re_std::uint32_t _index
    ) const D_NOEXCEPT
    {
        return edge_id(_index,
                       m_edge_slots[_index].m_generation);
    }

    /**
     * @brief The handle of the vertex in a slot, or none for GRAPH_NIL.
     *
     * @param[in] _index  the slot, or GRAPH_NIL.
     * @return the handle.
     */
    vertex_id m_vertex_id_or_none(
        re_std::uint32_t _index
    ) const D_NOEXCEPT
    {
        return (_index == internal::GRAPH_NIL) ? vertex_id()
                                               : m_vertex_id(_index);
    }

    /**
     * @brief The handle of the edge in a slot, or none for GRAPH_NIL.
     *
     * @param[in] _index  the slot, or GRAPH_NIL.
     * @return the handle.
     */
    edge_id m_edge_id_or_none(
        re_std::uint32_t _index
    ) const D_NOEXCEPT
    {
        return (_index == internal::GRAPH_NIL) ? edge_id()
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
     * @return the slot; GRAPH_NIL if the pool has made GRAPH_LIMIT slots and
     *         has none free.
     *
     * Everything that can throw (appending the slot, allocating its block,
     * constructing the value) happens before the slot leaves the free list
     * or is counted, and a guard removes an appended slot if a later step
     * throws, so a throw leaves the pool as it was.
     */
    template<typename Slots,
             typename Store,
             typename Construct>
    static re_std::uint32_t m_place(
        Slots&                _slots,
        Store&                _store,
        internal::DGraphPool& _pool,
        const Construct&      _construct
    )
    {
        const bool fresh = (_pool.m_free == internal::GRAPH_NIL);

        // a fresh slot only below the cap
        if ( (fresh) &&
             (_slots.size() >=
              static_cast<std::size_t>(internal::GRAPH_LIMIT)) )
        {
            return internal::GRAPH_NIL;
        }

        const re_std::uint32_t index =
            (fresh) ? static_cast<re_std::uint32_t>(_slots.size())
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
            _pool.m_free       = slot.m_next;
            slot.m_generation += 1u;
        }

        slot.m_state = internal::GRAPH_LIVE;
        slot.m_prev  = _pool.m_last;
        slot.m_next  = internal::GRAPH_NIL;

        // last in the live list
        if (_pool.m_last != internal::GRAPH_NIL)
        {
            _slots[_pool.m_last].m_next = index;
        }
        else
        {
            _pool.m_first = index;
        }

        _pool.m_last   = index;
        _pool.m_count += 1u;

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
        Slots&                _slots,
        internal::DGraphPool& _pool,
        re_std::uint32_t      _index
    ) D_NOEXCEPT
    {
        typename Slots::value_type& slot = _slots[_index];

        // its neighbours in the live list close the gap
        if (slot.m_prev != internal::GRAPH_NIL)
        {
            _slots[slot.m_prev].m_next = slot.m_next;
        }
        else
        {
            _pool.m_first = slot.m_next;
        }

        if (slot.m_next != internal::GRAPH_NIL)
        {
            _slots[slot.m_next].m_prev = slot.m_prev;
        }
        else
        {
            _pool.m_last = slot.m_prev;
        }

        _pool.m_count -= 1u;
        slot.m_prev    = internal::GRAPH_NIL;

        // a slot whose generations are spent is never used again
        if (slot.m_generation == 0xFFFFFFFFu)
        {
            slot.m_state = internal::GRAPH_RETIRED;
            slot.m_next  = internal::GRAPH_NIL;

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
        const re_std::uint32_t index = m_place(m_vertex_slots,
                                               m_vertex_store,
                                               m_vertex_pool,
                                               _construct);

        // no slot, no vertex
        if (index == internal::GRAPH_NIL)
        {
            return re_std::unexpected<error_type>(DGraphError::full);
        }

        vertex_slot& slot = m_vertex_slots[index];

        slot.m_out_first = internal::GRAPH_NIL;
        slot.m_out_last  = internal::GRAPH_NIL;
        slot.m_in_first  = internal::GRAPH_NIL;
        slot.m_in_last   = internal::GRAPH_NIL;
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
        if ( (!contains(_from)) ||
             (!contains(_to)) )
        {
            return re_std::unexpected<error_type>(
                       DGraphError::invalid_handle);
        }

        const void_result accepted = m_check_edge(_from.index(),
                                                  _to.index(),
                                                  internal::GRAPH_NIL);

        // an edge the graph's kind refuses
        if (!accepted.has_value())
        {
            return re_std::unexpected<error_type>(accepted.error());
        }

        const re_std::uint32_t index = m_place(m_edge_slots,
                                               m_edge_store,
                                               m_edge_pool,
                                               _construct);

        // no slot, no edge
        if (index == internal::GRAPH_NIL)
        {
            return re_std::unexpected<error_type>(DGraphError::full);
        }

        m_edge_slots[index].m_source = _from.index();
        m_edge_slots[index].m_target = _to.index();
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
        re_std::uint32_t _edge
    ) D_NOEXCEPT
    {
        edge_slot&   slot     = m_edge_slots[_edge];
        vertex_slot& from_end = m_vertex_slots[slot.m_source];

        slot.m_out_prev = from_end.m_out_last;
        slot.m_out_next = internal::GRAPH_NIL;

        // after the source's last out-edge, or as its first
        if (from_end.m_out_last != internal::GRAPH_NIL)
        {
            m_edge_slots[from_end.m_out_last].m_out_next = _edge;
        }
        else
        {
            from_end.m_out_first = _edge;
        }

        from_end.m_out_last   = _edge;
        from_end.m_out_count += 1u;

        vertex_slot& to_end = m_vertex_slots[slot.m_target];

        slot.m_in_prev = to_end.m_in_last;
        slot.m_in_next = internal::GRAPH_NIL;

        // after the target's last in-edge, or as its first
        if (to_end.m_in_last != internal::GRAPH_NIL)
        {
            m_edge_slots[to_end.m_in_last].m_in_next = _edge;
        }
        else
        {
            to_end.m_in_first = _edge;
        }

        to_end.m_in_last   = _edge;
        to_end.m_in_count += 1u;

        return;
    }

    /**
     * @brief Takes an edge out of its source's out-list and its target's
     *        in-list.
     *
     * @param[in] _edge  the edge's slot, which is linked.
     */
    void m_unlink_edge(
        re_std::uint32_t _edge
    ) D_NOEXCEPT
    {
        const edge_slot& slot     = m_edge_slots[_edge];
        vertex_slot&     from_end = m_vertex_slots[slot.m_source];
        vertex_slot&     to_end   = m_vertex_slots[slot.m_target];

        // its neighbours in the out-list close the gap
        if (slot.m_out_prev != internal::GRAPH_NIL)
        {
            m_edge_slots[slot.m_out_prev].m_out_next = slot.m_out_next;
        }
        else
        {
            from_end.m_out_first = slot.m_out_next;
        }

        if (slot.m_out_next != internal::GRAPH_NIL)
        {
            m_edge_slots[slot.m_out_next].m_out_prev = slot.m_out_prev;
        }
        else
        {
            from_end.m_out_last = slot.m_out_prev;
        }

        from_end.m_out_count -= 1u;

        // its neighbours in the in-list close the gap
        if (slot.m_in_prev != internal::GRAPH_NIL)
        {
            m_edge_slots[slot.m_in_prev].m_in_next = slot.m_in_next;
        }
        else
        {
            to_end.m_in_first = slot.m_in_next;
        }

        if (slot.m_in_next != internal::GRAPH_NIL)
        {
            m_edge_slots[slot.m_in_next].m_in_prev = slot.m_in_prev;
        }
        else
        {
            to_end.m_in_last = slot.m_in_prev;
        }

        to_end.m_in_count -= 1u;

        return;
    }

    /**
     * @brief Removes an edge: its value destroyed, its slot unlinked and given
     *        back.
     *
     * @param[in] _edge  the edge's slot, which is live.
     */
    void m_destroy_edge(
        re_std::uint32_t _edge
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
        return (is_directed()) ? _walk : internal::GRAPH_WALK_BOTH;
    }

    /**
     * @brief The first edge of an in-list, from one on, that is not a
     *        self-loop: where a walk of both lists goes on, a self-loop being
     *        in the out-list too.
     *
     * @param[in] _edge  the in-list edge to start at, or GRAPH_NIL.
     * @return the edge, or GRAPH_NIL.
     */
    re_std::uint32_t m_skip_loops(
        re_std::uint32_t _edge
    ) const D_NOEXCEPT
    {
        re_std::uint32_t current = _edge;

        // a self-loop was given already, from the out-list
        while ( (current != internal::GRAPH_NIL) &&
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
        if (!contains(_vertex))
        {
            return edge_id();
        }

        const vertex_slot& slot = m_vertex_slots[_vertex.index()];

        // the in-list alone; the out-list alone, or first
        if (_walk == internal::GRAPH_WALK_IN)
        {
            return m_edge_id_or_none(slot.m_in_first);
        }

        if ( (_walk == internal::GRAPH_WALK_OUT) ||
             (slot.m_out_first != internal::GRAPH_NIL) )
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
        if ( (!contains(_vertex)) ||
             (!contains(_edge)) )
        {
            return edge_id();
        }

        const re_std::uint32_t at     = _vertex.index();
        const edge_slot&       slot   = m_edge_slots[_edge.index()];
        const bool             leaves = (slot.m_source == at);
        const bool             enters = (slot.m_target == at);

        // a walk in follows the in-list, from an edge that enters
        if (_walk == internal::GRAPH_WALK_IN)
        {
            return (enters) ? m_edge_id_or_none(slot.m_in_next) : edge_id();
        }

        // an edge that leaves the vertex is in its out-list
        if (leaves)
        {
            // a walk of both lists turns to the in-list at the out-list's end
            if ( (slot.m_out_next == internal::GRAPH_NIL) &&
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
     * @param[in]  _ignored     an edge not counted, or GRAPH_NIL.
     * @param[in]  _first_only  whether to stop at the first edge found.
     * @param[out] _first       receives the first edge found, or GRAPH_NIL.
     * @return the edges found: at most 1 where _first_only is set.
     *
     * As the C graph's d_graph_internal_between: a directed graph walks the
     * shorter of the source's out-list and the target's in-list; an undirected
     * one walks both lists of the endpoint with fewer edges.
     */
    re_std::uint32_t m_between(
        re_std::uint32_t  _from,
        re_std::uint32_t  _to,
        re_std::uint32_t  _ignored,
        bool              _first_only,
        re_std::uint32_t& _first
    ) const D_NOEXCEPT
    {
        const vertex_slot& from_end = m_vertex_slots[_from];
        const vertex_slot& to_end   = m_vertex_slots[_to];
        re_std::uint32_t   walked   = _from;
        re_std::uint32_t   sought   = _to;
        re_std::uint32_t   walk     = internal::GRAPH_WALK_BOTH;
        re_std::uint32_t   found    = 0u;

        _first = internal::GRAPH_NIL;

        // directed: the shorter of the source's out-list and target's in-list
        if (is_directed())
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
            const edge_slot&       slot  = m_edge_slots[current.index()];
            const re_std::uint32_t other = (slot.m_source == walked)
                                               ? slot.m_target
                                               : slot.m_source;

            if ( (current.index() == _ignored) ||
                 (other != sought) )
            {
                continue;
            }

            // the first one found is the one a find gives
            if (found == 0u)
            {
                _first = current.index();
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
     * @param[in] _ignored  an edge not followed, or GRAPH_NIL.
     * @return `true` if _from reaches _to.
     *
     * An iterative depth-first search on the graph's own stack. Each vertex is
     * marked with the search's epoch as it goes on the stack, so the marks are
     * never cleared, but when the epoch wraps.
     */
    bool m_reaches(
        re_std::uint32_t _from,
        re_std::uint32_t _to,
        re_std::uint32_t _ignored
    )
    {
        // a vertex reaches itself
        if (_from == _to)
        {
            return true;
        }

        m_epoch += 1u;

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
                const edge_slot&       slot  = m_edge_slots[current.index()];
                const re_std::uint32_t other =
                    (slot.m_source == here.index()) ? slot.m_target
                                                    : slot.m_source;

                if (current.index() == _ignored)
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
     * @param[in] _ignored  the edge being reconnected, or GRAPH_NIL.
     * @return accepted; else DGraphError::self_loop, ::duplicate or ::cycle.
     */
    void_result m_check_edge(
        re_std::uint32_t _from,
        re_std::uint32_t _to,
        re_std::uint32_t _ignored
    )
    {
        re_std::uint32_t first = internal::GRAPH_NIL;

        // a self-loop is a cycle in an acyclic graph, and needs the loops flag
        if (_from == _to)
        {
            if (keeps_acyclic())
            {
                return re_std::unexpected<error_type>(DGraphError::cycle);
            }

            if (!allows_self_loops())
            {
                return re_std::unexpected<error_type>(DGraphError::self_loop);
            }
        }

        // a simple graph has one edge between two vertices, each way if
        // directed
        if ( (!allows_parallel_edges()) &&
             (m_between(_from,
                        _to,
                        _ignored,
                        true,
                        first) > 0u) )
        {
            return re_std::unexpected<error_type>(DGraphError::duplicate);
        }

        // an acyclic graph refuses an edge whose ends already reach each other
        if ( (keeps_acyclic()) &&
             (m_reaches((is_directed()) ? _to : _from,
                        (is_directed()) ? _from : _to,
                        _ignored)) )
        {
            return re_std::unexpected<error_type>(DGraphError::cycle);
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
        for (re_std::uint32_t index = _other.m_vertex_pool.m_first;
             index != internal::GRAPH_NIL;
             index = _other.m_vertex_slots[index].m_next)
        {
            m_vertex_store.construct(index,
                                     m_pass(*_other.m_vertex_store.at(index)));
            m_vertex_slots[index].m_state = internal::GRAPH_LIVE;
        }

        for (re_std::uint32_t index = _other.m_edge_pool.m_first;
             index != internal::GRAPH_NIL;
             index = _other.m_edge_slots[index].m_next)
        {
            m_edge_store.construct(index,
                                   m_pass(*_other.m_edge_store.at(index)));
            m_edge_slots[index].m_state = internal::GRAPH_LIVE;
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

    allocator_type       m_allocator;
    unsigned int         m_flags;
    vertex_slots         m_vertex_slots;
    edge_slots           m_edge_slots;
    vertex_store         m_vertex_store;
    edge_store           m_edge_store;
    internal::DGraphPool m_vertex_pool;
    internal::DGraphPool m_edge_pool;
    index_vector         m_stack;
    re_std::uint32_t     m_epoch;
};

// 5.2    Free functions
//------------------------------------------------------------------------------
// 5.2.1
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
         typename Allocator>
inline
void
swap(
    DGraph<Vertex, Edge, Allocator>& _first,
    DGraph<Vertex, Edge, Allocator>& _second
) D_NOEXCEPT
{
    _first.swap(_second);

    return;
}


NS_END  // djinterp


#if D_ENV_LANG_IS_CPP11_OR_HIGHER
// 5.3    Hashing
//------------------------------------------------------------------------------
namespace std
{

    // 5.3.1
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
