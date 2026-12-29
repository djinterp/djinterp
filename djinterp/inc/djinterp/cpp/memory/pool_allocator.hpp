/*******************************************************************************
* djinterp [memory]                                           pool_allocator.hpp
*
* Standard-library allocator adapters.
*   `DPoolAllocator<T>` and `DArenaAllocator<T>` present the kernels as
* Allocator-conforming types, so std::vector, std::list, std::map and every
* other standard container can be given one.
*   THIS FILE IS PURE NOTATION, and is the clearest case in the subframework
* of the framework's phase rule (AGENT_README.md section 8): it computes
* NOTHING. Every allocate() call forwards to the kernel, and the adapter's
* whole content is the typedef set, the rebind machinery, and the comparison
* operators that the Allocator requirements demand. There is no C counterpart
* because there is no C notion of an Allocator to have one - which is exactly
* the "C++-only notation over shared semantics" the framework permits.
*   Both adapters hold a REFERENCE to their allocator, not a copy. The pool or
* arena must outlive every container that was given one - and every copy of
* every iterator into it. Nothing here can check that.
*   It compiles at C++11, C++14, C++17, C++20, C++23 and C++26.
*   With exceptions off (-fno-exceptions), an allocation that would throw
* calls std::abort() instead, through mem_common.hpp's fail_allocation and
* fail_array_length; the @throws below hold where exceptions are on.
*
* HOW TO USE
* ----------
*   Which adapter for which container:
*
*   DPoolAllocator   fixed-size nodes, so it fits the NODE-BASED containers -
*                    std::list, std::forward_list, std::set, std::map,
*                    std::unordered_* - where nearly every allocation is one
*                    node and every node is the same size. This is the pairing
*                    that makes a pool worth having: a std::list<T> over a
*                    DPoolAllocator<T> allocates one block per few hundred
*                    nodes instead of one malloc per node.
*                    It draws from a `DNodePool`, which sizes itself from the
*                    container's own node type on first use - see that class
*                    for why the size cannot be known any earlier.
*
*   DArenaAllocator  variable-size allocations that are never individually
*                    freed, so it fits std::vector and std::basic_string in a
*                    phase-scoped workload. deallocate() is a NO-OP: the
*                    memory returns when the arena is reset or released, and
*                    a vector that grows repeatedly will leave its earlier
*                    buffers behind. That is the arena's trade, stated here so
*                    it is chosen rather than discovered.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The knobs that reach it are
* cfg_pool.h's and cfg_arena.h's, as the kernels read them.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/memory/pool_allocator.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE NODE POOL
    -------------
    1.  Construction
    2.  Acquisition and release
    3.  Observers
2.  THE POOL ALLOCATOR
    ------------------
    1.  Types and rebinding
    2.  Construction and allocation
    3.  Equality
3.  THE ARENA ALLOCATOR
    -------------------
    1.  Types and rebinding
    2.  Construction and allocation
    3.  Equality
4.  THE COST LAW
    ------------
*/

#ifndef DJINTERP_MEMORY_POOL_ALLOCATOR_HPP
#define DJINTERP_MEMORY_POOL_ALLOCATOR_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>      // std::size_t, std::ptrdiff_t
#include <new>          // std::bad_alloc
#include <type_traits>  // std::false_type, std::true_type
// djinterp
#include "../djinterp.hpp"              // framework root
#include "./mem_common.hpp"             // DMemSize
#include "./arena.hpp"                  // DArena
#include "../../c/memory/mem_source.h"  // dj_mem_source, d_mem_source_allocate
#include "../../c/memory/pool.h"        // dj_pool, d_pool_init, d_pool_acquire


NS_DJINTERP


//==============================================================================
// 1.  THE NODE POOL
//==============================================================================

// DNodePool
//   class: a pool that configures itself on FIRST USE, plus a fallback source
// for anything it cannot serve.
//
//   THE PROBLEM IT EXISTS TO SOLVE. A std::list<int, A> does not allocate
// ints. It allocates its own private node - an int plus two pointers - and
// rebinds A to that node type internally. The node type's NAME is
// implementation-private, so a caller cannot write it down, and a pool sized
// from sizeof(int) produces four-byte slots for twenty-four-byte nodes. There
// is no portable expression that names the thing the container will actually
// ask for.
//
//   But the REBOUND ALLOCATOR knows: inside the container, the allocator is
// DPoolAllocator<node_type>, and sizeof(node_type) is available there. So the
// size arrives at the first allocate() call and not before - which is why
// this class defers configuration to that call rather than to its
// constructor.
//
//   THE FALLBACK IS NOT A CONVENIENCE. std::unordered_map allocates nodes
// through one rebound allocator and its bucket array through another, so a
// single pool cannot serve every request a container makes. Refusing the
// second size would make this adapter unusable with the unordered containers
// for a reason the caller could neither predict nor fix. Instead, a request
// the pool cannot serve goes to the upstream source, and release routes by
// asking the pool whether the pointer is its own. Degrade, never error.
class DNodePool
{
public:
    // 1.1    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs an unconfigured pool.
     *
     * @param[in] _source           the source of blocks and overflow; the
     *                              configured default unless given.
     * @param[in] _slots_per_block  the slots a block holds; 0 for the default.
     * @param[in] _max_slots        the most slots the pool may hold; 0 for no
     *                              limit.
     *
     * Its slot geometry is fixed by the first allocation, and its blocks and
     * overflow both come from _source.
     */
    explicit D_INLINE
    DNodePool(
        const ::dj_mem_source& _source         = ::d_mem_source_none(),
        ::dj_pool_index        _slots_per_block = 0,
        ::dj_pool_index        _max_slots       = 0
    ) noexcept
        : m_pool(),
          m_source(::d_mem_source_resolve(&_source)),
          m_slots_per_block(_slots_per_block),
          m_max_slots(_max_slots),
          m_ready(false)
    {}

    /**
     * @brief Releases the pool, where it was configured.
     */
    D_INLINE
    ~DNodePool()
    {
        if (m_ready)
        {
            ::d_pool_release(&m_pool);
        }
    }

    DNodePool(
        const DNodePool& _other
    ) = delete;
    DNodePool& operator=(
        const DNodePool& _other
    ) = delete;

    // 1.2    Acquisition and release
    //--------------------------------------------------------------------------
    /**
     * @brief Storage for bytes at an alignment: from the pool when its slots
     *        fit, from the upstream source otherwise.
     *
     * @warning Allocates. The first request that fits configures the pool.
     *
     * @param[in] _bytes  the bytes asked for.
     * @param[in] _align  their alignment.
     * @return the storage, or `NULL` when neither can serve it.
     */
    D_INLINE
    void* acquire(
        DMemSize _bytes,
        DMemSize _align
    )
    {
        if (!m_ready)
        {
            configure(_bytes,
                      _align);
        }

        if ( (m_ready)                                &&
             (_bytes <= ::d_pool_slot_size(&m_pool))  &&
             (_align <= ::d_pool_slot_align(&m_pool)) )
        {
            return ::d_pool_acquire(&m_pool);
        }

        return ::d_mem_source_allocate(&m_source,
                                       _bytes,
                                       _align);
    }

    /**
     * @brief Storage for bytes at an alignment from the upstream source, never
     *        from the pool and without configuring it.
     *
     * @warning Allocates.
     *
     * @param[in] _bytes  the bytes asked for.
     * @param[in] _align  their alignment.
     * @return the storage, or `NULL` when the source refuses.
     *
     * For a request that is not one of the container's nodes (an array, or the
     * standard library's own bookkeeping), so that it cannot fix the slot
     * geometry. release() returns it to the source.
     */
    D_INLINE
    void* acquire_unpooled(
        DMemSize _bytes,
        DMemSize _align
    )
    {
        return ::d_mem_source_allocate(&m_source,
                                       _bytes,
                                       _align);
    }

    /**
     * @brief Returns storage to wherever it came from.
     *
     * @param[in] _ptr    the storage; may be `NULL`.
     * @param[in] _bytes  the bytes it was acquired with.
     * @param[in] _align  the alignment it was acquired with.
     *
     * The pool is asked whether the pointer is one of its slots, which is exact
     * rather than inferred from the size: two different requests can share a
     * size.
     */
    D_INLINE
    void release(
        void*    _ptr,
        DMemSize _bytes,
        DMemSize _align
    ) noexcept
    {
        if ( (m_ready) &&
             (::d_pool_index_of(&m_pool,
                                _ptr) != D_POOL_INDEX_NONE) )
        {
            ::d_pool_release_slot(&m_pool,
                                  _ptr);

            return;
        }

        ::d_mem_source_release(&m_source,
                               _ptr,
                               _bytes,
                               _align);

        return;
    }

    // 1.3    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief Reports whether the slot geometry has been fixed yet.
     *
     * @return true once it has.
     *
     * False until the first allocation, which is the whole point of the class.
     */
    D_INLINE
    bool is_configured() const noexcept
    {
        return m_ready;
    }

    /**
     * @brief Gives how many slots are taken.
     *
     * @return the count; 0 until the pool is configured; it cannot fail.
     */
    D_INLINE
    ::dj_pool_index size() const noexcept
    {
        return (m_ready ? ::d_pool_size(&m_pool) : 0);
    }

    /**
     * @brief Gives how many slots the pool holds, taken or free.
     *
     * @return the count; 0 until the pool is configured; it cannot fail.
     */
    D_INLINE
    ::dj_pool_index capacity() const noexcept
    {
        return (m_ready ? ::d_pool_capacity(&m_pool) : 0);
    }

    /**
     * @brief Gives the bytes a caller may use in one slot.
     *
     * @return the size; 0 until the pool is configured; it cannot fail.
     */
    D_INLINE
    DMemSize slot_size() const noexcept
    {
        return (m_ready ? ::d_pool_slot_size(&m_pool) : 0);
    }

    /**
     * @brief Gives how many blocks the pool holds from its source.
     *
     * @return the count; 0 until the pool is configured; it cannot fail.
     */
    D_INLINE
    DMemSize block_count() const noexcept
    {
        return (m_ready ? ::d_pool_block_count(&m_pool) : 0);
    }

    /**
     * @brief Gives the bytes the pool holds from its upstream source, its
     *        blocks' headers and its block table included.
     *
     * @return the size; 0 until the pool is configured; it cannot fail.
     */
    D_INLINE
    DMemSize bytes_allocated() const noexcept
    {
        return (m_ready ? ::d_pool_bytes_allocated(&m_pool) : 0);
    }

private:

    /**
     * @brief Fixes the slot geometry from the first request seen.
     *
     * @param[in] _bytes  the request's bytes: the slot size.
     * @param[in] _align  the request's alignment: the slot alignment.
     */
    D_INLINE
    void configure(
        DMemSize _bytes,
        DMemSize _align
    )
    {
        ::dj_pool_config config = ::d_pool_config_default(_bytes,
                                                          _align);

        config.source          = m_source;
        config.slots_per_block = m_slots_per_block;
        config.max_slots       = m_max_slots;
        config.policy          = D_POOL_POLICY_FREE_LIST;

        m_ready = (::d_pool_init(&m_pool,
                                 &config) == D_MEM_OK);

        return;
    }

    ::dj_pool       m_pool;
    ::dj_mem_source m_source;
    ::dj_pool_index m_slots_per_block;
    ::dj_pool_index m_max_slots;
    bool           m_ready;
};


//==============================================================================
// 2.  THE POOL ALLOCATOR
//==============================================================================

NS_INTERNAL

    // pool_allocator_bookkeeping
    //   trait: whether a container allocates Type for its own bookkeeping,
    // not as one of its nodes, so that DPoolAllocator sends it to the
    // fallback and lets the nodes configure the pool. MSVC's standard
    // library, with its iterator debugging on (its Debug default), allocates
    // a std::_Container_proxy through the container's allocator before the
    // first node.
    template<typename Type>
    struct pool_allocator_bookkeeping : std::false_type
    {};

#if defined(_MSVC_STL_VERSION)

    // pool_allocator_bookkeeping
    //   trait (specialization): true for MSVC's std::_Container_proxy.
    template<>
    struct pool_allocator_bookkeeping<std::_Container_proxy> : std::true_type
    {};
#endif  // _MSVC_STL_VERSION

NS_END

// DPoolAllocator
//   class: an Allocator over a DNodePool, for node-based containers.
//   Every rebound copy shares the same DNodePool, which is what makes this
// work: the container rebinds to its private node type, and THAT
// instantiation's sizeof is what configures the pool.
template<typename Type>
class DPoolAllocator
{
public:
    // 2.1    Types and rebinding
    //--------------------------------------------------------------------------
    using value_type      = Type;
    using pointer         = Type*;
    using const_pointer   = const Type*;
    using reference       = Type&;
    using const_reference = const Type&;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;

    // propagate_on_container_move_assignment
    //   trait: move assignment carries the allocator, which is correct
    // because the allocator is a reference - moving it moves the reference,
    // never the pool.
    using propagate_on_container_move_assignment = std::true_type;

    // is_always_equal
    //   trait: FALSE. Two DPoolAllocators are interchangeable only when they
    // name the same DNodePool, so the containers must compare them. Declaring
    // this true is how memory from one pool ends up returned to another.
    using is_always_equal = std::false_type;

    // rebind
    //   trait: the C++11 spelling containers still reach for. Every rebound
    // allocator shares the SAME DNodePool.
    template<typename Other>
    struct rebind
    {
        using other = DPoolAllocator<Other>;
    };

    // 2.2    Construction and allocation
    //--------------------------------------------------------------------------
    /**
     * @brief Draws from a node pool.
     *
     * @param[in] _pool  the pool; it must outlive every container holding this
     *                   allocator, and every copy of it.
     */
    explicit D_INLINE
    DPoolAllocator(
        DNodePool& _pool
    ) noexcept
        : m_pool(&_pool)
    {}

    /**
     * @brief Converts from an allocator of another type, sharing its pool.
     *
     * @tparam Other  the other allocator's value type.
     * @param[in] _other  the allocator to share the pool of.
     *
     * This is the conversion the container performs when it rebinds to its node
     * type, and the point at which the real node size becomes knowable.
     */
    template<typename Other>
    D_INLINE
    DPoolAllocator(
        const DPoolAllocator<Other>& _other
    ) noexcept
        : m_pool(_other.resource())
    {}

    /**
     * @brief Storage for objects: a single node from the pool, anything else
     *        from its fallback source.
     *
     * @warning Allocates. The first node configures the pool.
     *
     * @param[in] _count  the objects.
     * @return the storage; never `NULL`.
     * @throws std::bad_array_new_length for a `_count` past max_size(), as
     *         std::allocator does; std::bad_alloc when neither the pool nor its
     *         source can serve it.
     *
     * An array, or the standard library's bookkeeping, goes to the fallback
     * without configuring the pool, since pool slots are individually recycled
     * and are not guaranteed adjacent.
     */
    D_INLINE
    pointer allocate(
        size_type _count
    )
    {
        if (_count > max_size())
        {
            internal::fail_array_length();
        }

        void* const storage = ( (_count == 1) &&
                    (!internal::pool_allocator_bookkeeping<Type>::value) )
            ? m_pool->acquire(static_cast<DMemSize>(sizeof(Type)),
                              align_of<Type>::value)
            : m_pool->acquire_unpooled(
                  static_cast<DMemSize>(_count * sizeof(Type)),
                  align_of<Type>::value);

        if (!storage)
        {
            internal::fail_allocation();
        }

        return static_cast<pointer>(storage);
    }

    /**
     * @brief Returns storage to whichever of the two it came from.
     *
     * @param[in] _ptr    the storage.
     * @param[in] _count  the objects it was allocated for.
     */
    D_INLINE
    void deallocate(
        pointer   _ptr,
        size_type _count
    ) noexcept
    {
        m_pool->release(static_cast<void*>(_ptr),
                        static_cast<DMemSize>(_count * sizeof(Type)),
                        align_of<Type>::value);

        return;
    }

    /**
     * @brief The largest count allocate() could be asked for.
     *
     * @return the count.
     */
    D_INLINE
    size_type max_size() const noexcept
    {
        return (static_cast<size_type>(D_MEM_SIZE_MAX) / sizeof(Type));
    }

    /**
     * @brief The node pool this allocator draws from, so a rebound copy can
     *        share it.
     *
     * @return the pool.
     */
    D_INLINE
    DNodePool* resource() const noexcept
    {
        return m_pool;
    }

private:

    DNodePool* m_pool;
};

// 2.3    Equality
//------------------------------------------------------------------------------
/**
 * @brief Says whether two DPoolAllocators are interchangeable: they are exactly
 *        when they name the same DNodePool. Anything looser would let a
 *        container give memory back to a pool that never gave it out.
 *
 * @tparam Left   the left allocator's value type.
 * @tparam Right  the right allocator's value type.
 * @param[in] _left   one allocator.
 * @param[in] _right  the other.
 * @return `true` when they name the same DNodePool.
 */
template<typename Left,
         typename Right>
D_INLINE
bool
operator==(
    const DPoolAllocator<Left>&  _left,
    const DPoolAllocator<Right>& _right
) noexcept
{
    return (_left.resource() == _right.resource());
}

/**
 * @brief Says whether two DPoolAllocators are not interchangeable: they are
 *        exactly when they name the same DNodePool. Anything looser would let a
 *        container give memory back to a pool that never gave it out.
 *
 * @tparam Left   the left allocator's value type.
 * @tparam Right  the right allocator's value type.
 * @param[in] _left   one allocator.
 * @param[in] _right  the other.
 * @return `true` when they name different DNodePools.
 */
template<typename Left,
         typename Right>
D_INLINE
bool
operator!=(
    const DPoolAllocator<Left>&  _left,
    const DPoolAllocator<Right>& _right
) noexcept
{
    return !(_left == _right);
}


//==============================================================================
// 3.  THE ARENA ALLOCATOR
//==============================================================================

// DArenaAllocator
//   class: an Allocator over an arena, for variable-size allocations in a
// phase-scoped workload.
//   DEALLOCATE IS A NO-OP. A std::vector over this allocator will leave every
// earlier buffer behind as it grows, and a container that is filled and
// cleared repeatedly will consume the arena without bound. That is not a
// defect being tolerated - it is what an arena is - and the right response
// is to reset the arena at the end of the phase, not to reach for a different
// allocator.
template<typename Type>
class DArenaAllocator
{
public:
    // 3.1    Types and rebinding
    //--------------------------------------------------------------------------
    using value_type      = Type;
    using pointer         = Type*;
    using const_pointer   = const Type*;
    using size_type       = std::size_t;
    using difference_type = std::ptrdiff_t;

    using propagate_on_container_move_assignment = std::true_type;
    using is_always_equal                        = std::false_type;

    // rebind
    //   trait: the C++11 spelling containers still reach for.
    template<typename Other>
    struct rebind
    {
        using other = DArenaAllocator<Other>;
    };

    // 3.2    Construction and allocation
    //--------------------------------------------------------------------------
    /**
     * @brief Draws from an arena.
     *
     * @param[in] _arena  the arena; it must outlive every container holding
     *                    this allocator.
     */
    explicit D_INLINE
    DArenaAllocator(
        DArena& _arena
    ) noexcept
        : m_arena(&_arena)
    {}

    /**
     * @brief Converts from an allocator of another type, sharing its arena: the
     *        conversion a container performs when it rebinds.
     *
     * @tparam Other  the other allocator's value type.
     * @param[in] _other  the allocator to share the arena of.
     */
    template<typename Other>
    D_INLINE
    DArenaAllocator(
        const DArenaAllocator<Other>& _other
    ) noexcept
        : m_arena(_other.resource())
    {}

    /**
     * @brief Storage for objects, aligned for Type.
     *
     * @warning Allocates from the arena. The product is guarded against
     *          overflow by the kernel.
     *
     * @param[in] _count  the objects.
     * @return the storage; never `NULL`.
     * @throws std::bad_alloc when the arena cannot serve it.
     */
    D_INLINE
    pointer allocate(
        size_type _count
    )
    {
        void* storage = ::d_arena_allocate_array(
            m_arena,
            static_cast<DMemSize>(_count),
            size_of<Type>::value,
            align_of<Type>::value);

        if (!storage)
        {
            internal::fail_allocation();
        }

        return static_cast<pointer>(storage);
    }

    /**
     * @brief Does nothing: an arena reclaims in bulk.
     *
     * @param[in] _ptr    the storage; unused.
     * @param[in] _count  the objects; unused.
     *
     * Pretending otherwise here would be the lie that makes the trade
     * invisible; see the class comment.
     */
    D_INLINE
    void deallocate(
        pointer   _ptr,
        size_type _count
    ) noexcept
    {
        D_MEM_UNUSED(_ptr);
        D_MEM_UNUSED(_count);

        return;
    }

    /**
     * @brief The largest count allocate() could be asked for.
     *
     * @return the count.
     */
    D_INLINE
    size_type max_size() const noexcept
    {
        return (static_cast<size_type>(D_MEM_SIZE_MAX) / sizeof(Type));
    }

    /**
     * @brief The arena this allocator draws from.
     *
     * @return the arena.
     */
    D_INLINE
    DArena* resource() const noexcept
    {
        return m_arena;
    }

private:

    DArena* m_arena;
};

// 3.3    Equality
//------------------------------------------------------------------------------
/**
 * @brief Says whether two DArenaAllocators are interchangeable: they are
 *        exactly when they name the same arena. Anything looser would let a
 *        container give memory back to an arena that never gave it out.
 *
 * @tparam Left   the left allocator's value type.
 * @tparam Right  the right allocator's value type.
 * @param[in] _left   one allocator.
 * @param[in] _right  the other.
 * @return `true` when they name the same arena.
 */
template<typename Left,
         typename Right>
D_INLINE
bool
operator==(
    const DArenaAllocator<Left>&  _left,
    const DArenaAllocator<Right>& _right
) noexcept
{
    return (_left.resource() == _right.resource());
}

/**
 * @brief Says whether two DArenaAllocators are not interchangeable: they are
 *        exactly when they name the same arena. Anything looser would let a
 *        container give memory back to an arena that never gave it out.
 *
 * @tparam Left   the left allocator's value type.
 * @tparam Right  the right allocator's value type.
 * @param[in] _left   one allocator.
 * @param[in] _right  the other.
 * @return `true` when they name different arenas.
 */
template<typename Left,
         typename Right>
D_INLINE
bool
operator!=(
    const DArenaAllocator<Left>&  _left,
    const DArenaAllocator<Right>& _right
) noexcept
{
    return !(_left == _right);
}


//==============================================================================
// 4.  THE COST LAW
//==============================================================================
//   both adapters are one pointer, and the assertions say so. An allocator
// that grew a second member would be copied into every rebound instantiation
// of every container using it, which is the one place in this subframework
// where a stray member multiplies.

D_STATIC_ASSERT(sizeof(DPoolAllocator<char>) == sizeof(void*),
                "DPoolAllocator must be exactly one pointer");
D_STATIC_ASSERT(sizeof(DPoolAllocator<double>) == sizeof(void*),
                "DPoolAllocator must be exactly one pointer, "
                "per instantiation");
D_STATIC_ASSERT(sizeof(DArenaAllocator<char>) == sizeof(void*),
                "DArenaAllocator must be exactly one pointer");

//   DNodePool is DELIBERATELY EXEMPT from the cost law, and the exemption is
// worth stating rather than leaving to be noticed. Every other wrapper in this
// subframework derives from a C kernel and adds nothing, because everything it
// does the kernel already did. DNodePool is not a wrapper: it holds a dj_pool
// it has not configured yet, plus the source and geometry it will configure it
// WITH, plus a flag saying whether it has. Those members exist because the
// problem is C++-only - a container's node type has no portable name, so its
// size cannot arrive until the container rebinds - and a C caller, who always
// knows what it is allocating, has no use for any of it. Claiming the cost law
// here would mean either lying about the members or pushing deferred
// initialization into the kernel to serve a language feature the kernel does
// not have.
D_STATIC_ASSERT(sizeof(DNodePool) > sizeof(::dj_pool),
                "DNodePool is a deferred-configuration holder, not a "
                "zero-cost wrapper; if this ever becomes equal, the deferral "
                "state has been lost");

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_MEMORY_POOL_ALLOCATOR_HPP
