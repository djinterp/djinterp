/*******************************************************************************
* djinterp [container]                                             cow_array.hpp
*
* DCowArray: a copy-on-write array read through shared snapshots.
*   Composes the canonical `DArray<Options...>` inside a DCowState, exposing
* snapshot-based read access and clone-on-write semantics.
*   Readers receive DImmutableSnapshot handles that share the underlying storage
* via reference counting. When a writer mutates, the storage is cloned only if
* any snapshot still holds it - readers never see a torn state, and they never
* block writers.
*   `DCowArray<Options...>` follows the framework options-container contract: a
* single template parameter pack consumed by the wrapped `DArray<>`, with the
* lock policy that protects the DCowState read from the same pack's lock-policy
* option (default: D_CFG_CONTAINER_DEFAULT_LOCK_POLICY, which is
* `DDefaultLockPolicy` unless a project changes it). The lock covers the moment
* a snapshot shares the storage and the moment a writer decides whether to clone
* it; without it a snapshot can share a block that a writer is still writing.
* Name `DContainerOptLockPolicy<DNullLockPolicy>` for an array that one thread
* uses.
*
* HOW TO USE
* ----------
*   Include it, name a DCowArray by its array options (and a lock policy, if not
* the default), take snapshots for reading, and write through it; storage is
* cloned only while a snapshot still holds it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   D_CFG_CONTAINER_DEFAULT_LOCK_POLICY (cfg_array.h) names the lock policy used
* when the options name none; with D_CFG_CONTAINER_REQUIRE_LOCK_POLICY at 1 an
* array that names none does not compile. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/array/cow_array.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.26
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE COPY-ON-WRITE ARRAY
    -----------------------
2.  TRAIT SPECIALIZATIONS (AXIS PRESERVATION)
    -----------------------------------------
3.  STATIC VERIFICATION
    -------------------
*/

#ifndef DJINTERP_CONTAINER_ARRAY_COW_ARRAY_HPP
#define DJINTERP_CONTAINER_ARRAY_COW_ARRAY_HPP 1

// fLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::enable_if
#include <utility>      // std::forward, std::move, std::declval
// djinterp
#include "../../djinterp.hpp"                         // framework root
#include "../../sync/threadsafe.hpp"                  // DCowState, policies
#include "../container_options.hpp"                   // DContainerAxis
#include "../traits/concurrency_strategy_traits.hpp"  // strategy tags
#include "./array.hpp"                                // DArray
#include "./array_lock_policy.hpp"                    // the lock policy
#include "./array_options.hpp"                        // DArrayOptType
#include "./array_traits.hpp"                         // the array traits
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint64_t


NS_DJINTERP

#if D_ENV_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 1.  THE COPY-ON-WRITE ARRAY
//==============================================================================

template<typename... Options>
class DCowArray
{
private:
    using options_type = DOptionSet<Options...>;

    using array_type = DArray<Options...>;

public:
    // lock_policy_type
    //   the pack's lock policy, or D_CFG_CONTAINER_DEFAULT_LOCK_POLICY
    // (DDefaultLockPolicy unless a project changes it; see
    // array_lock_policy.hpp).  A writer's clone decision (is the block
    // shared?) and a snapshot's share must not interleave, so a concurrent
    // array needs a real lock; DNullLockPolicy is for single-threaded use,
    // by name.
    using lock_policy_type =
        internal::resolve_lock_policy_t<options_type>;

private:
    using state_type = DCowState<array_type, lock_policy_type>;

public:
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
    using cow_state_type         = state_type;
    using snapshot_type          = DImmutableSnapshot<array_type>;

    // strategy tag - read by concurrency_strategy_traits
    using concurrency_strategy_tag = DCowStrategyTag;

    // axis re-export
    D_STATIC_CONSTEXPR size_type         extent      = array_type::extent;
    D_STATIC_CONSTEXPR DArrayLifetime    lifetime    = array_type::lifetime;
    D_STATIC_CONSTEXPR DArrayIterability iterability = array_type::iterability;
    D_STATIC_CONSTEXPR bool              iterable    = array_type::iterable;

    // construction
    DCowArray() = default;

    explicit
    DCowArray(
        const array_type& _initial
    )
        : m_state(_initial)
    {}

    explicit
    DCowArray(
        array_type&& _initial
    )
        : m_state(std::move(_initial))
    {}

    DCowArray(
        const DCowArray&
    ) = delete;

    DCowArray& operator=(
        const DCowArray&
    ) = delete;

    DCowArray(
        DCowArray&&
    ) = delete;

    DCowArray& operator=(
        DCowArray&&
    ) = delete;

    ~DCowArray() = default;

    // read access
    const array_type& read() const
    {
        return m_state.read();
    }

    size_type size() const
    {
        return m_state.read().size();
    }

    bool empty() const
    {
        return ( m_state.read().size() == 0 );
    }

    value_type at(
        size_type _i
    ) const
    {
        return m_state.read()[_i];
    }

    // snapshot
    snapshot_type snapshot() const
    {
        return m_state.snapshot();
    }

    // write access
    template<typename Fn>
    auto modify(
        Fn&& _fn
    ) -> decltype(_fn(std::declval<array_type&>()))
    {
        return m_state.modify(std::forward<Fn>(_fn));
    }

    void replace(
        const array_type& _new_value
    )
    {
        m_state.replace(_new_value);

        return;
    }

    void replace(
        array_type&& _new_value
    )
    {
        m_state.replace(std::move(_new_value));

        return;
    }

    void set(
        size_type         _i,
        const value_type& _v
    )
    {
        m_state.modify(
            [&](array_type& _a)
            {
                _a[_i] = _v;
            }
        );

        return;
    }

    // version query
    re_std::uint64_t version() const noexcept
    {
        return m_state.version();
    }

    mutex_type& mutex() const noexcept
    {
        return m_state.mutex();
    }

private:
    state_type m_state;
};


//==============================================================================
// 2.  TRAIT SPECIALIZATIONS (AXIS PRESERVATION)
//==============================================================================
//   the DCowArray's positional axes are inherited from the wrapped
// DArray<...>, so each trait specialization defers to the trait's
// value on the inner DArray<...>.

template<typename... Options>
struct is_contiguous_array<DCowArray<Options...>> : is_contiguous_array<
    DArray<Options...>>
{};

template<typename... Options>
struct is_iterable_array<DCowArray<Options...>> : is_iterable_array<
    DArray<Options...>>
{};

template<typename... Options>
struct has_static_extent<DCowArray<Options...>> : has_static_extent<
    DArray<Options...>>
{};

template<typename... Options>
struct array_lifetime_of<DCowArray<Options...>> : array_lifetime_of<
    DArray<Options...>>
{};


//==============================================================================
// 3.  STATIC VERIFICATION
//==============================================================================

NS_INTERNAL

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

    using DCowBase = DArray<DArrayOptType<int>, DArrayOptExtent<16>>;
    using DCowTest = DCowArray<DArrayOptType<int>, DArrayOptExtent<16>>;

    static_assert(
        is_contiguous_array_v<DCowTest> == is_contiguous_array_v<DCowBase>,
        "cow_array drifted on contiguity");

    static_assert(
        is_iterable_array_v<DCowTest> == is_iterable_array_v<DCowBase>,
        "cow_array drifted on iterability");

    static_assert(
        has_static_extent_v<DCowTest> == has_static_extent_v<DCowBase>,
        "cow_array drifted on extent class");

    static_assert(
        ( array_lifetime_of<DCowTest>::value ==
          array_lifetime_of<DCowBase>::value ),
        "cow_array drifted on lifetime");

    static_assert(
        is_cow_container_v<DCowTest>,
        "cow_array failed to register as cow");

    static_assert(
        !is_cow_container_v<DCowBase>,
        "plain array misclassified as cow");
#endif  // C++14

NS_END  // internal

#endif  // C++11

NS_END  // djinterp

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ARRAY_COW_ARRAY_HPP
