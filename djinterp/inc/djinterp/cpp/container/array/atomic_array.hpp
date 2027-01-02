/*******************************************************************************
* djinterp [container]                                          atomic_array.hpp
*
* DAtomicArray: an array of std::atomic elements, lock-free per slot.
*   Stores `std::atomic<T>` elements with element-level lock-free access. No
* mutex, no lock policy, no version counter at the container level -
* synchronization is per-element, leveraging the atomic primitives in
* std::atomic.
*   Distinct from DThreadsafeArray (which protects whole-array access under a
* lock policy) and from DCowArray / rcu_array (which present whole-array
* snapshots). DAtomicArray exposes per-slot atomic operations: load, store,
* fetch_add, compare_exchange.
*   `DAtomicArray<Options...>` follows the framework options-container contract:
* a single template parameter pack. Element type and extent are read from the
* same option keys that drive `DArray<>`; the lifetime / iterability axes are
* honoured but in practice DAtomicArray is always lock-free-mutable (an
* immutable DAtomicArray is a contradiction). No lock policy is consumed - if a
* lock-policy option appears in the pack, it is silently ignored.
*
* HOW TO USE
* ----------
*   Include it, name a DAtomicArray by its element type and extent options, and
* use load, store, fetch_add and compare_exchange on each slot; no lock policy
* is read.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++17 it is empty.
*
*
* requires:  C++17 <--> C++26
* path:      /inc/djinterp/cpp/container/array/atomic_array.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.26
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DAtomicArray
    ------------
    1.  Type aliases
    2.  Strategy tag and trait constants
    3.  Construction
    4.  Element Atomic Access
    5.  Element Atomic Updates
    6.  Element CAS
    7.  Bulk Operations
    8.  Iteration (per-element atomic)
2.  TRAIT SPECIALIZATIONS (axis preservation)
    -----------------------------------------
3.  STATIC VERIFICATION
    -------------------
*/

#ifndef DJINTERP_CONTAINER_ARRAY_ATOMIC_ARRAY_HPP
#define DJINTERP_CONTAINER_ARRAY_ATOMIC_ARRAY_HPP 1

// FLOOR, FOR NOW: below C++17 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <cstddef>      // std::ptrdiff_t, std::size_t
#include <type_traits>  // std::integral_constant, std::true_type, std::is_same
// djinterp
#include "../../djinterp.hpp"                         // framework root
#include "../traits/concurrency_strategy_traits.hpp"  // atomic
#include "../container_options.hpp"                   // extent, iterable
#include "./array.hpp"                                // the axes resolver
#include "./array_options.hpp"                        // DArrayOptExtent
#include "./array_traits.hpp"                         // iterable

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <atomic>  // std::memory_order, std::memory_order_seq_cst


NS_DJINTERP


//==============================================================================
// 1.  DAtomicArray
//==============================================================================

template<typename... Options>
class DAtomicArray
{
private:
    using options_type = DOptionSet<Options...>;

    // Reuse the DArray<> resolver for element type / extent / lifetime /
    // iterability. DAtomicArray's storage is
    // std::atomic<element_type>, but the element_type itself is what callers
    // care about for compatibility checks.
    using axes_resolver = internal::DArrayAxesResolver<
        options_type,
        0>;

    D_STATIC_ASSERT((!std::is_same<typename axes_resolver::element_type,
                                   void>::value),
                    "djinterp::atomic_array: an `array_type_key` option (or "
                    "`array_opt_type<T>`) must be present in the options pack "
                    "to identify the element type.");

public:

    // 1.1    Type aliases
    //--------------------------------------------------------------------------
    using value_type        = typename axes_resolver::element_type;
    using atomic_value_type = std::atomic<value_type>;
    using size_type         = std::size_t;
    using difference_type   = std::ptrdiff_t;
    using reference         = atomic_value_type&;
    using const_reference   = const atomic_value_type&;
    using pointer           = atomic_value_type*;
    using const_pointer     = const atomic_value_type*;
    using iterator          = atomic_value_type*;
    using const_iterator    = const atomic_value_type*;

    D_STATIC_ASSERT((std::is_trivially_copyable<value_type>::value),
                    "atomic_array element type must be trivially copyable "
                    "(std::atomic<T> requirement)");

    // 1.2    Strategy tag and trait constants
    //--------------------------------------------------------------------------
    // strategy tag - read by concurrency_strategy_traits
    using concurrency_strategy_tag = DAtomicStrategyTag;

    // axis re-export
    D_STATIC_CONSTEXPR size_type         extent      = axes_resolver::extent;
    D_STATIC_CONSTEXPR DArrayLifetime    lifetime    = axes_resolver::lifetime;
    D_STATIC_CONSTEXPR DArrayIterability iterability =
        axes_resolver::iterability;
    D_STATIC_CONSTEXPR bool              iterable    = axes_resolver::iterable;

    // 1.3    Construction
    //--------------------------------------------------------------------------
    DAtomicArray() noexcept
    {
        for (size_type i = 0; i < extent; ++i)
        {
            m_data[i].store(value_type{},
                            std::memory_order_relaxed);
        }
    }

    explicit
    DAtomicArray(
        const value_type& _fill
    ) noexcept
    {
        for (size_type i = 0; i < extent; ++i)
        {
            m_data[i].store(_fill,
                            std::memory_order_relaxed);
        }
    }

    // non-copyable: std::atomic is non-copyable.
    DAtomicArray(
        const DAtomicArray& _other
    ) = delete;

    DAtomicArray& operator=(
        const DAtomicArray& _other
    ) = delete;

    DAtomicArray(
        DAtomicArray&& _other
    ) = delete;

    DAtomicArray& operator=(
        DAtomicArray&& _other
    ) = delete;

    ~DAtomicArray() = default;

    // 1.4    Element Atomic Access
    //--------------------------------------------------------------------------
    value_type load(
        size_type         _i,
        std::memory_order _order = std::memory_order_seq_cst
    ) const noexcept
    {
        return m_data[_i].load(_order);
    }

    void store(
        size_type         _i,
        value_type        _v,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        m_data[_i].store(_v,
                         _order);

        return;
    }

    value_type exchange(
        size_type         _i,
        value_type        _v,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        return m_data[_i].exchange(_v,
                                   _order);
    }

    // 1.5    Element Atomic Updates
    //--------------------------------------------------------------------------
    value_type fetch_add(
        size_type         _i,
        value_type        _n,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        return m_data[_i].fetch_add(_n,
                                    _order);
    }

    value_type fetch_sub(
        size_type         _i,
        value_type        _n,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        return m_data[_i].fetch_sub(_n,
                                    _order);
    }

    value_type fetch_and(
        size_type         _i,
        value_type        _n,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        return m_data[_i].fetch_and(_n,
                                    _order);
    }

    value_type fetch_or(
        size_type         _i,
        value_type        _n,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        return m_data[_i].fetch_or(_n,
                                   _order);
    }

    value_type fetch_xor(
        size_type         _i,
        value_type        _n,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        return m_data[_i].fetch_xor(_n,
                                    _order);
    }

    // 1.6    Element CAS
    //--------------------------------------------------------------------------
    bool compare_exchange_weak(
        size_type         _i,
        value_type&       _expected,
        value_type        _desired,
        std::memory_order _success = std::memory_order_seq_cst,
        std::memory_order _failure = std::memory_order_seq_cst
    ) noexcept
    {
        return m_data[_i].compare_exchange_weak(_expected,
                                                _desired,
                                                _success,
                                                _failure);
    }

    bool compare_exchange_strong(
        size_type         _i,
        value_type&       _expected,
        value_type        _desired,
        std::memory_order _success = std::memory_order_seq_cst,
        std::memory_order _failure = std::memory_order_seq_cst
    ) noexcept
    {
        return m_data[_i].compare_exchange_strong(_expected,
                                                  _desired,
                                                  _success,
                                                  _failure);
    }

    // 1.7    Bulk Operations
    //--------------------------------------------------------------------------
    constexpr
    size_type size() const noexcept
    {
        return extent;
    }

    constexpr
    bool empty() const noexcept
    {
        return ( extent == 0 );
    }

    // fill
    void fill(
        const value_type& _v,
        std::memory_order _order = std::memory_order_seq_cst
    ) noexcept
    {
        for (size_type i = 0; i < extent; ++i)
        {
            m_data[i].store(_v,
                            _order);
        }

        return;
    }

    // is_lock_free
    //   query: true if the element atomics are lock-free.  Answered at
    // compile time where std::atomic<T>::is_always_lock_free says so, which
    // also spares the call into libatomic that Clang with libstdc++ would
    // otherwise need.
    bool is_lock_free() const noexcept
    {
        if constexpr (atomic_value_type::is_always_lock_free)
        {
            return true;
        }

        return ( extent > 0 ? m_data[0].is_lock_free() : true );
    }

    // 1.8    Iteration (per-element atomic)
    //--------------------------------------------------------------------------
    iterator begin() noexcept
    {
        return &m_data[0];
    }

    iterator end() noexcept
    {
        return &m_data[0] + extent;
    }

    const_iterator begin() const noexcept
    {
        return &m_data[0];
    }

    const_iterator end() const noexcept
    {
        return &m_data[0] + extent;
    }

    const_iterator cbegin() const noexcept
    {
        return begin();
    }

    const_iterator cend() const noexcept
    {
        return end();
    }

    pointer data() noexcept
    {
        return &m_data[0];
    }

    const_pointer data() const noexcept
    {
        return &m_data[0];
    }

private:
    static constexpr size_type _storage_n = (extent == 0 ? 1 : extent);

    atomic_value_type m_data[_storage_n];
};


//==============================================================================
// 2.  TRAIT SPECIALIZATIONS (axis preservation)
//==============================================================================
//   DAtomicArray's element type at the trait level is the resolved
// `value_type` (not `std::atomic<value_type>`).  Storage layout is
// contiguous, extent is static, iteration is provided when the
// iterability axis says so.
//
//   The primaries for `is_contiguous_array`, `is_iterable_array`,
// `has_static_extent`, and `array_lifetime_of` live directly in
// `djinterp::` (see array_traits.hpp), NOT in `djinterp::`.
// The specializations below match the primaries' namespace and so
// don't trigger the Microsoft-template "specialization outside
// enclosing namespace" warning.

template<typename... Options>
struct is_contiguous_array<DAtomicArray<Options...>>
    : std::true_type
{};

template<typename... Options>
struct is_iterable_array<DAtomicArray<Options...>>
    : std::integral_constant<bool,
        DAtomicArray<Options...>::iterable>
{};

template<typename... Options>
struct has_static_extent<DAtomicArray<Options...>>
    : std::true_type
{};

template<typename... Options>
struct array_lifetime_of<DAtomicArray<Options...>>
    : std::integral_constant<DArrayLifetime,
                             DAtomicArray<Options...>::lifetime>
{};

NS_END  // djinterp


//==============================================================================
// 3.  STATIC VERIFICATION
//==============================================================================

#if D_ENV_LANG_IS_CPP14_OR_HIGHER

NS_DJINTERP
NS_INTERNAL

namespace atomic_array_verify
{

    using aa = DAtomicArray<DArrayOptType<int>, DArrayOptExtent<16>>;

    // structural axes - must hold
    D_STATIC_ASSERT(is_contiguous_array_v<aa>,
                    "atomic_array must be contiguous");

    D_STATIC_ASSERT(is_iterable_array_v<aa>,
                    "atomic_array<...,iterable> must be iterable");

    D_STATIC_ASSERT(has_static_extent_v<aa>,
                    "atomic_array always has static extent");

    // strategy
    D_STATIC_ASSERT(is_atomic_container_v<aa>,
                    "atomic_array failed to register as atomic");

    D_STATIC_ASSERT(!is_locked_container_v<aa>,
                    "atomic_array misclassified as locked");

    D_STATIC_ASSERT(!is_cow_container_v<aa>,
                    "atomic_array misclassified as cow");

}  // atomic_array_verify

NS_END  // internal

NS_END  // djinterp

#endif  // C++14

#endif  // C++11

#endif  // floor, for now


#endif  // DJINTERP_CONTAINER_ARRAY_ATOMIC_ARRAY_HPP
