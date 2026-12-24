/*******************************************************************************
* djinterp [container]                                      threadsafe_array.hpp
*
* DThreadsafeArray: an array guarded by a lock policy.
*   Composes the canonical `DArray<Options...>` with a chosen lock policy. All
* structural axes (capacity model, contiguity, element traits, lifetime,
* iterability, ordering) are inherited verbatim from the wrapped array; this
* module adds only axis 8 (thread safety) on top.
*   `DThreadsafeArray<Options...>` follows the framework options-container
* contract: a single template parameter pack, normalized via
* `with_options_pack`, with axes resolved from the same option_list that drives
* the wrapped `DArray<>`. The lock policy is read from the pack's lock-policy
* option (`DContainerOptLockPolicy<P>`); when absent, from
* D_CFG_CONTAINER_DEFAULT_LOCK_POLICY (array_lock_policy.hpp).
*   Three access tiers:
*     Lock-free     - size_lockfree(), empty_lockfree(), version()
*                     through DAtomicState.  No synchronization cost.
*                     Every constructor records the extent there.
*     Single-op     - at(i), set(i,v), assign(...), apply(fn).  Each
*                     acquires and releases its own lock per call.
*     Handle-based  - read_access(), write_access() and batch() return
*                     handles that hold a lock while they live; a write
*                     handle's writes reach readers when it is released,
*                     as one write.  snapshot() copies under a read lock
*                     and then iterates without holding any lock.
*   optimistic(fn) reads without the lock where the seqlock covers the array
* (optimistic_is_lock_free): C++20, trivially copyable elements, at most
* D_CFG_CONTAINER_SEQLOCK_MAX_BYTES bytes, not immutable. There every write
* stores through atomics, and a whole-array write (apply(), assign(), a write
* handle) works on a copy that it publishes; readers copy the array and call fn
* on the copy. Other arrays read under the read lock.
*   Convenience aliases:
*     DMutexArray<Options...>     - DExclusiveLockPolicy
*     DSharedArray<Options...>    - DSharedLockPolicy (C++17)
*     DTimedArray<Options...>     - DTimedLockPolicy
*
* HOW TO USE
* ----------
*   Include it, name a DThreadsafeArray by its array options (or take
* DMutexArray, DSharedArray or DTimedArray), and use the lock-free, single-op or
* handle tiers: size_lockfree, at and set, read_access, write_access, batch and
* snapshot; optimistic(fn) reads without the lock where the seqlock covers the
* array.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_CONTAINER_DEFAULT_LOCK_POLICY (cfg_array.h) names the lock policy used
* when the options name none; with D_CFG_CONTAINER_REQUIRE_LOCK_POLICY at 1 an
* array that names none does not compile. D_CFG_CONTAINER_SEQLOCK_MAX_BYTES caps
* the arrays optimistic(fn) reads without the lock. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/array/threadsafe_array.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.26
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE THREADSAFE ARRAY
    --------------------
2.  CONVENIENCE ALIASES
    -------------------
3.  TRAIT SPECIALIZATIONS (AXIS PRESERVATION)
    -----------------------------------------
4.  STATIC VERIFICATION
    -------------------
*/

#ifndef DJINTERP_CONTAINER_ARRAY_THREADSAFE_ARRAY_HPP
#define DJINTERP_CONTAINER_ARRAY_THREADSAFE_ARRAY_HPP 1

// fLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::conditional, std::is_void, std::enable_if
#include <utility>      // std::forward, std::declval
// djinterp
#include "../../djinterp.hpp"                         // framework root
#include "../../sync/threadsafe.hpp"                  // the lock policies
#include "../container_options.hpp"                   // DContainerAxis
#include "../threadsafe_container.hpp"                // handles, seqlock
#include "../traits/concurrency_strategy_traits.hpp"  // strategy tags
#include "./array.hpp"                                // DArray
#include "./array_lock_policy.hpp"                    // the lock policy
#include "./array_options.hpp"                        // DArrayOptType
#include "./array_traits.hpp"                         // the array traits
// config
#include "../../../config/cpp/container/array/cfg_array.h"  // the bound
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP


//==============================================================================
// 1.  THE THREADSAFE ARRAY
//==============================================================================

NS_INTERNAL

    // ts_strip_lp_helper
    //   metafunction: filters `DOption<DContainerAxis::lock_policy, _>` entries
    // out of a
    // parameter pack and emits an `DArray<Filtered...>`. Used by
    // `DThreadsafeArray` to strip the lock-policy option that the convenience
    // aliases (DMutexArray, DTimedArray, DSharedArray) append to `Options...`
    // before forming the underlying array's type.
    //
    //   Why filter only the lock policy, not canonicalize every axis?
    //   - The user-facing test contract for
    //     `wrapper::underlying_type` is type-equality with
    //     `DArray<the user's exact options>`. Replacing the
    //     user's pack with a re-emitted four-option canonical
    //     form breaks that contract whenever the user
    //     passes fewer than four options (e.g.
    //     `DThreadsafeArray<DArrayOptType<int>,
    //                       DArrayOptExtent<8>>::
    //                       underlying_type` is expected to
    //     equal `DArray<DArrayOptType<int>,
    //                  DArrayOptExtent<8>>`).
    //   - At the same time, the lambda-parameter contract
    //     for `apply()` / `apply_read()` / `optimistic()` /
    //     `assign()` requires that `array_type` does NOT
    //     gain a lock_policy option just because a
    //     convenience alias appended one. Filtering only
    //     that key satisfies both contracts simultaneously.

    template<typename Option>
    struct ts_is_lock_policy_option : std::false_type
    {};

    template<typename Value>
    struct ts_is_lock_policy_option<
        DOption<DContainerAxis::lock_policy, Value>> : std::true_type
    {};

    // DTsKept
    //   type: the accumulator of the recursion below - a bare list of the
    // options kept so far, which only ts_strip_lp_impl unpacks.
    template<typename... Kept>
    struct DTsKept
    {};

    // forward declarations
    // accumulator-style recursion: `Accum` collects the non-lock-policy
    // options seen so far; `Rest...` is the unexamined tail of the original
    // pack.
    template<typename    Accum,
             typename... Rest>
    struct ts_strip_lp_impl;

    template<typename... A>
    struct ts_strip_lp_impl<DTsKept<A...>>
    {
        using type = DArray<A...>;
    };

    template<typename... A,
             typename    First,
             typename... Rest>
    struct ts_strip_lp_impl<DTsKept<A...>,
                            First, Rest...>
    {
        using type = typename std::conditional<
            ts_is_lock_policy_option<First>::value,
            ts_strip_lp_impl<DTsKept<A...>, Rest...>,
            ts_strip_lp_impl<DTsKept<A..., First>,
                             Rest...>
        >::type::type;
    };

    template<typename... Options>
    using ts_array_without_lp_t =
        typename ts_strip_lp_impl<DTsKept<>,
                                  Options...>::type;

NS_END  // internal

template<typename... Options>
class DThreadsafeArray : public DThreadsafeContainerBase<
                             DThreadsafeArray<Options...>,
                             internal::resolve_lock_policy_t<
                                 DOptionSet<Options...>>>
{
private:
    using options_type = DOptionSet<Options...>;

    // array_type is the user's pack verbatim with one exception: the
    // lock-policy option (when present, typically appended by
    // DMutexArray / DTimedArray / DSharedArray) is filtered out. See
    // `internal::ts_strip_lp_impl` above for the rationale.
    using array_type =
        internal::ts_array_without_lp_t<Options...>;

    using base_type = DThreadsafeContainerBase<
        DThreadsafeArray<Options...>,
        internal::resolve_lock_policy_t<options_type>>;

public:
    using lock_policy_type =
        internal::resolve_lock_policy_t<options_type>;

    // type aliases (forwarded from wrapped array)
    using value_type             = typename array_type::value_type;
    using size_type              = typename array_type::size_type;
    using difference_type        = typename array_type::difference_type;
    using reference              = typename array_type::reference;
    using const_reference        = typename array_type::const_reference;
    using pointer                = typename array_type::pointer;
    using const_pointer          = typename array_type::const_pointer;
    using iterator               = typename array_type::iterator;
    using const_iterator         = typename array_type::const_iterator;
    using reverse_iterator       = typename array_type::reverse_iterator;
    using const_reverse_iterator = typename array_type::const_reverse_iterator;

    // strategy tag and trait constants
    using underlying_type        = array_type;
    using mutex_type             = typename lock_policy_type::mutex_type;
    using read_lock_type         = typename lock_policy_type::read_lock_type;
    using write_lock_type        = typename lock_policy_type::write_lock_type;

    // strategy tag - read by concurrency_strategy_traits
    using concurrency_strategy_tag = DLockedStrategyTag;

    // optimistic_is_lock_free
    //   value: true when the seqlock covers this array (C++20, trivially
    // copyable elements, at most D_CFG_CONTAINER_SEQLOCK_MAX_BYTES, not
    // immutable): optimistic() copies the array without the lock, and every
    // write stores through atomics, a whole-array write by publishing a copy.
    // False: optimistic() reads under the read lock, as apply_read() does.
    D_STATIC_CONSTEXPR bool optimistic_is_lock_free =
        ( (is_seqlock_container<array_type>::value) &&
          (sizeof(array_type) <= D_CFG_CONTAINER_SEQLOCK_MAX_BYTES) );

    // read_handle_type, write_handle_type, batch_handle_type
    //   types: what read_access(), write_access() and batch() return.  Under
    // the seqlock a write handle works on a copy and publishes it when
    // released (DPublishRef); otherwise it refers to the array (DLockedRef).
    // Either way the array's version() moves once when it is released.
    using read_handle_type  = DConstLockedRef<array_type, lock_policy_type>;
#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
    using write_handle_type = typename std::conditional<
        optimistic_is_lock_free,
        DPublishRef<array_type, lock_policy_type>,
        DLockedRef<array_type, lock_policy_type>>::type;
#else
    using write_handle_type = DLockedRef<array_type, lock_policy_type>;
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF
    using batch_handle_type = DLockedBatch<write_handle_type>;

    // axis re-export (inherited verbatim from the wrapped array)
    D_STATIC_CONSTEXPR size_type         extent      = array_type::extent;
    D_STATIC_CONSTEXPR DArrayLifetime    lifetime    = array_type::lifetime;
    D_STATIC_CONSTEXPR DArrayIterability iterability = array_type::iterability;
    D_STATIC_CONSTEXPR bool              iterable    = array_type::iterable;

    // construction and assignment
    DThreadsafeArray()
        : m_data()
    {
        m_state.store_size(extent);
    }

    // value constructor: forwards to the wrapped array's constructors (the
    // element values, or an array_type).  Constrained on them, so it never
    // takes a DThreadsafeArray, which goes to the copy constructor.
    template<typename... Args,
             typename = typename std::enable_if<
                 ( (sizeof...(Args) >= 1)                        &&
                   !internal::array_is_self_arg<DThreadsafeArray,
                                                Args...>::value  &&
                   std::is_constructible<array_type, Args&&...>::value )
             >::type>
    explicit
    DThreadsafeArray(
        Args&&... _args
    )
        : m_data(std::forward<Args>(_args)...)
    {
        m_state.store_size(extent);
    }

    // copy: lock the source for the duration of the copy.  The lock is a
    // temporary of the delegating call, so it is held while m_data is
    // copy-constructed (which an immutable array needs; it can't be assigned).
    DThreadsafeArray(
        const DThreadsafeArray& _other
    )
        : DThreadsafeArray(copy_tag(),
                           _other,
                           read_lock_type(_other.base_type::mutex()))
    {}

    DThreadsafeArray& operator=(
        const DThreadsafeArray& _other
    )
    {
        if (this != &_other)
        {
            // lock both, lower-address first to prevent deadlock
            const DThreadsafeArray* first  = this;
            const DThreadsafeArray* second = &_other;

            if (second < first)
            {
                first  = &_other;
                second = this;
            }

            write_lock_type g1(first->base_type::mutex());
            write_lock_type g2(second->base_type::mutex());

            m_write_whole(_other.m_data);
        }

        return *this;
    }

    // move: not synchronizable in a portable way.  Disabled.
    DThreadsafeArray(
        DThreadsafeArray&&
    ) = delete;

    DThreadsafeArray& operator=(
        DThreadsafeArray&&
    ) = delete;

    ~DThreadsafeArray() = default;

    // lock-free queries
    //   `size_lockfree` / `empty_lockfree` read the
    // DAtomicState's size counter without taking the
    // mutex.  Every constructor stores the extent there,
    // and `assign()` stores it again, so they agree with
    // the locked `size` / `empty` below from construction
    // on.
    size_type size_lockfree() const noexcept
    {
        return m_state.load_size();
    }

    // version
    //   accessor: the number of writes completed on the array: each set(),
    // assign(), apply(), copy assignment and released write or batch handle
    // is one.  Lock-free.
    re_std::uint64_t version() const noexcept
    {
        return m_state.writes();
    }

    bool empty_lockfree() const noexcept
    {
        return ( m_state.load_size() == 0 );
    }

    // size
    //   accessor: returns the underlying array's size (= static `extent` for
    // fixed-extent instantiations). Takes a read lock, mirroring
    // DCowArray::size() and the rest of the framework's "locked" accessors.
    size_type size() const
    {
        read_lock_type guard(base_type::mutex());

        return m_data.size();
    }

    // empty
    //   accessor: true iff `size() == 0`. Locked, for the same reason as
    // `size()`.
    bool empty() const
    {
        read_lock_type guard(base_type::mutex());

        return ( m_data.size() == 0 );
    }

    // handle-based access
    // read_access
    //   method: a handle holding the read lock, giving the array const.
    read_handle_type read_access() const
    {
        return read_handle_type(m_data,
                                base_type::mutex());
    }

    /**
     * @brief A handle holding the write lock, giving the array to write.
     *
     * @post Readers see the handle's writes when it is released, as one
     * write, and version() moves by one.  Under the seqlock
     * (optimistic_is_lock_free) the handle gives a copy, published at
     * release; a pointer or reference taken through it is to the copy, and
     * dies with the handle.
     * @return the handle; the lock is held until it is released.
     */
    write_handle_type write_access()
    {
        return write_handle_type(m_data,
                                 base_type::mutex(),
                                 m_state);
    }

    /**
     * @brief As write_access(), with record() and count() to count the
     * operations of the batch.
     *
     * @post As write_access(): the batch reaches readers as one write.
     * @return the handle; the lock is held until it is released.
     */
    batch_handle_type batch()
    {
        return batch_handle_type(m_data,
                                 base_type::mutex(),
                                 m_state);
    }

    // element access (locked)
    value_type at(
        size_type _i
    ) const
    {
        read_lock_type guard(base_type::mutex());

        return m_data[_i];
    }

    void set(
        size_type         _i,
        const value_type& _v
    )
    {
        write_lock_type guard(base_type::mutex());

#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
        // under the seqlock: one atomic store in the odd window
        if constexpr (optimistic_is_lock_free)
        {
            const re_std::uint64_t seq = m_state.begin_write();

            seqlock_store_one(m_data,
                              _i,
                              _v);
            m_state.end_write(seq);
        }
        else
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF
        {
            m_data[_i] = _v;
            m_state.end_write(m_state.begin_write());
        }

        return;
    }

    // bulk operations (locked)
    void assign(
        const array_type& _src
    )
    {
        write_lock_type guard(base_type::mutex());

        m_write_whole(_src);
        m_state.store_size(_src.size());

        return;
    }

    /**
     * @brief Calls _fn on the array under the write lock, as one write.
     *
     * @param[in] _fn a callable taking array_type&; its result is returned.
     * @post version() has moved by one.  Under the seqlock
     * (optimistic_is_lock_free) _fn writes a copy, published when it
     * returns; if it throws, nothing is published and version() hasn't
     * moved.  Otherwise _fn writes the array, and if it throws, its writes
     * so far stay and version() has moved.
     * @return what _fn returned; under the seqlock not a reference, which
     * would be into the copy (a compile-time error).
     */
    template<typename Fn>
    auto apply(
        Fn&& _fn
    ) -> decltype(_fn(std::declval<array_type&>()))
    {
        write_lock_type guard(base_type::mutex());

#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
        // under the seqlock: the function writes a copy, then it's published
        if constexpr (optimistic_is_lock_free)
        {
            using result_type = decltype(_fn(std::declval<array_type&>()));

            static_assert(!std::is_reference<result_type>::value,
                          "DThreadsafeArray::apply: under the seqlock _fn "
                          "writes a copy; return a value, not a reference "
                          "into it.");

            array_type copy(m_data);

            // a function returning nothing
            if constexpr (std::is_void<result_type>::value)
            {
                std::forward<Fn>(_fn)(copy);
                seqlock_publish(m_state,
                                m_data,
                                copy);

                return;
            }
            else
            {
                result_type result = std::forward<Fn>(_fn)(copy);

                seqlock_publish(m_state,
                                m_data,
                                copy);

                return result;
            }
        }
        else
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF
        {
            internal::DWriteCount count(&m_state);

            return std::forward<Fn>(_fn)(m_data);
        }
    }

    template<typename Fn>
    auto apply_read(
        Fn&& _fn
    ) const -> decltype(_fn(std::declval<const array_type&>()))
    {
        read_lock_type guard(base_type::mutex());

        return std::forward<Fn>(_fn)(m_data);
    }

    // optimistic read
    /**
     * @brief Calls _fn on the array as it was between two writes: under the
     * seqlock (optimistic_is_lock_free) on a copy made without the lock,
     * retried up to _max_retries times while writes overlap it; otherwise,
     * or when every try overlapped one, under the read lock.
     *
     * @param[in] _fn          a callable taking const array_type&; its result
     *                         is returned.
     * @param[in] _max_retries the lock-free tries before the read lock.
     * @return what _fn returned; under the seqlock not a reference, which
     * could be into the copy (a compile-time error).
     */
    template<typename Fn>
    auto optimistic(
        Fn&&     _fn,
        unsigned _max_retries = 3
    ) const -> decltype(_fn(std::declval<const array_type&>()))
    {
#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
        // under the seqlock: a copy without the lock
        if constexpr (optimistic_is_lock_free)
        {
            using result_type =
                decltype(_fn(std::declval<const array_type&>()));

            static_assert(!std::is_reference<result_type>::value,
                          "DThreadsafeArray::optimistic: under the seqlock "
                          "_fn reads a copy; return a value, not a reference "
                          "into it.");

            array_type copy{};

            // a whole copy within the tries
            if (seqlock_read(m_state,
                             m_data,
                             copy,
                             _max_retries))
            {
                return std::forward<Fn>(_fn)(
                    static_cast<const array_type&>(copy));
            }
        }
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF

        (void)_max_retries;

        read_lock_type guard(base_type::mutex());

        return std::forward<Fn>(_fn)(m_data);
    }

    // snapshot
    DSnapshotView<array_type, lock_policy_type> snapshot() const
    {
        return DSnapshotView<array_type, lock_policy_type>(
            m_data, base_type::mutex());
    }

private:
    // copy_tag
    //   struct: selects the copy constructor's delegate below.
    struct copy_tag
    {};

    // copy delegate: _lock holds the source's read lock until the copy
    // constructor's full-expression ends.
    DThreadsafeArray(
        copy_tag,
        const DThreadsafeArray& _other,
        const read_lock_type&   _lock
    )
        : m_data(_other.m_data)
    {
        (void)_lock;

        m_state.store_size(extent);
    }

    // m_write_whole
    //   method: replaces the array's elements with _src's, as one write: by
    // publishing under the seqlock, by assignment otherwise.  The caller
    // holds the write lock.
    void m_write_whole(
        const array_type& _src
    )
    {
#if D_ENV_CPP_FEATURE_STL_ATOMIC_REF
        // under the seqlock: publish
        if constexpr (optimistic_is_lock_free)
        {
            seqlock_publish(m_state,
                            m_data,
                            _src);
        }
        else
#endif  // D_ENV_CPP_FEATURE_STL_ATOMIC_REF
        {
            m_data = _src;
            m_state.end_write(m_state.begin_write());
        }

        return;
    }

    array_type   m_data;
    DAtomicState m_state;
};


//==============================================================================
// 2.  CONVENIENCE ALIASES
//==============================================================================
// each alias appends a lock-policy option to the user's pack. A pack that
// already carries one would hold the key twice, which DOptionSet rejects at
// compile time ("all keys must be unique"); for a policy of your own, name
// DThreadsafeArray<..., DContainerOptLockPolicy<P>> directly.

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// DMutexArray
//   alias: DThreadsafeArray with DExclusiveLockPolicy.
template<typename... Options>
using DMutexArray = DThreadsafeArray<
    Options...,
    DContainerOptLockPolicy<DExclusiveLockPolicy>>;

// DTimedArray
//   alias: DThreadsafeArray with DTimedLockPolicy.
template<typename... Options>
using DTimedArray = DThreadsafeArray<
    Options...,
    DContainerOptLockPolicy<DTimedLockPolicy>>;

#endif  // C++11

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// DSharedArray
//   alias: DThreadsafeArray with DSharedLockPolicy.
template<typename... Options>
using DSharedArray = DThreadsafeArray<
    Options...,
    DContainerOptLockPolicy<DSharedLockPolicy>>;

#endif  // C++17


//==============================================================================
// 3.  TRAIT SPECIALIZATIONS (AXIS PRESERVATION)
//==============================================================================
// delegate every structural classification to the wrapped array.
// This is what guarantees axes 1-7 are preserved across the
// concurrency wrapping.  Specializations live directly in
// `djinterp::` because that's where the primaries live (see
// array_traits.hpp); NS_TRAITS wrapping would be wrong.

template<typename... Options>
struct is_contiguous_array<DThreadsafeArray<Options...>> : is_contiguous_array<
    DArray<Options...>>
{};

template<typename... Options>
struct is_iterable_array<DThreadsafeArray<Options...>> : is_iterable_array<
    DArray<Options...>>
{};

template<typename... Options>
struct has_static_extent<DThreadsafeArray<Options...>> : has_static_extent<
    DArray<Options...>>
{};

template<typename... Options>
struct array_lifetime_of<DThreadsafeArray<Options...>> : array_lifetime_of<
    DArray<Options...>>
{};


//==============================================================================
// 4.  STATIC VERIFICATION
//==============================================================================

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

NS_INTERNAL

    // use distinct alias names from the DCowArray internal
    // verification block so that both headers can be included in the same
    // translation unit without redefinition ambiguity. (Identical `using`
    // aliases are technically permitted, but distinct names make the intent
    // obvious.)
    using DTsBase = DArray<DArrayOptType<int>, DArrayOptExtent<16>>;
    using DTsTest = DThreadsafeArray<DArrayOptType<int>,
                                     DArrayOptExtent<16>>;

    // axes 1-7: must match
    static_assert(
        is_contiguous_array_v<DTsTest> ==
        is_contiguous_array_v<DTsBase>,
        "threadsafe_array drifted on contiguity");

    static_assert(
        is_iterable_array_v<DTsTest> ==
        is_iterable_array_v<DTsBase>,
        "threadsafe_array drifted on iterability");

    static_assert(
        has_static_extent_v<DTsTest> ==
        has_static_extent_v<DTsBase>,
        "threadsafe_array drifted on extent class");

    static_assert(
        array_lifetime_of<DTsTest>::value ==
        array_lifetime_of<DTsBase>::value,
        "threadsafe_array drifted on lifetime");

    // axis 8: must differ
    static_assert(
        is_locked_container_v<DTsTest>,
        "threadsafe_array failed to register as locked");

    static_assert(
        !is_locked_container_v<DTsBase>,
        "plain array misclassified as locked");

NS_END  // internal
NS_END  // djinterp

#endif  // C++14

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ARRAY_THREADSAFE_ARRAY_HPP
