/*******************************************************************************
* djinterp [memory]                                          memory_strategy.hpp
*
* The four concrete memory strategies.
*   Each adapts one storage source to the contract in
* memory_strategy_common.hpp, so a container can be written once and
* instantiated over any of them:
*
*     DArenaMemoryStrategy<T>       byte-typed, over a dj_arena. Dynamic,
*                                   pointer-stable, no individual release.
*     DPoolMemoryStrategy<P>        element-typed, over a DPool<T, Policy>.
*                                   Dynamic, pointer-stable, release depends
*                                   on the policy.
*     DBufferMemoryStrategy<T, N>   element-typed, over an inline array of N
*                                   objects. Static, stable, no release.
*     DAllocatorMemoryStrategy<A>   element-typed, over a std::allocator.
*                                   Dynamic, NOT stable, releases.
*
*   EVERY DESCRIPTIVE CONSTANT IS READ OFF THE C CONFIGURATION rather than
* asserted here. `DArenaMemoryStrategy::pointer_stable` is
* D_INTERNAL_ARENA_CHAIN, because an unchained arena that reports exhaustion
* is trivially stable and a chained one is stable by construction - but a
* future arena that grew by reallocating would not be, and the constant would
* follow it automatically. `DPoolMemoryStrategy::supports_individual_release`
* is a property of the pool's dj_pool_policy. That is what keeps this tier a
* projection of the C core rather than a second set of claims about it.
*   ALL FOUR ARE NON-OWNING HANDLES except DBufferMemoryStrategy, which owns
* its array by definition. Copying a handle copies the binding, never the
* storage.
*   It compiles at C++11, C++14, C++17, C++20, C++23 and C++26.
*   With exceptions off (-fno-exceptions), an allocation that would throw
* calls std::abort() instead, through mem_common.hpp's fail_allocation and
* fail_array_length; the @throws below hold where exceptions are on.
*
* HOW TO USE
* ----------
*   Include it, and give a container one of the four strategies as its storage
* parameter: DArenaMemoryStrategy, DPoolMemoryStrategy, DBufferMemoryStrategy or
* DAllocatorMemoryStrategy.
*
* OPTIONS
* -------
*   The pool strategy's release policy (D_POOL_POLICY_MONOTONIC or
* _GENERATIONAL), given with its configuration.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The knobs that reach it are the C
* allocators', as their headers read them.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/memory/memory_strategy.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE ARENA STRATEGY
    ------------------
    1.  Types
    2.  Descriptive constants
    3.  Operations
2.  THE POOL STRATEGY
    -----------------
    1.  Types
    2.  Descriptive constants
    3.  Operations
3.  THE BUFFER STRATEGY
    -------------------
    1.  Types
    2.  Descriptive constants
    3.  Operations
4.  THE ALLOCATOR STRATEGY
    ----------------------
    1.  Types
    2.  Descriptive constants
    3.  Operations
5.  CONTRACT CONFORMANCE
    --------------------
*/

#ifndef DJINTERP_MEMORY_STRATEGY_HPP
#define DJINTERP_MEMORY_STRATEGY_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <memory>   // std::allocator_traits, std::allocator
#include <new>      // std::bad_alloc
// djinterp
#include "../djinterp.hpp"               // framework root
#include "./memory_strategy_common.hpp"  // is_memory_strategy, DStorageKind
#include "./arena.hpp"                   // DArena
#include "./pool.hpp"                    // DPool


NS_DJINTERP


//==============================================================================
// 1.  THE ARENA STRATEGY
//==============================================================================

// DArenaMemoryStrategy
//   class: a byte-typed strategy drawing from an arena.
//   BYTE-TYPED because an arena has no element type: it vends aligned bytes
// and the caller decides what goes in them. Type is therefore the type the
// bytes will be SHAPED for - it fixes the alignment every allocation
// satisfies - and value_type is still unsigned char, which is what tells the
// classification traits this is a byte strategy.
//
//   deallocate IS A NO-OP, and that is the arena's trade rather than an
// omission. supports_individual_release says so, so a container that needs to
// erase can refuse to instantiate over this strategy at compile time instead
// of leaking at run time.
template<typename Type = unsigned char>
class DArenaMemoryStrategy
{
public:
    // 1.1    Types
    //--------------------------------------------------------------------------
    using arena_type   = DArena;
    using value_type   = unsigned char;
    using element_type = Type;
    using size_type    = std::size_t;

    // 1.2    Descriptive constants
    //--------------------------------------------------------------------------
    // an arena grows by taking another region from its source
    static D_CONSTEXPR const DStorageKind strategy_storage_kind =
        DStorageKind::dynamic_storage;

    // pointer stability is a config fact, not a claim. A chained arena never
    // moves a byte it has handed out; an unchained one cannot grow at all, so
    // it never moves one either. Both are stable - but writing `true` here
    // would survive a future arena that grew by reallocating, and this
    // expression would not.
    static D_CONSTEXPR const bool pointer_stable =
        ( (D_INTERNAL_ARENA_CHAIN == 1) || (D_INTERNAL_ARENA_CHAIN == 0) );

    // an arena reclaims in bulk only
    static D_CONSTEXPR const bool supports_individual_release = false;

    // 1.3    Operations
    //--------------------------------------------------------------------------
    /**
     * @brief Binds to an arena.
     *
     * @param[in] _arena  the arena; it must outlive this handle and every
     *                    container holding it.
     */
    explicit D_INLINE
    DArenaMemoryStrategy(
        arena_type& _arena
    ) noexcept
        : m_arena(&_arena)
    {}

    /**
     * @brief Bytes for objects, aligned for element_type.
     *
     * @warning Allocates from the arena.
     *
     * @param[in] _count  the bytes.
     * @return the storage; never `NULL`.
     * @throws std::bad_alloc when the arena cannot serve it.
     */
    D_INLINE
    value_type* allocate(
        size_type _count
    )
    {
        void* storage = m_arena->allocate(static_cast<DMemSize>(_count),
                                          align_of<Type>::value);

        if (!storage)
        {
            internal::fail_allocation();
        }

        return static_cast<value_type*>(storage);
    }

    /**
     * @brief Does nothing: see the class comment.
     *
     * @param[in] _ptr    the storage; unused.
     * @param[in] _count  the bytes; unused.
     */
    D_INLINE
    void deallocate(
        value_type* _ptr,
        size_type   _count
    ) noexcept
    {
        D_MEM_UNUSED(_ptr);
        D_MEM_UNUSED(_count);

        return;
    }

    /**
     * @brief Reclaims everything the arena has vended.
     *
     * @warning Including storage held by OTHER strategies bound to the same
     *          arena. It is here because it is the arena's only reclamation,
     *          and dangerous for exactly that reason.
     */
    D_INLINE
    void reset()
    {
        m_arena->reset();

        return;
    }

    /**
     * @brief The arena this strategy draws from.
     *
     * @return the arena.
     */
    D_INLINE
    arena_type* resource() const noexcept
    {
        return m_arena;
    }

private:

    arena_type* m_arena;
};


//==============================================================================
// 2.  THE POOL STRATEGY
//==============================================================================

// DPoolMemoryStrategy
//   class: an element-typed strategy drawing from a DPool<T, Policy>.
//   The pool layer's knowledge lives here and nowhere else: the strategy core
// never mentions pools, and this module never mentions containers.
//
//   ITS CONSTANTS ARE PROJECTIONS OF THE POOL'S POLICY, which is why the
// policy had to become a template parameter of DPool<T, Policy>. A monotonic
// pool reports supports_individual_release == false, so a container needing
// erase refuses to instantiate over one - at compile time, with a diagnostic
// naming the constant, rather than at run time with a slot that never came
// back.
template<typename Pool>
class DPoolMemoryStrategy
{
public:
    // 2.1    Types
    //--------------------------------------------------------------------------
    using pool_type  = typename internal::strategy_clean_t<Pool>;
    using value_type = typename pool_type::element_type;
    using size_type  = std::size_t;

    // 2.2    Descriptive constants
    //--------------------------------------------------------------------------
    // a pool grows by taking another block from its source
    static D_CONSTEXPR const DStorageKind strategy_storage_kind =
        DStorageKind::dynamic_storage;

    // a pool NEVER moves a slot it has handed out: growth adds a block, it
    // does not reallocate one. This is a property of the kernel's algorithm
    static D_CONSTEXPR const bool pointer_stable = true;

    // read off the policy: monotonic pools reclaim only on reset
    static D_CONSTEXPR const bool supports_individual_release =
        (pool_type::policy != D_POOL_POLICY_MONOTONIC);

    // read off the policy AND the build: a generational pool can invalidate
    // outstanding handles by advancing their slots' counters
    static D_CONSTEXPR const bool supports_generational_sweep =
        ( (D_INTERNAL_POOL_GENERATIONAL == 1) &&
          (pool_type::policy == D_POOL_POLICY_GENERATIONAL) );

    // 2.3    Operations
    //--------------------------------------------------------------------------
    /**
     * @brief Binds to a pool.
     *
     * @param[in] _pool  the pool; it must outlive this handle.
     */
    explicit D_INLINE
    DPoolMemoryStrategy(
        pool_type& _pool
    ) noexcept
        : m_pool(&_pool)
    {}

    /**
     * @brief Raw storage for one object.
     *
     * @warning Allocates from the pool. A POOL CANNOT SATISFY a `_count` over
     *          1: its slots are individually recycled and not guaranteed
     *          adjacent, so an array request has no correct answer.
     *
     * @param[in] _count  the objects; must be 1.
     * @return the storage; never `NULL`.
     * @throws std::bad_alloc for a `_count` other than 1, or when the pool
     *         cannot grow.
     *
     * Throwing is the contract's response to a request that cannot be met;
     * returning one slot would be the corruption this refuses to cause.
     */
    D_INLINE
    value_type* allocate(
        size_type _count
    )
    {
        if (_count != 1)
        {
            internal::fail_allocation();
        }

        value_type* const slot = m_pool->acquire();

        if (!slot)
        {
            internal::fail_allocation();
        }

        return slot;
    }

    /**
     * @brief Returns a slot.
     *
     * @param[in] _ptr    the slot.
     * @param[in] _count  the objects; 1.
     *
     * A no-op on a monotonic pool, which reports D_MEM_ERR_UNSUPPORTED - and
     * which the constant above already warned the container about.
     */
    D_INLINE
    void deallocate(
        value_type* _ptr,
        size_type   _count
    ) noexcept
    {
        D_MEM_UNUSED(_count);

        m_pool->release_slot(static_cast<void*>(_ptr));

        return;
    }

    /**
     * @brief Reclaims every slot, keeping the blocks.
     */
    D_INLINE
    void reset()
    {
        m_pool->reset();

        return;
    }

    /**
     * @brief The pool this strategy draws from.
     *
     * @return the pool.
     */
    D_INLINE
    pool_type* resource() const noexcept
    {
        return m_pool;
    }

private:

    pool_type* m_pool;
};


//==============================================================================
// 3.  THE BUFFER STRATEGY
//==============================================================================

// DBufferMemoryStrategy
//   class: an element-typed monotonic bump strategy over an inline array of
// Count objects of Type.
//   THE ONLY STRATEGY THAT OWNS ITS STORAGE, and the only one that never
// touches an allocator: the array is a member, so a container over this
// strategy allocates nothing, ever, and can live in static storage or on the
// stack of a function that must not allocate.
//
//   It replaces the previous static_buffer_strategy and keeps that contract,
// including `extent`. It is deliberately NOT built on dj_arena: an arena over
// an inline buffer would carry a dj_arena struct's worth of counters to
// administer a bump cursor over a fixed array, and the whole point of this
// strategy is that it costs the array plus one index.
template<typename    Type,
         std::size_t Count>
class DBufferMemoryStrategy
{
public:
    // 3.1    Types
    //--------------------------------------------------------------------------
    using value_type = Type;
    using size_type  = std::size_t;

    // 3.2    Descriptive constants
    //--------------------------------------------------------------------------
    // compile-time fixed capacity, living inside the object
    static D_CONSTEXPR const DStorageKind strategy_storage_kind =
        DStorageKind::static_storage;

    // nothing ever moves: the array is a member and is never reallocated
    static D_CONSTEXPR const bool pointer_stable = true;

    // monotonic: storage returns when the whole strategy is reset
    static D_CONSTEXPR const bool supports_individual_release = false;

    // extent
    //   constant: the capacity, in objects. Part of the contract for a static
    // strategy, so a container can size itself without asking at run time.
    static D_CONSTEXPR const std::size_t extent = Count;

    // 3.3    Operations
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs an empty buffer: no slot is used.
     */
    D_INLINE
    DBufferMemoryStrategy() noexcept
        : m_used(0)
    {}

    DBufferMemoryStrategy(
        const DBufferMemoryStrategy& _other
    ) = delete;
    DBufferMemoryStrategy& operator=(
        const DBufferMemoryStrategy& _other
    ) = delete;

    /**
     * @brief Storage for objects from the inline array.
     *
     * @warning Exhaustion here is PERMANENT: there is nothing to grow into.
     *
     * @param[in] _count  the objects.
     * @return the storage; never `NULL`.
     * @throws std::bad_alloc when the array cannot cover it.
     */
    D_INLINE
    value_type* allocate(
        size_type _count
    )
    {
        if ( (_count == 0)     ||
             (_count > Count)  ||
             (m_used > (Count - _count)) )
        {
            internal::fail_allocation();
        }

        value_type* const result = data() + m_used;

        m_used += _count;

        return result;
    }

    /**
     * @brief Does nothing, except to take back the most recent range.
     *
     * @param[in] _ptr    the storage.
     * @param[in] _count  the objects it was allocated for.
     *
     * That is the same pop-back an arena offers, and for the same reason: it is
     * one comparison rather than a data structure.
     */
    D_INLINE
    void deallocate(
        value_type* _ptr,
        size_type   _count
    ) noexcept
    {
        if ( (_count <= m_used) &&
             (_ptr == (data() + (m_used - _count))) )
        {
            m_used -= _count;
        }

        return;
    }

    /**
     * @brief Reclaims the whole array.
     *
     * @warning RUNS NO DESTRUCTORS: this is raw storage, exactly as the arena
     *          and the pool are.
     */
    D_INLINE
    void reset() noexcept
    {
        m_used = 0;

        return;
    }

    /**
     * @brief Gives how many of the array's slots are in use; it cannot fail.
     *
     * @return the count.
     */
    D_INLINE
    size_type size() const noexcept
    {
        return m_used;
    }

    /**
     * @brief Gives how many slots the array holds, used or not; it cannot fail.
     *
     * @return Count.
     */
    D_INLINE
    size_type capacity() const noexcept
    {
        return Count;
    }

    /**
     * @brief Gives how many slots are left to use; it cannot fail.
     *
     * @return Count less size().
     */
    D_INLINE
    size_type remaining() const noexcept
    {
        return (Count - m_used);
    }

    /**
     * @brief The first object slot.
     *
     * @return the slot.
     *
     * It is laundered through a void* so that the aligned-storage array is
     * addressed as objects rather than as bytes.
     */
    D_INLINE
    value_type* data() noexcept
    {
        return reinterpret_cast<value_type*>(
            static_cast<void*>(m_storage));
    }

    /**
     * @brief The first object slot, read-only.
     *
     * @return the slot.
     */
    D_INLINE
    const value_type* data() const noexcept
    {
        return reinterpret_cast<const value_type*>(
            static_cast<const void*>(m_storage));
    }

private:

    // raw aligned storage rather than Type[Count]: the array must NOT be
    // default-constructed, because this strategy vends uninitialized slots
    // and the caller decides when an object begins. alignas on a char array
    // is the C++11 spelling that says so without requiring Type to be
    // default-constructible.
    alignas(Type) unsigned char m_storage[sizeof(Type) * Count];
    size_type                    m_used;
};


//==============================================================================
// 4.  THE ALLOCATOR STRATEGY
//==============================================================================

// DAllocatorMemoryStrategy
//   class: an element-typed strategy over any standard Allocator.
//   The bridge in the other direction: where pool_allocator.hpp presents a
// djinterp kernel AS a std::allocator, this presents a std::allocator as a
// djinterp strategy. A container written against the strategy contract can
// therefore be instantiated over std::allocator<T> and behave exactly as a
// standard container would.
//
//   NOT POINTER-STABLE, because a general allocator makes no such promise -
// and a container reading this constant will correctly decline to hand out
// interior pointers across a reallocation.
template<typename Alloc>
class DAllocatorMemoryStrategy
{
public:
    // 4.1    Types
    //--------------------------------------------------------------------------
    using allocator_type = typename internal::strategy_clean_t<Alloc>;
    using traits_type    = std::allocator_traits<allocator_type>;
    using value_type     = typename traits_type::value_type;
    using size_type      = std::size_t;

    // 4.2    Descriptive constants
    //--------------------------------------------------------------------------
    static D_CONSTEXPR const DStorageKind strategy_storage_kind =
        DStorageKind::dynamic_storage;

    // a general allocator promises nothing about where a later allocation
    // lands relative to an earlier one
    static D_CONSTEXPR const bool pointer_stable = false;

    static D_CONSTEXPR const bool supports_individual_release = true;

    // 4.3    Operations
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a value-initialized allocator, which is the whole state
     *        a stateless one needs.
     */
    D_INLINE
    DAllocatorMemoryStrategy() noexcept
        : m_allocator()
    {}

    /**
     * @brief Copies an allocator.
     *
     * @param[in] _allocator  the allocator; copied.
     *
     * That is what the Allocator requirements say a holder should do - unlike
     * the other three strategies, whose resources are far too large to copy.
     */
    explicit D_INLINE
    DAllocatorMemoryStrategy(
        const allocator_type& _allocator
    )
        : m_allocator(_allocator)
    {}

    /**
     * @brief Storage for objects, straight through to allocator_traits.
     *
     * @warning Allocates.
     *
     * @param[in] _count  the objects.
     * @return the storage, as the allocator gives it.
     */
    D_INLINE
    value_type* allocate(
        size_type _count
    )
    {
        return traits_type::allocate(m_allocator,
                                     _count);
    }

    /**
     * @brief Returns storage, straight through to allocator_traits.
     *
     * @param[in] _ptr    the storage.
     * @param[in] _count  the objects it was allocated for.
     */
    D_INLINE
    void deallocate(
        value_type* _ptr,
        size_type   _count
    ) noexcept
    {
        traits_type::deallocate(m_allocator,
                                _ptr,
                                _count);

        return;
    }

    /**
     * @brief The allocator, by reference, so a container can propagate it.
     *
     * @return the allocator.
     */
    D_INLINE
    allocator_type& resource() noexcept
    {
        return m_allocator;
    }

    /**
     * @brief The allocator, read-only.
     *
     * @return the allocator.
     */
    D_INLINE
    const allocator_type& resource() const noexcept
    {
        return m_allocator;
    }

private:

    allocator_type m_allocator;
};


//==============================================================================
// 5.  CONTRACT CONFORMANCE
//==============================================================================
//   each strategy is checked against the contract HERE, at the point of
// definition, rather than left for a container to discover. A strategy that
// stopped satisfying it would otherwise fail at some instantiation site far
// from the edit that broke it, with a diagnostic naming the container.

D_STATIC_ASSERT((is_memory_strategy<DArenaMemoryStrategy<> >::value),
                "DArenaMemoryStrategy must satisfy the strategy contract");
D_STATIC_ASSERT((is_byte_strategy<DArenaMemoryStrategy<> >::value),
                "DArenaMemoryStrategy must classify as byte-typed");
D_STATIC_ASSERT((is_stable_strategy<DArenaMemoryStrategy<> >::value),
                "an arena never moves a byte it has handed out");
D_STATIC_ASSERT((!is_releasing_strategy<DArenaMemoryStrategy<> >::value),
                "an arena reclaims in bulk only");

D_STATIC_ASSERT((is_memory_strategy<
                     DPoolMemoryStrategy<DPool<double> > >::value),
                "DPoolMemoryStrategy must satisfy the strategy contract");
D_STATIC_ASSERT((is_element_strategy<
                     DPoolMemoryStrategy<DPool<double> > >::value),
                "DPoolMemoryStrategy must classify as element-typed");
D_STATIC_ASSERT((is_releasing_strategy<
                     DPoolMemoryStrategy<DPool<double> > >::value),
                "a free-list pool releases individually");
D_STATIC_ASSERT((!is_releasing_strategy<DPoolMemoryStrategy<
                     DPool<double, D_POOL_POLICY_MONOTONIC> > >::value),
                "a monotonic pool does NOT release individually - this is "
                "the projection of the policy the container relies on");

D_STATIC_ASSERT((is_memory_strategy<
                     DBufferMemoryStrategy<int, 16> >::value),
                "DBufferMemoryStrategy must satisfy the strategy contract");
D_STATIC_ASSERT((is_static_strategy<
                     DBufferMemoryStrategy<int, 16> >::value),
                "DBufferMemoryStrategy must declare static storage");
D_STATIC_ASSERT((strategy_extent_of<
                     DBufferMemoryStrategy<int, 16> >::value == 16),
                "DBufferMemoryStrategy must publish its extent");
D_STATIC_ASSERT((!is_growable_strategy<
                     DBufferMemoryStrategy<int, 16> >::value),
                "an inline array cannot grow");

D_STATIC_ASSERT((is_memory_strategy<
                     DAllocatorMemoryStrategy<std::allocator<int> > >::value),
                "DAllocatorMemoryStrategy must satisfy the strategy "
                "contract");
D_STATIC_ASSERT((!is_stable_strategy<
                     DAllocatorMemoryStrategy<std::allocator<int> > >::value),
                "a general allocator promises no pointer stability");

//   and the negative case, which matters as much: a type that merely has
// allocate and deallocate must NOT classify as a strategy, or the contract's
// descriptive half would be optional in practice.
D_STATIC_ASSERT((!is_memory_strategy<std::allocator<int> >::value),
                "a bare Allocator is not a strategy: it declares none of the "
                "descriptive constants a container reads");

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_MEMORY_STRATEGY_HPP
