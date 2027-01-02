/*******************************************************************************
* djinterp [sync]                                                        cow.hpp
*
* Copy-on-write and immutable snapshot primitives for the thread-safe
* framework.
*   Building blocks for containers that use value-sharing semantics
* (copy-on-write), or that need consistent, immutable views of mutable data
* (snapshots):
*
*   DCowPtr<T>             an intrusive reference-counted copy-on-write smart
*                          pointer. It shares a single allocation across
*                          readers, and clones on the first write when more
*                          than one owns it.
*   DImmutableSnapshot<T>  a frozen, reference-counted view of a container
*                          state. Cheap to create (one atomic increment),
*                          cheap to copy (shared), never mutated after
*                          construction.
*   DCowState<T, Policy>   DCowPtr with a lock policy and a version stamp:
*                          the canonical building block for copy-on-write
*                          containers.
*
*   DCowPtr uses an intrusive control block (an embedded count) to avoid the
* double allocation of std::shared_ptr, and every count operation uses
* acquire and release ordering. DImmutableSnapshot holds a DCowPtr and exposes
* only const access; its copies share the same underlying data. DCowState
* provides the mutation protocol: read() returns a const view, write() clones
* on write and bumps the version.
*   The header is empty below C++11, since it needs atomics and move
* semantics.
*
* HOW TO USE
* ----------
*   Include it, or threadsafe.hpp. Hold the shared value in a DCowPtr: read()
* gives a const view, and write() copies the value first where another holder
* shares it; a DImmutableSnapshot keeps one version as it was.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/sync/cow.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.07
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CONTROL BLOCK
    -----------------
2.  THE COPY-ON-WRITE POINTER
    -------------------------
    1.  Construction
    2.  Copying and moving
    3.  Reading
    4.  Writing
    5.  Observers
    6.  Detaching and swapping
    7.  Implementation
3.  THE IMMUTABLE SNAPSHOT
    ----------------------
    1.  Construction
    2.  Access
4.  THE COPY-ON-WRITE STATE
    -----------------------
    1.  Types
    2.  Construction
    3.  Reading
    4.  Writing
    5.  Snapshots and versions
    6.  Replacing
    7.  Direct access
*/

#ifndef DJINTERP_SYNC_COW_HPP
#define DJINTERP_SYNC_COW_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (README
// rule 5). The owner's ruling: compile at every level first; port to C++98
// only where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <atomic>   // std::atomic
#include <cstddef>  // std::size_t
#include <utility>  // std::move, std::forward, std::declval
// djinterp
#include "./lock_policy.hpp"                // DDefaultLockPolicy
#include "./atomic.hpp"                     // DAtomicVersion
#include "./concurrency_strategy_tags.hpp"  // DCowStrategyTag
#include "./sync_common.hpp"                // D_NONMOVABLE
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP


//==============================================================================
// 1.  THE CONTROL BLOCK
//==============================================================================

// intrusive reference-counted control block. Embedded
// directly in the cow allocation alongside the managed
// object, avoiding the double allocation of shared_ptr.

NS_INTERNAL

    // DCowControlBlock
    //   struct: reference count and managed object storage.
    template<typename Type>
    struct DCowControlBlock
    {
        std::atomic<std::size_t> refcount;
        Type                    value;

        /**
         * @brief Constructs the managed object in place, the count at 1.
         *
         * @tparam Args  the object's constructor argument types.
         * @param[in] _args  its constructor arguments; forwarded.
         */
        template<typename... Args>
        explicit
        DCowControlBlock(
            Args&&... _args
        )
            : refcount(1),
              value(std::forward<Args>(_args)...)
        {}

        /**
         * @brief Copies a value in, the count at 1.
         *
         * @param[in] _src  the value; copied.
         */
        explicit
        DCowControlBlock(
            const Type& _src
        )
            : refcount(1),
              value(_src)
        {}

        /**
         * @brief Moves a value in, the count at 1.
         *
         * @param[in,out] _src  the value; moved from.
         */
        explicit
        DCowControlBlock(
            Type&& _src
        )
            : refcount(1),
              value(std::move(_src))
        {}

        /**
         * @brief Counts one more owner.
         */
        void add_ref() noexcept
        {
            refcount.fetch_add(1,
                               std::memory_order_relaxed);

            return;
        }

        /**
         * @brief Counts one owner fewer.
         *
         * @return true when that was the last owner, and the caller should
         *         delete the block.
         */
        bool release() noexcept
        {
            return (refcount.fetch_sub(1,
                                       std::memory_order_acq_rel) == 1);
        }

        /**
         * @brief Says whether there is exactly one owner.
         *
         * @return true when there is.
         */
        bool is_unique() const noexcept
        {
            return (refcount.load(std::memory_order_acquire) == 1);
        }

        /**
         * @brief The number of owners.
         *
         * @return the count.
         */
        std::size_t use_count() const noexcept
        {
            return refcount.load(std::memory_order_acquire);
        }
    };

NS_END  // internal


//==============================================================================
// 2.  THE COPY-ON-WRITE POINTER
//==============================================================================

// an intrusive copy-on-write smart pointer. Several DCowPtrs can share one
// control block; on the first write while more than one owns it, the data is
// cloned into a new allocation and the writer detaches.
//   The count is atomic, but concurrent reads and writes of the SAME DCowPtr
// are NOT safe: protect the DCowPtr itself with a lock (see DCowState below),
// or give each thread its own.

// DCowPtr
//   class: an intrusive reference-counted copy-on-write smart pointer.
template<typename Type>
class DCowPtr
{
public:
    using control_block =
        internal::DCowControlBlock<Type>;

    // 2.1    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs an empty pointer.
     */
    DCowPtr() noexcept
        : m_block(nullptr)
    {}

    /**
     * @brief Makes a pointer to a new value, built from arguments.
     *
     * @warning Allocates; std::bad_alloc propagates.
     *
     * @tparam Args  the value's constructor argument types.
     * @param[in] _args  its constructor arguments; forwarded.
     * @return the pointer, the value's only owner.
     */
    template<typename... Args>
    static
    DCowPtr make(
        Args&&... _args
    )
    {
        DCowPtr result;
        result.m_block = new control_block(
            std::forward<Args>(_args)...);

        return result;
    }

    // 2.2    Copying and moving
    //--------------------------------------------------------------------------
    /**
     * @brief Shares another pointer's value.
     *
     * @param[in] _other  the pointer to share with.
     */
    DCowPtr(
        const DCowPtr& _other
    ) noexcept
        : m_block(_other.m_block)
    {
        if (m_block)
        {
            m_block->add_ref();
        }
    }

    /**
     * @brief Lets go of this pointer's value and shares another's.
     *
     * @param[in] _other  the pointer to share with.
     * @return `*this`.
     */
    DCowPtr& operator=(
        const DCowPtr& _other
    ) noexcept
    {
        if (this != &_other)
        {
            release();
            m_block = _other.m_block;

            if (m_block)
            {
                m_block->add_ref();
            }
        }

        return *this;
    }

    /**
     * @brief Takes over another pointer's value.
     *
     * @param[in,out] _other  the pointer to move from; empty afterwards.
     */
    DCowPtr(
        DCowPtr&& _other
    ) noexcept
        : m_block(_other.m_block)
    {
        _other.m_block = nullptr;
    }

    /**
     * @brief Lets go of this pointer's value and takes over another's.
     *
     * @param[in,out] _other  the pointer to move from; empty afterwards.
     * @return `*this`.
     */
    DCowPtr& operator=(
        DCowPtr&& _other
    ) noexcept
    {
        if (this != &_other)
        {
            release();
            m_block = _other.m_block;
            _other.m_block = nullptr;
        }

        return *this;
    }

    /**
     * @brief Lets go of the value, deleting it with its last owner.
     */
    ~DCowPtr()
    {
        release();
    }

    // 2.3    Reading
    //--------------------------------------------------------------------------
    /**
     * @brief The value, for reading; never clones.
     *
     * @pre the pointer is not empty.
     * @return the value.
     */
    const Type& read() const noexcept
    {
        return m_block->value;
    }

    /**
     * @brief The value, for reading; never clones.
     *
     * @pre the pointer is not empty.
     * @return a pointer to it.
     */
    const Type* operator->() const noexcept
    {
        return &m_block->value;
    }

    /**
     * @brief The value, for reading; never clones.
     *
     * @pre the pointer is not empty.
     * @return the value.
     */
    const Type& operator*() const noexcept
    {
        return m_block->value;
    }

    // 2.4    Writing
    //--------------------------------------------------------------------------
    /**
     * @brief The value, for writing, cloned first where it is shared.
     *
     * @warning Allocates where it clones; std::bad_alloc propagates. Other
     *          owners are not affected by writes.
     *
     * @pre the pointer is not empty.
     * @return the value, this pointer's alone.
     */
    Type& write()
    {
        ensure_unique();

        return m_block->value;
    }

    // 2.5    Observers
    //--------------------------------------------------------------------------
    /**
     * @brief Says whether this pointer is its value's only owner.
     *
     * @return true when it is; false for an empty pointer.
     */
    bool is_unique() const noexcept
    {
        return ( (m_block) &&
                 (m_block->is_unique()) );
    }

    /**
     * @brief The number of owners of the value.
     *
     * @return the count; 0 for an empty pointer.
     */
    std::size_t use_count() const noexcept
    {
        return m_block
            ? m_block->use_count()
            : 0;
    }

    /**
     * @brief Says whether the pointer holds a value.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const noexcept
    {
        return (m_block != nullptr);
    }

    // 2.6    Detaching and swapping
    //--------------------------------------------------------------------------
    /**
     * @brief Clones the value even if this pointer is its only owner.
     *
     * @warning Allocates; std::bad_alloc propagates.
     *
     * It guarantees that later writes will not be visible through any snapshot
     * taken before detach().
     */
    void detach()
    {
        if (m_block)
        {
            control_block* fresh =
                new control_block(m_block->value);

            release();

            m_block = fresh;
        }

        return;
    }

    /**
     * @brief Swaps two pointers' values.
     *
     * @param[in,out] _other  the other pointer.
     */
    void swap(
        DCowPtr& _other
    ) noexcept
    {
        control_block* tmp = m_block;
        m_block            = _other.m_block;
        _other.m_block     = tmp;

        return;
    }

private:
    // 2.7    Implementation
    //--------------------------------------------------------------------------
    /**
     * @brief Lets go of the value, deleting it with its last owner, and empties
     *        the pointer.
     */
    void release() noexcept
    {
        if ( (m_block) &&
             (m_block->release()) )
        {
            delete m_block;
        }

        m_block = nullptr;

        return;
    }

    /**
     * @brief Clones the value where it is shared.
     *
     * @warning Allocates where it clones; std::bad_alloc propagates.
     */
    void ensure_unique()
    {
        if ( (m_block) &&
             (!m_block->is_unique()) )
        {
            control_block* fresh =
                new control_block(m_block->value);

            release();

            m_block = fresh;
        }

        return;
    }

    control_block* m_block;
};

/**
 * @brief Swaps two pointers' values; found by argument-dependent lookup.
 *
 * @tparam Type  the value type.
 * @param[in,out] _a  the one pointer.
 * @param[in,out] _b  the other.
 */
template<typename Type>
void
swap(
    DCowPtr<Type>& _a,
    DCowPtr<Type>& _b
) noexcept
{
    _a.swap(_b);

    return;
}


//==============================================================================
// 3.  THE IMMUTABLE SNAPSHOT
//==============================================================================

// a frozen, read-only view of a container's state.
// Construction takes a copy under a lock; after that,
// the snapshot is independent and can be read without
// any synchronization.
//
// Snapshots share their data via DCowPtr - copying a
// snapshot is an atomic refcount increment, not a deep
// copy.

// DImmutableSnapshot
//   class: a frozen, read-only view of a container's state, shared by its
// copies.
template<typename Type>
class DImmutableSnapshot
{
public:
    // 3.1    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Takes a copy of a value, at version 0.
     *
     * @warning Allocates; std::bad_alloc propagates.
     *
     * @param[in] _src  the value; copied.
     */
    explicit
    DImmutableSnapshot(
        const Type& _src
    )
        : m_data(DCowPtr<Type>::make(_src)),
          m_version(0)
    {}

    /**
     * @brief Takes a copy of a value, at a version.
     *
     * @warning Allocates; std::bad_alloc propagates.
     *
     * @param[in] _src      the value; copied.
     * @param[in] _version  the version stamp.
     */
    DImmutableSnapshot(
        const Type&      _src,
        re_std::uint64_t _version
    )
        : m_data(DCowPtr<Type>::make(_src)),
          m_version(_version)
    {}

    /**
     * @brief Shares a copy-on-write pointer's value, at version 0: no copy.
     *
     * @param[in] _cow  the pointer to share with.
     */
    explicit
    DImmutableSnapshot(
        const DCowPtr<Type>& _cow
    )
        : m_data(_cow),
          m_version(0)
    {}

    /**
     * @brief Shares a copy-on-write pointer's value, at a version: no copy.
     *
     * @param[in] _cow      the pointer to share with.
     * @param[in] _version  the version stamp.
     */
    DImmutableSnapshot(
        const DCowPtr<Type>& _cow,
        re_std::uint64_t     _version
    )
        : m_data(_cow),
          m_version(_version)
    {}

    // copying and moving are cheap: the DCowPtr is shared
    DImmutableSnapshot(
        const DImmutableSnapshot& _other
    ) = default;
    DImmutableSnapshot& operator=(
        const DImmutableSnapshot& _other
    ) = default;
    DImmutableSnapshot(
        DImmutableSnapshot&& _other
    ) noexcept = default;
    DImmutableSnapshot& operator=(
        DImmutableSnapshot&& _other
    ) noexcept = default;

    // 3.2    Access
    //--------------------------------------------------------------------------
    /**
     * @brief The frozen value.
     *
     * @return the value.
     */
    const Type& get() const noexcept
    {
        return m_data.read();
    }

    /**
     * @brief The frozen value.
     *
     * @return a pointer to it.
     */
    const Type* operator->() const noexcept
    {
        return &m_data.read();
    }

    /**
     * @brief The frozen value.
     *
     * @return the value.
     */
    const Type& operator*() const noexcept
    {
        return m_data.read();
    }

    /**
     * @brief The version the snapshot was taken at.
     *
     * @return the version stamp.
     */
    re_std::uint64_t version() const noexcept
    {
        return m_version;
    }

    /**
     * @brief The number of owners of the frozen value.
     *
     * @return the count.
     */
    std::size_t use_count() const noexcept
    {
        return m_data.use_count();
    }

    /**
     * @brief Says whether the snapshot holds a value.
     *
     * @return true when it does.
     */
    explicit
    operator bool() const noexcept
    {
        return static_cast<bool>(m_data);
    }

private:
    DCowPtr<Type>    m_data;
    re_std::uint64_t m_version;
};


//==============================================================================
// 4.  THE COPY-ON-WRITE STATE
//==============================================================================

// it combines a DCowPtr, a lock policy, and a version stamp
// into a single building block for copy-on-write
// containers.
//
// read_access()  - returns a const DCowPtr (no clone)
//                  under a read lock.
// write_access() - clones the DCowPtr if shared, bumps
//                  the version, returns mutable ref
//                  under a write lock.
// snapshot()     - takes an DImmutableSnapshot under a
//                  read lock.

// DCowState
//   class: a DCowPtr with a lock policy and a version stamp: the building block
// of copy-on-write containers.
template<typename Type,
         typename Policy = DDefaultLockPolicy>
class DCowState
{
public:
    // non-copyable, non-movable: others hold references
    // or pointers INTO this object. The MACRO form is used
    // rather than the DNonmovable base because these types
    // nest one another - two empty bases in one object need
    // distinct addresses, which defeats the empty base
    // optimization and would grow every one of them.
    D_NONMOVABLE(DCowState)

    // 4.1    Types
    //--------------------------------------------------------------------------
    using lock_policy_type = Policy;
    using mutex_type =
        typename Policy::mutex_type;

    // cow_state_type
    //   alias: self-marker so that
    // `has_cow_state_type<DCowState<...>>` reports
    // true. Containers built on top of DCowState typically
    // forward this alias to identify themselves as
    // copy-on-write.
    using cow_state_type = DCowState;

    // concurrency_strategy_tag
    //   alias: declares this type as copy-on-write strategy.
    // Read by concurrency_strategy_traits.hpp tag-alias
    // fast path.
    using concurrency_strategy_tag = DCowStrategyTag;

    // 4.2    Construction
    //--------------------------------------------------------------------------
    /**
     * @brief Constructs a default value.
     *
     * @warning Allocates; std::bad_alloc propagates.
     */
    DCowState()
        : m_data(DCowPtr<Type>::make())
    {}

    /**
     * @brief Constructs from a copy of a value.
     *
     * @warning Allocates; std::bad_alloc propagates.
     *
     * @param[in] _initial  the value; copied.
     */
    explicit
    DCowState(
        const Type& _initial
    )
        : m_data(DCowPtr<Type>::make(_initial))
    {}

    /**
     * @brief Constructs from a value, moved in.
     *
     * @warning Allocates; std::bad_alloc propagates.
     *
     * @param[in,out] _initial  the value; moved from.
     */
    explicit
    DCowState(
        Type&& _initial
    )
        : m_data(DCowPtr<Type>::make(
              std::move(_initial)))
    {}

    // 4.3    Reading
    //--------------------------------------------------------------------------
    /**
     * @brief The value, for reading, under a read lock held for this call only.
     *
     * @warning Callers must not keep the reference: the lock is gone when it
     *          returns. For lasting access, use snapshot().
     *
     * @return the value.
     */
    const Type& read() const
    {
        typename Policy::read_lock_type guard(
            m_mutex);

        return m_data.read();
    }

    // 4.4    Writing
    //--------------------------------------------------------------------------
    /**
     * @brief The value, for writing, under a write lock, cloned first where
     *        snapshots share it; the version advances.
     *
     * @warning Allocates where it clones; std::bad_alloc propagates. The lock
     *          is gone when it returns.
     *
     * @return the value.
     */
    Type& write()
    {
        typename Policy::write_lock_type guard(
            m_mutex);

        m_version.bump();

        return m_data.write();
    }

    /**
     * @brief Calls a function on the value under a write lock, cloning it first
     *        where it is shared; the version advances.
     *
     * @warning Allocates where it clones; std::bad_alloc propagates.
     *
     * @tparam Fn  the function's type.
     * @param[in,out] _fn  the function; called with the value, for writing.
     * @return what the function returns.
     */
    template<typename Fn>
    auto modify(
        Fn&& _fn
    ) ->decltype(_fn(std::declval<Type&>()))
    {
        typename Policy::write_lock_type guard(
            m_mutex);

        m_version.bump();

        return std::forward<Fn>(_fn)(
            m_data.write());
    }

    // 4.5    Snapshots and versions
    //--------------------------------------------------------------------------
    /**
     * @brief Takes a snapshot of the current state.
     *
     * @return the snapshot.
     *
     * The read lock is held only for the pointer copy: an atomic count bump.
     */
    DImmutableSnapshot<Type> snapshot() const
    {
        typename Policy::read_lock_type guard(
            m_mutex);

        return DImmutableSnapshot<Type>(
            m_data,
            m_version.load(std::memory_order_acquire));
    }

    /**
     * @brief The current version.
     *
     * @return the version stamp.
     */
    re_std::uint64_t version() const noexcept
    {
        return m_version.load(
            std::memory_order_acquire);
    }

    // 4.6    Replacing
    //--------------------------------------------------------------------------
    /**
     * @brief Replaces the whole value with a copy, under a write lock; the
     *        version advances.
     *
     * @warning Allocates; std::bad_alloc propagates.
     *
     * @param[in] _new_value  the value; copied.
     *
     * Snapshots taken before stay valid: they hold their own pointers.
     */
    void replace(
        const Type& _new_value
    )
    {
        typename Policy::write_lock_type guard(m_mutex);

        m_data = DCowPtr<Type>::make(_new_value);
        m_version.bump();

        return;
    }

    /**
     * @brief Replaces the whole value, moved in, under a write lock; the
     *        version advances.
     *
     * @warning Allocates; std::bad_alloc propagates.
     *
     * @param[in,out] _new_value  the value; moved from.
     *
     * Snapshots taken before stay valid: they hold their own pointers.
     */
    void replace(
        Type&& _new_value
    )
    {
        typename Policy::write_lock_type guard(m_mutex);

        m_data = DCowPtr<Type>::make(std::move(_new_value));
        m_version.bump();

        return;
    }

    // 4.7    Direct access
    //--------------------------------------------------------------------------
    /**
     * @brief The mutex the state locks with.
     *
     * @return the mutex.
     */
    mutex_type& mutex() const noexcept
    {
        return m_mutex;
    }

private:
    DCowPtr<Type>      m_data;
    DAtomicVersion     m_version;
    mutable mutex_type m_mutex;
};

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_SYNC_COW_HPP
