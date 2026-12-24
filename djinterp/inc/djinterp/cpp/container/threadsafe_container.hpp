/*******************************************************************************
* djinterp [container]                                  threadsafe_container.hpp
*
* The run-time building blocks of every threadsafe container.
*   Provides the runtime building blocks that all threadsafe_<container>
* implementations compose from. This sits between the raw locking primitives
* (threadsafe.hpp) and the concrete container types (DThreadsafeArray,
* threadsafe_tree, etc.):
*     threadsafe.hpp               - lock policies, guards, atomic utils,
*                                    hazard pointers, RCU, COW
*     threadsafe_container_traits  - compile-time detection (no runtime)
*     threadsafe_container.hpp     - this file: container-level runtime
*                                    abstractions
*     threadsafe_<type>.hpp        - concrete container implementations
*   Hazard pointers, epoch-based reclamation (RCU), and copy-on-write primitives
* all live in the threadsafe module proper (hazard_pointer.hpp, rcu.hpp,
* cow.hpp). This file does not redefine them; concrete containers that need
* lock-free reclamation pull in those modules directly from threadsafe.
*   The module provides four layers of container-level concurrency:
*     Layer 1: CRTP base (DThreadsafeContainerBase)
*       Holds the mutex, provides RAII-scoped lock acquisition. Every
*       threadsafe container inherits from this.
*     Layer 2: Locked accessors (DLockedRef / DConstLockedRef / DPublishRef)
*       RAII handles that hold a lock and expose the underlying container via
*       operator-> / operator*. The canonical access pattern:
*         auto ref = ts_container.write_access();
*         ref->push_back(42);
*         // lock released when ref goes out of scope
*     Layer 3: Atomic container state (DAtomicState)
*       Bundled atomic size + version counter for lock-free metadata. Enables
*       optimistic reads: snapshot the version, do the read, check the version
*       hasn't changed.
*     Layer 4: CAS retry infrastructure (DExponentialBackoff, cas_loop)
*       Exponential backoff and CAS-loop templates for building lock-free and
*       wait-free container operations.
*   Additionally: DSnapshotView for safe iteration, DBatchGuard for
* multi-operation transactions, and DLockedRange for lock-held iteration.
*   The optimistic read is a seqlock (section 4): a reader copies a fixed-extent
* array of trivially copyable elements without the lock and calls its function
* on the copy; writers store through atomics inside the counter's odd window, a
* whole-container write by publishing a copy (DPublishRef). It needs
* std::atomic_ref (C++20); other containers, and all of them before C++20, read
* under the lock. DLockedBatch is a write handle that also counts its
* operations.
*   Portability. The header compiles from C++17 (the floor, for now).
*
* HOW TO USE
* ----------
*   Include it and derive a container from DThreadsafeContainerBase, hand out
* DLockedRef / DConstLockedRef / DPublishRef for access, keep size and version
* in DAtomicState, and use DSnapshotView, DBatchGuard, DLockedRange, the seqlock
* functions and cas_loop as needed.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_CONTAINER_SEQLOCK_MAX_BYTES caps the containers the seqlock reads
* without the lock. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/threadsafe_container.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.03.29
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE CRTP BASE
    -------------
2.  LOCKED ACCESSORS
    ----------------
3.  ATOMIC CONTAINER STATE
    ----------------------
4.  OPTIMISTIC READ PROTOCOL (THE SEQLOCK)
    --------------------------------------
5.  CAS RETRY INFRASTRUCTURE
    ------------------------
6.  SNAPSHOT VIEW
    -------------
7.  BATCH GUARD
    -----------
8.  LOCKED RANGE (SAFE ITERATOR WRAPPER)
    ------------------------------------
*/

#ifndef DJINTERP_CONTAINER_THREADSAFE_CONTAINER_HPP
#define DJINTERP_CONTAINER_THREADSAFE_CONTAINER_HPP 1

// fLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <atomic>       // std::atomic_ref, std::atomic_thread_fence
#include <cstddef>      // std::size_t
#include <iterator>     // std::begin, std::end
#include <type_traits>  // std::integral_constant, std::void_t
#include <utility>      // std::forward, std::move, std::declval
#include <vector>       // std::vector
// djinterp
#include "../djinterp.hpp"                           // framework root
#include "../sync/threadsafe.hpp"                    // lock policies
#include "../sync/concurrency_strategy_tags.hpp"     // strategy tags
#include "./traits/threadsafe_container_traits.hpp"  // is_locked_container
#include "./traits/container_traits.hpp"             // container traits
// re_std
#include "../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP


//==============================================================================
// 1.  THE CRTP BASE
//==============================================================================
// every threadsafe container inherits from this.  It holds
// the mutable mutex (so const methods can still lock) and
// provides RAII-scoped lock acquisition via the policy's
// guard types.
//
// The mutex is declared mutable: a const container must
// still be able to acquire a read lock for safe access.
//
// On DNullLockPolicy, every lock method inlines to nothing.

template<typename Derived,
         typename Policy = DDefaultLockPolicy>
class DThreadsafeContainerBase
{
public:
    using lock_policy_type = Policy;
    using mutex_type       = typename Policy::mutex_type;
    using read_guard       = typename Policy::read_lock_type;
    using write_guard      = typename Policy::write_lock_type;

    // concurrency_strategy_tag
    //   alias: declares all types deriving from this base as lock-based
    // strategy. Read by concurrency_strategy_traits.hpp tag-alias fast path.
    // Derived containers using a mixed strategy (e.g. locked metadata over a
    // cow payload) should override this with `DHybridStrategyTag` in their
    // own class body.
    using concurrency_strategy_tag = DLockedStrategyTag;

    // lock acquisition

    // read_lock
    //   acquires a shared (reader) lock if the policy supports it, exclusive
    // otherwise. Returns an RAII guard.
    read_guard read_lock() const
    {
        return read_guard(m_mutex);
    }

    // write_lock
    //   acquires an exclusive (writer) lock.
    write_guard write_lock() const
    {
        return write_guard(m_mutex);
    }

    /**
     * @brief Tries the exclusive (writer) lock without blocking.
     *
     * @return a guard that holds the lock if it was free, and says whether
     * it does; it holds nothing if another holder had the lock.
     */
    DScopedTryLock<Policy> try_write_lock() const
    {
        return DScopedTryLock<Policy>(m_mutex);
    }

    // mutex access

    // mutex
    //   direct access to the underlying mutex for interop with external
    // synchronization (e.g. condition variables).
    mutex_type& mutex() const noexcept
    {
        return m_mutex;
    }

    // policy queries (constexpr)

    static constexpr
    DThreadSafetyLevel::value safety_level() noexcept
    {
        return Policy::level;
    }

    static constexpr
    bool is_threadsafe() noexcept
    {
        return Policy::is_threadsafe;
    }

    static constexpr
    bool supports_shared() noexcept
    {
        return Policy::is_shared;
    }

    static constexpr
    bool supports_timed() noexcept
    {
        return Policy::is_timed;
    }

    // monograph concurrency signature (lock realisation)
    //
    //   The lock strategy witnesses linearizability by MUTUAL EXCLUSION:
    // every operation acquires one shared lock for its whole extent, so its
    // operations execute as a totally ordered sequence of disjoint critical
    // sections. The linearization point may be placed anywhere inside each
    // critical section, and the realised execution simply IS sequential on the
    // lock. This fixes the container's coordinates on the monograph's access
    // axis; the queries below report them (see concurrency_strategy_traits.hpp
    // for the enum-typed forms).

    // is_blocking
    //   progress grade: a real lock is BLOCKING - an agent waits while another
    // holds the lock. The null policy degenerates to the sequential,
    // single-agent case (no blocking, no concurrency).
    static constexpr
    bool is_blocking() noexcept
    {
        return Policy::is_threadsafe;
    }

    // permits_concurrent_readers
    //   arity: the interface is MWMR, but execution is serial - at most one
    // agent acts at a time, readers included - UNLESS a reader-writer (shared)
    // policy grants concurrent readers (the SWMR/region case).
    static constexpr
    bool permits_concurrent_readers() noexcept
    {
        return Policy::is_shared;
    }

    // offers_snapshot_iteration
    //   iteration overlap-semantics: SNAPSHOT. A traversal that holds the lock
    // for its extent sees one frozen value (see DLockedRange);
    // DSnapshotView copies under the lock to give the same guarantee without
    // holding the lock during iteration. Either way a reader excludes writers
    // from the value it observes.
    static constexpr
    bool offers_snapshot_iteration() noexcept
    {
        return true;
    }

    // has_individual_reclamation
    //   reclamation duty: INDIVIDUAL. No agent touches a cell outside the
    // lock, so freeing on erase (under the lock) is sound - the concurrent
    // soundness condition (no agent can still reach the cell) holds trivially,
    // and no deferred safe-reclamation discipline is needed.
    static constexpr
    bool has_individual_reclamation() noexcept
    {
        return true;
    }

protected:
    DThreadsafeContainerBase() = default;

    ~DThreadsafeContainerBase() = default;

    // non-copyable: mutex cannot be copied
    DThreadsafeContainerBase(
        const DThreadsafeContainerBase&
    ) = delete;

    DThreadsafeContainerBase& operator=(
        const DThreadsafeContainerBase&
    ) = delete;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // movable where the policy's mutex is: under DNullLockPolicy (no_op_mutex
    // moves).  std::mutex and the shared mutexes don't move, so under a real
    // policy these are deleted and the container doesn't move.
    DThreadsafeContainerBase(
        DThreadsafeContainerBase&&
    ) = default;

    DThreadsafeContainerBase& operator=(
        DThreadsafeContainerBase&&
    ) = default;
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

private:
    mutable mutex_type m_mutex;
};


//==============================================================================
// 2.  LOCKED ACCESSORS
//==============================================================================
// RAII handles that hold a lock and expose the underlying
// container via operator->/operator*.
//
// Usage:
//   threadsafe_vector<int> ts_vec;
//   {
//       auto ref = make_locked_ref(ts_vec);
//       ref->push_back(42);
//       ref->push_back(99);
//   } // lock released
//
//   {
//       auto cref = make_const_locked_ref(ts_vec);
//       int first = (*cref)[0];
//   } // read lock released

// forward declarations
struct DAtomicState;

NS_INTERNAL

    // DWriteCount
    //   class: the part of a write handle that counts its write.  Released,
    // it records one completed write on its DAtomicState (none when it has
    // none), before the handle's lock goes; a move leaves the source with
    // none, so a write counts once.
    class DWriteCount
    {
    public:
        DWriteCount() noexcept
            : m_state(nullptr)
        {}

        explicit
        DWriteCount(
            DAtomicState* _state
        ) noexcept
            : m_state(_state)
        {}

        DWriteCount(
            DWriteCount&& _other
        ) noexcept
            : m_state(_other.m_state)
        {
            _other.m_state = nullptr;
        }

        DWriteCount(
            const DWriteCount&
        ) = delete;

        DWriteCount& operator=(
            const DWriteCount&
        ) = delete;

        ~DWriteCount();

    private:
        DAtomicState* m_state;
    };

NS_END  // internal

// DConstLockedRef
//   class: holds a read lock and provides const access to the container.
template<typename Container,
         typename Policy>
class DConstLockedRef
{
public:
    using lock_type = typename Policy::read_lock_type;

    explicit
    DConstLockedRef(
        const Container&             _c,
        typename Policy::mutex_type& _mutex
    )
        : m_ref(_c),
          m_lock(_mutex)
    {}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    DConstLockedRef(
        DConstLockedRef&&
    ) = default;
#endif

    DConstLockedRef(
        const DConstLockedRef&
    ) = delete;

    DConstLockedRef& operator=(
        const DConstLockedRef&
    ) = delete;

    const Container* operator->() const noexcept
    {
        return &m_ref;
    }

    const Container& operator*() const noexcept
    {
        return m_ref;
    }

    const Container& get() const noexcept
    {
        return m_ref;
    }

private:
    const Container& m_ref;
    lock_type         m_lock;
};

// DLockedRef
//   class: holds a write lock and provides mutable access to the container.
// Built with the container's DAtomicState, it counts one write when it is
// released, so the container's version moves (DThreadsafeArray's
// write_access() and batch() build it so, where the array keeps no seqlock).
template<typename Container,
         typename Policy>
class DLockedRef
{
public:
    using container_type = Container;
    using mutex_type     = typename Policy::mutex_type;
    using lock_type      = typename Policy::write_lock_type;

    // DLockedRef
    //   constructor: locks _mutex for _c; releasing the handle counts nothing.
    explicit
    DLockedRef(
        Container&                   _c,
        typename Policy::mutex_type& _mutex
    )
        : m_ref(_c),
          m_lock(_mutex),
          m_count()
    {}

    /**
     * @brief Locks _mutex for _c, and counts one write on _state when the
     * handle is released.
     *
     * @param[in,out] _c     the container the handle writes.
     * @param[in,out] _mutex _c's mutex, held until the handle is released.
     * @param[in,out] _state _c's state; its counter moves by one write at
     *                       release, while the lock is still held.
     */
    DLockedRef(
        Container&                   _c,
        typename Policy::mutex_type& _mutex,
        DAtomicState&                _state
    )
        : m_ref(_c),
          m_lock(_mutex),
          m_count(&_state)
    {}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    DLockedRef(
        DLockedRef&&
    ) = default;
#endif

    DLockedRef(
        const DLockedRef&
    ) = delete;

    DLockedRef& operator=(
        const DLockedRef&
    ) = delete;

    Container* operator->() noexcept
    {
        return &m_ref;
    }

    Container& operator*() noexcept
    {
        return m_ref;
    }

    Container& get() noexcept
    {
        return m_ref;
    }

    // const access is also available through a write lock (it's a superset of
    // read)
    const Container* operator->() const noexcept
    {
        return &m_ref;
    }

    const Container& operator*() const noexcept
    {
        return m_ref;
    }

private:
    Container&            m_ref;
    lock_type             m_lock;
    internal::DWriteCount m_count;  // released first, under the lock
};

// --- locked_apply ---
// acquires a lock, invokes a callable on the container, and returns the
// result. The lock is held for exactly the duration of the callable.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// locked_apply (write)
//   acquires a write lock and invokes _fn with a mutable reference to the
// container.
template<typename Container,
         typename Policy,
         typename Fn>
auto
locked_apply(
    Container&                   _c,
    typename Policy::mutex_type& _mutex,
    Fn&&                         _fn
) -> decltype(_fn(_c))
{
    typename Policy::write_lock_type guard(_mutex);

    return std::forward<Fn>(_fn)(_c);
}

// locked_apply (read)
//   acquires a read lock and invokes _fn with a const reference.
template<typename Container,
         typename Policy,
         typename Fn>
auto
locked_apply_read(
    const Container&             _c,
    typename Policy::mutex_type& _mutex,
    Fn&&                         _fn
) -> decltype(_fn(_c))
{
    typename Policy::read_lock_type guard(_mutex);

    return std::forward<Fn>(_fn)(_c);
}

#endif  // C++11


//==============================================================================
// 3.  ATOMIC CONTAINER STATE
//==============================================================================
// bundled atomic metadata for containers that need lock-
// free size tracking, version stamping, or generation
// counting.
//
// Used by:
//   - Optimistic reads (version check)
//   - ABA prevention (generation counter)
//   - Lock-free size queries (DAtomicSize)
//
// On C++98/03 this section is unavailable (requires
// <atomic>).

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DAtomicState
//   struct: aggregated atomic container metadata. All fields are independently
// atomic - no mutex needed for reading individual fields.
struct DAtomicState
{
    DAtomicSize    m_size;
    DAtomicVersion m_version;

    DAtomicState() noexcept
        : m_size(0),
          m_version(0)
    {}

    // size operations

    std::size_t load_size(
        std::memory_order _order = std::memory_order_acquire
    ) const noexcept
    {
        return m_size.load(_order);
    }

    void store_size(
        std::size_t       _n,
        std::memory_order _order = std::memory_order_release
    ) noexcept
    {
        m_size.store(_n,
                     _order);

        return;
    }

    std::size_t fetch_add_size(
        std::size_t       _n,
        std::memory_order _order = std::memory_order_acq_rel
    ) noexcept
    {
        return m_size.fetch_add(_n,
                                _order);
    }

    std::size_t fetch_sub_size(
        std::size_t       _n,
        std::memory_order _order = std::memory_order_acq_rel
    ) noexcept
    {
        return m_size.fetch_sub(_n,
                                _order);
    }

    // version operations

    re_std::uint64_t load_version(
        std::memory_order _order = std::memory_order_acquire
    ) const noexcept
    {
        return m_version.load(_order);
    }

    re_std::uint64_t increment_version(
        std::memory_order _order = std::memory_order_acq_rel
    ) noexcept
    {
        return m_version.fetch_add(1,
                                   _order);
    }

    // seqlock operations
    //   A write moves the counter from even to odd and back to the next
    // even, so it advances by two, and is odd while the write is under way
    // (Boehm, "Can seqlocks get along with programming language memory
    // models?", 2012).  Every writer holds the container's write lock, so
    // only one moves it at a time.

    /**
     * @brief Opens a write: the counter goes odd, and a reader whose copy
     * overlaps the write fails read_validate.
     *
     * @pre The caller holds the container's write lock.
     * @post The counter is odd until end_write.
     * @return the counter's even value before the write, for end_write.
     */
    re_std::uint64_t begin_write() noexcept
    {
        const re_std::uint64_t seq = m_version.load(std::memory_order_relaxed);

        m_version.store(seq + 1,
                        std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_release);

        return seq;
    }

    /**
     * @brief Closes the write begin_write opened: the counter goes to the
     * next even value, releasing the write's stores.
     *
     * @param[in] _seq what begin_write returned.
     * @pre The caller holds the container's write lock, as at begin_write.
     */
    void end_write(
        re_std::uint64_t _seq
    ) noexcept
    {
        m_version.store(_seq + 2,
                        std::memory_order_release);

        return;
    }

    // read_begin
    //   method: the counter, for a reader to start a copy from; odd means a
    // write is under way and the copy will fail read_validate.
    re_std::uint64_t read_begin() const noexcept
    {
        return m_version.load(std::memory_order_acquire);
    }

    // read_validate
    //   method: true when no write began since read_begin returned _seq (an
    // even value): the copy made in between is whole.
    bool read_validate(
        re_std::uint64_t _seq
    ) const noexcept
    {
        std::atomic_thread_fence(std::memory_order_acquire);

        return ( ((_seq & 1u) == 0u) &&
                 (m_version.load(std::memory_order_relaxed) == _seq) );
    }

    // writes
    //   method: the number of writes completed under begin_write and
    // end_write; a write under way doesn't count yet.
    re_std::uint64_t writes() const noexcept
    {
        return (m_version.load(std::memory_order_acquire) / 2u);
    }

    // snapshot
    //   captures both size and version atomically relative to each other (but
    // NOT jointly atomic - the two loads are sequentially consistent).
    struct snapshot
    {
        std::size_t      m_size;
        re_std::uint64_t m_version;
    };

    snapshot take_snapshot() const noexcept
    {
        return {
            m_size.load(std::memory_order_seq_cst),
            m_version.load(std::memory_order_seq_cst)
        };
    }

    // validate_snapshot
    //   returns true if the version has not changed since the snapshot was
    // taken.
    bool validate_snapshot(
        const snapshot& _snap
    ) const noexcept
    {
        return (m_version.load(
            std::memory_order_acquire) ==
                _snap.m_version);
    }
};

// ~DWriteCount
//   destructor: counts the handle's write, if it has a state to count on.
inline
internal::DWriteCount::~DWriteCount()
{
    // a handle that still counts a write
    if (m_state != nullptr)
    {
        m_state->end_write(m_state->begin_write());
    }
}

#endif  // C++11


//==============================================================================
// 4.  OPTIMISTIC READ PROTOCOL (THE SEQLOCK)
//==============================================================================
//   A reader copies the container without the lock between two reads of the
// state's counter, and keeps the copy when no write overlapped it; then it
// calls its function on the copy, never on the live container.  Writers hold
// the write lock and store every element with a relaxed atomic store inside
// the counter's odd window (DAtomicState::begin_write, end_write); readers
// load each element with a relaxed atomic load.  Plain loads and stores would
// race, whatever the counter said: a reader that let its function read the
// live container returned torn arrays under a writer, and ThreadSanitizer
// reported the race.
//
//   Atomic loads and stores of a plain object go through std::atomic_ref,
// so the protocol is C++20's.  It covers containers that keep a fixed number
// of trivially copyable elements contiguously (is_seqlock_container); every
// other container, and every container below C++20, reads under the lock.
//
//   This is the SEQLOCK realisation of the monograph's axis: a SNAPSHOT of a
// read-mostly container, write-contention-free for readers, at the cost of
// reader retries while a writer is in progress; the retry budget is bounded
// and falls back to a real read lock.

// is_seqlock_element
//   trait: true when Type can be copied with relaxed atomic loads and stores
// through std::atomic_ref: trivially copyable, and aligned as atomic_ref
// requires.  False below C++20.
template<typename Type,
         typename = void>
struct is_seqlock_element : std::false_type
{};

#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF

// is_seqlock_element<Type> (C++20)
//   trait: the case where std::atomic_ref is available.
template<typename Type>
struct is_seqlock_element<Type,
                          typename std::enable_if<
                              std::is_trivially_copyable<Type>::value
                          >::type> : std::integral_constant<
    bool,
    (alignof(Type) >= std::atomic_ref<Type>::required_alignment)>
{};

#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

// is_seqlock_container
//   trait: true when Container keeps `Container::extent` elements of a
// seqlock element type contiguously at data(), writable through a
// non-const data(), and default-constructs: the containers the seqlock
// copies element by element (DArray's mutable cells).  False otherwise.
template<typename Container,
         typename = void>
struct is_seqlock_container : std::false_type
{};

// is_seqlock_container<Container> (the shape matches)
//   trait: the case where Container has value_type, a static extent and a
// writable data(); the element type decides.
template<typename Container>
struct is_seqlock_container<Container, std::void_t<
    typename Container::value_type,
    decltype(Container::extent),
    typename std::enable_if<
        std::is_same<decltype(std::declval<Container&>().data()),
                     typename Container::value_type*>::value
    >::type
>> : std::integral_constant<bool,
         ( (is_seqlock_element<typename Container::value_type>::value)  &&
           (std::is_default_constructible<Container>::value)            &&
           (Container::extent > 0) )>
{};

#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF

/**
 * @brief Copies _src's elements into _dst with relaxed atomic loads, for a
 * seqlock reader.
 *
 * @param[in]  _src the live container; writers may be storing into it.
 * @param[out] _dst the copy.
 * @pre is_seqlock_container<Container>.  Every writer of _src stores with
 * seqlock_store or seqlock_store_one, inside begin_write and end_write.
 * @post _dst holds what each element held at some moment of the copy; only
 * DAtomicState::read_validate says the moments were one.
 */
template<typename Container>
void
seqlock_load(
    const Container& _src,
    Container&       _dst
) noexcept
{
    using value_type = typename Container::value_type;

    value_type* const out = _dst.data();
    const value_type* in  = _src.data();

    // each element by one relaxed atomic load
    for (std::size_t i = 0; i < Container::extent; ++i)
    {
        out[i] = std::atomic_ref<value_type>(
            const_cast<value_type&>(in[i])).load(std::memory_order_relaxed);
    }

    return;
}

/**
 * @brief Stores _src's elements into _dst with relaxed atomic stores, for a
 * seqlock writer.
 *
 * @param[out] _dst the live container.
 * @param[in]  _src the values to publish.
 * @pre is_seqlock_container<Container>; the caller holds _dst's write lock,
 * between DAtomicState::begin_write and end_write.
 */
template<typename Container>
void
seqlock_store(
    Container&       _dst,
    const Container& _src
) noexcept
{
    using value_type = typename Container::value_type;

    value_type* const out = _dst.data();
    const value_type* in  = _src.data();

    // each element by one relaxed atomic store
    for (std::size_t i = 0; i < Container::extent; ++i)
    {
        std::atomic_ref<value_type>(out[i]).store(in[i],
                                                 std::memory_order_relaxed);
    }

    return;
}

/**
 * @brief Stores _value into _dst's element _i with a relaxed atomic store,
 * for a seqlock writer.
 *
 * @param[out] _dst   the live container.
 * @param[in]  _i     the element, below Container::extent.
 * @param[in]  _value the value.
 * @pre As seqlock_store.
 */
template<typename Container>
void
seqlock_store_one(
    Container&                                _dst,
    std::size_t                               _i,
    const typename Container::value_type&     _value
) noexcept
{
    using value_type = typename Container::value_type;

    std::atomic_ref<value_type>(_dst.data()[_i]).store(
        _value,
        std::memory_order_relaxed);

    return;
}

/**
 * @brief Copies _src into _out without the lock, retrying while writes
 * overlap the copy.
 *
 * @param[in]  _state       _src's state, whose counter the writers move.
 * @param[in]  _src         the live container.
 * @param[out] _out         the copy.
 * @param[in]  _max_retries how many copies to try.
 * @pre As seqlock_load.
 * @return `true` when a copy validated, and _out is _src as it was between
 * two writes; `false` when every try overlapped a write, and _out is
 * unspecified.
 */
template<typename Container>
bool
seqlock_read(
    const DAtomicState& _state,
    const Container&    _src,
    Container&          _out,
    unsigned            _max_retries
) noexcept
{
    // a try per retry; a write under way spoils it
    for (unsigned attempt = 0; attempt < _max_retries; ++attempt)
    {
        const re_std::uint64_t seq = _state.read_begin();

        // odd: a write is under way, so no copy now
        if ((seq & 1u) != 0u)
        {
            continue;
        }

        seqlock_load(_src,
                     _out);

        // no write began since: the copy is whole
        if (_state.read_validate(seq))
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Publishes _src into _live as one write under the seqlock.
 *
 * @param[in,out] _state _live's state; its counter moves by one write.
 * @param[out]    _live  the live container.
 * @param[in]     _src   the values to publish.
 * @pre is_seqlock_container<Container>; the caller holds _live's write lock.
 * @post _live holds _src's values; a reader overlapping the store retries.
 */
template<typename Container>
void
seqlock_publish(
    DAtomicState&    _state,
    Container&       _live,
    const Container& _src
) noexcept
{
    const re_std::uint64_t seq = _state.begin_write();

    seqlock_store(_live,
                  _src);
    _state.end_write(seq);

    return;
}

#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

/**
 * @brief Calls _fn on a copy of _c made without the lock where the seqlock
 * covers Container (is_seqlock_container, C++20), retrying up to
 * _max_retries times before taking the read lock; on _c itself under the
 * read lock otherwise.
 *
 * @param[in] _state       _c's state.
 * @param[in] _c           the container.
 * @param[in] _mutex       _c's mutex, for the read lock.
 * @param[in] _fn          a callable taking const Container&; its result is
 *                         returned.
 * @param[in] _max_retries the lock-free tries before the read lock.
 * @pre Where the seqlock covers Container, every writer of _c publishes
 * with seqlock_publish or seqlock_store_one under its write lock.  _fn's
 * result must not refer into its argument, which may be a local copy.
 * @return what _fn returned.
 */
template<typename Container,
         typename Policy,
         typename Fn>
auto
optimistic_read(
    const DAtomicState&          _state,
    const Container&             _c,
    typename Policy::mutex_type& _mutex,
    Fn&&                         _fn,
    unsigned                     _max_retries = 3
) -> decltype(_fn(_c))
{
#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
    // lock-free where the seqlock covers the container
    if constexpr (is_seqlock_container<Container>::value)
    {
        Container copy{};

        // a whole copy within the tries
        if (seqlock_read(_state,
                         _c,
                         copy,
                         _max_retries))
        {
            return std::forward<Fn>(_fn)(
                static_cast<const Container&>(copy));
        }
    }
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

    (void)_state;
    (void)_max_retries;

    typename Policy::read_lock_type guard(_mutex);

    return std::forward<Fn>(_fn)(_c);
}

// DPublishRef
//   class: the seqlock's write handle.  It holds the write lock and a copy
// of the container, and gives access to the copy; released, it publishes the
// copy into the container as one write (seqlock_publish).  Readers keep
// reading the container, lock-free, until then.  C++20, for
// is_seqlock_container types.
#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF

template<typename Container,
         typename Policy>
class DPublishRef
{
    static_assert(is_seqlock_container<Container>::value,
                  "DPublishRef: the seqlock doesn't cover this container; "
                  "use DLockedRef.");

public:
    using container_type = Container;
    using mutex_type     = typename Policy::mutex_type;
    using lock_type      = typename Policy::write_lock_type;

    /**
     * @brief Locks _mutex and copies _c, for writes that publish when the
     * handle is released.
     *
     * @param[in,out] _c     the container; it changes only at release.
     * @param[in,out] _mutex _c's mutex, held until the handle is released.
     * @param[in,out] _state _c's state; the publish moves its counter by one
     *                       write.
     */
    DPublishRef(
        Container&                   _c,
        typename Policy::mutex_type& _mutex,
        DAtomicState&                _state
    )
        : m_lock(_mutex),
          m_live(&_c),
          m_state(&_state),
          m_copy(_c)
    {}

    /**
     * @brief Takes over _other's lock and copy; _other publishes nothing.
     *
     * @param[in,out] _other the handle to take over.
     */
    DPublishRef(
        DPublishRef&& _other
    ) noexcept
        : m_lock(std::move(_other.m_lock)),
          m_live(_other.m_live),
          m_state(_other.m_state),
          m_copy(_other.m_copy)
    {
        _other.m_state = nullptr;
    }

    DPublishRef(
        const DPublishRef&
    ) = delete;

    DPublishRef& operator=(
        const DPublishRef&
    ) = delete;

    // ~DPublishRef
    //   destructor: publishes the copy, then releases the lock.
    ~DPublishRef()
    {
        // a handle that still publishes
        if (m_state != nullptr)
        {
            seqlock_publish(*m_state,
                            *m_live,
                            m_copy);
        }
    }

    Container* operator->() noexcept
    {
        return &m_copy;
    }

    Container& operator*() noexcept
    {
        return m_copy;
    }

    Container& get() noexcept
    {
        return m_copy;
    }

    const Container* operator->() const noexcept
    {
        return &m_copy;
    }

    const Container& operator*() const noexcept
    {
        return m_copy;
    }

private:
    lock_type     m_lock;
    Container*    m_live;
    DAtomicState* m_state;
    Container     m_copy;
};

#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF


//==============================================================================
// 5.  CAS RETRY INFRASTRUCTURE
//==============================================================================
// templates for building LOCK-FREE container operations
// that use compare-and-exchange loops.  This is the
// atomic / lock-free realisation of the monograph's
// concurrency axis: the linearization point is the instant
// of the successful atomic, and a failed attempt means
// SOME competitor succeeded, so the system never stalls
// (lock-free progress; wait-free for suitable
// constructions).  Readers traversing unlocked are
// weakly-consistent, and - because references may be held
// outside any lock - a lock-free structure over separately
// allocated nodes owes a safe-reclamation discipline
// (hazard pointers or RCU, from the sync module).

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DExponentialBackoff
//   class: backs off exponentially between CAS retries. Starts at
// _initial_spins, doubles up to _max_spins, then yields. Zero allocation, zero
// overhead when not spinning.
class DExponentialBackoff
{
public:
    explicit
    DExponentialBackoff(
        unsigned _initial_spins = 4,
        unsigned _max_spins = 1024
    ) noexcept
        : m_current(_initial_spins),
          m_max(_max_spins)
    {}

    void operator()() noexcept
    {
        if (m_current <= m_max)
        {
            for (unsigned i = 0;
                 i < m_current; ++i)
            {
                m_spin_pause();
            }

            m_current *= 2;
        }
        else
        {
            d_thread_yield();
        }
    }

    void reset() noexcept
    {
        m_current = m_max / 256;

        if (m_current == 0)
        {
            m_current = 1;
        }

        return;
    }

private:
    // m_spin_pause
    //   platform-specific pause hint for spin loops.
    static
    void m_spin_pause() noexcept
    {
    #if defined(__x86_64__)  || \
        defined(_M_X64)      || \
        defined(__i386__)    || \
        defined(_M_IX86)
        #if defined(_MSC_VER)
            _mm_pause();
        #else
            __builtin_ia32_pause();
        #endif
    #elif defined(__aarch64__) || defined(_M_ARM64)
        #if defined(_MSC_VER)
            __yield();
        #else
            __asm__ volatile("yield");
        #endif
    #else
        // no-op on other architectures
    #endif
        return;
    }

    unsigned m_current;
    unsigned m_max;
};

/**
 * @brief Replaces _target's value with _update_fn(current) by
 * compare-and-exchange, retrying with exponential backoff while another
 * writer changes it first.
 *
 * @param[in,out] _target       the atomic to update.
 * @param[in]     _update_fn    a callable (Type current) -> Type desired;
 *                              called again on each retry.
 * @param[in]     _max_attempts the tries before giving up; 0 for no limit.
 * @return `true` if an exchange succeeded; `false` if _max_attempts tries
 * all failed, and _target is as the last competitor left it.
 */
template<typename Type,
         typename Fn>
bool
cas_loop(
    std::atomic<Type>& _target,
    Fn                 _update_fn,
    unsigned           _max_attempts = 0
)
{
    DExponentialBackoff backoff{};

    Type current = _target.load(std::memory_order_acquire);

    unsigned attempt = 0;

    while (true)
    {
        Type desired = _update_fn(current);

        if (_target.compare_exchange_weak(
                current, desired,
                std::memory_order_acq_rel,
                std::memory_order_acquire))
        {
            return true;
        }

        ++attempt;

        // out of attempts
        if ( (_max_attempts > 0) &&
             (attempt >= _max_attempts) )
        {
            return false;
        }

        backoff();
    }
}

#endif  // C++11


//==============================================================================
// 6.  SNAPSHOT VIEW
//==============================================================================
// takes a copy of the container's data under a read lock,
// then allows iteration over the copy without holding any
// lock.  Safe for containers where iteration must not
// block writers.
//
// This realises SNAPSHOT iteration semantics (monograph):
// the reader observes one frozen value for the whole
// traversal.  Unlike DLockedRange it holds the lock only
// for the duration of the copy, so writers are excluded
// only briefly rather than for the whole iteration - the
// value is frozen by COPY rather than by exclusion.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DSnapshotView
//   class: read-locked copy of a container's elements. The lock is held only
// during construction (copy). After construction, the snapshot is independent
// of the source container.
template<typename Container,
         typename Policy>
class DSnapshotView
{
public:
    using value_type =
        typename Container::value_type;
    using const_iterator =
        typename std::vector<value_type>
            ::const_iterator;

    /**
     * @brief Copies _c's elements under _c's read lock.
     *
     * @param[in]     _c     the container; it must be iterable.
     * @param[in,out] _mutex _c's mutex, held for the copy only.
     * @post The view holds its own copy, which allocates; _c may change
     * from then on without affecting it.
     */
    DSnapshotView(
        const Container&             _c,
        typename Policy::mutex_type& _mutex
    )
    {
        typename Policy::read_lock_type guard(
            _mutex);

        m_data.assign(
            std::begin(_c), std::end(_c));
    }

    const_iterator begin() const noexcept
    {
        return m_data.begin();
    }

    const_iterator end() const noexcept
    {
        return m_data.end();
    }

    std::size_t size() const noexcept
    {
        return m_data.size();
    }

    bool empty() const noexcept
    {
        return m_data.empty();
    }

    const value_type& operator[](
        std::size_t _i
    ) const
    {
        return m_data[_i];
    }

    const std::vector<value_type>& data() const noexcept
    {
        return m_data;
    }

private:
    std::vector<value_type> m_data;
};

#endif  // C++11


//==============================================================================
// 7.  BATCH GUARD
//==============================================================================
// holds a write lock for the duration of multiple
// operations, ensuring they appear atomic to other
// threads.  Works on all C++ versions.
//
// This is the mutual-exclusion route to a MULTI-POSITION
// transition (monograph): a compound of operations that
// commits as one linearizable step - the structural
// transition that no single compare-and-exchange expresses.
// Under the lock the whole batch shares one critical
// section, so its linearization point is a single instant
// between the guard's construction and destruction.
//
// Usage:
//   {
//       DBatchGuard<Policy> batch(container.mutex());
//       container.push_back_unsafe(1);
//       container.push_back_unsafe(2);
//       container.push_back_unsafe(3);
//   } // all three insertions are visible atomically

template<typename Policy>
class DBatchGuard
{
public:
    using lock_type =
        typename Policy::write_lock_type;

    explicit
    DBatchGuard(
        typename Policy::mutex_type& _mutex
    )
        : m_lock(_mutex),
          m_count(0)
    {}

    ~DBatchGuard() = default;

    DBatchGuard(
        const DBatchGuard&
    ) = delete;

    DBatchGuard& operator=(
        const DBatchGuard&
    ) = delete;

    // record
    //   increments the operation count for diagnostics.
    void record() noexcept
    {
        ++m_count;

        return;
    }

    // count
    //   number of operations performed in this batch.
    std::size_t count() const noexcept
    {
        return m_count;
    }

private:
    lock_type   m_lock;
    std::size_t m_count;
};

// DLockedBatch
//   class: a write handle that also counts the operations done through it:
// Ref (DLockedRef or DPublishRef) gives the container, under its lock, and
// record() and count() count as DBatchGuard's do.  DThreadsafeArray's
// batch() returns one; its writes reach readers when it is released, as one
// write.
template<typename Ref>
class DLockedBatch : public Ref
{
public:
    /**
     * @brief Builds the handle Ref over _c and starts the count at zero.
     *
     * @param[in,out] _c     the container.
     * @param[in,out] _mutex _c's mutex, held until the handle is released.
     * @param[in,out] _state _c's state; releasing the handle moves its
     *                       counter by one write.
     */
    DLockedBatch(
        typename Ref::container_type& _c,
        typename Ref::mutex_type&     _mutex,
        DAtomicState&                 _state
    )
        : Ref(_c,
              _mutex,
              _state),
          m_count(0)
    {}

    DLockedBatch(
        DLockedBatch&&
    ) = default;

    DLockedBatch(
        const DLockedBatch&
    ) = delete;

    DLockedBatch& operator=(
        const DLockedBatch&
    ) = delete;

    // record
    //   method: counts one operation.
    void record() noexcept
    {
        ++m_count;

        return;
    }

    // count
    //   method: the operations counted so far.
    std::size_t count() const noexcept
    {
        return m_count;
    }

private:
    std::size_t m_count;
};


//==============================================================================
// 8.  LOCKED RANGE (SAFE ITERATOR WRAPPER)
//==============================================================================
// wraps a container's iterator to hold a read lock for
// the lifetime of the iteration range.  The lock is
// released when the DLockedRange goes out of scope.
//
// This also realises SNAPSHOT iteration semantics
// (monograph), but by EXCLUSION rather than by copy: the
// traversal sees a frozen value because it holds the lock
// for its whole extent, which necessarily excludes all
// writers for that duration.
//
// WARNING: holding a read lock for the entire iteration
// can block writers.  For long iterations, prefer
// DSnapshotView instead (snapshot by copy - writers are
// excluded only during the copy).

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DLockedRange
//   class: holds a read lock and exposes begin()/end() from the underlying
// container.
template<typename Container,
         typename Policy>
class DLockedRange
{
public:
    using const_iterator = decltype(std::begin(
                               std::declval<const Container&>()));

    DLockedRange(
        const Container&             _c,
        typename Policy::mutex_type& _mutex
    )
        : m_ref(_c),
          m_lock(_mutex)
    {}

    DLockedRange(
        const DLockedRange&
    ) = delete;

    DLockedRange& operator=(
        const DLockedRange&
    ) = delete;

    const_iterator begin() const
    {
        return std::begin(m_ref);
    }

    const_iterator end() const
    {
        return std::end(m_ref);
    }

    std::size_t size() const
    {
        return m_ref.size();
    }

private:
    const Container&                       m_ref;
    typename Policy::read_lock_type m_lock;
};

#endif  // C++11

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_THREADSAFE_CONTAINER_HPP
