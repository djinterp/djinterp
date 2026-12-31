/*******************************************************************************
* re_std [compare]                                              strong_order.hpp
*
* strong_order customisation point object header:
*   Per [cmp.alg]: a niebloid that produces a strong_ordering result
* for the inputs. Dispatch hierarchy (from most-specific to least):
*
*     (a) Floating-point special case — NOT YET SHIPPED in re_std
*         (see PORTABILITY below).
*     (b) ADL strong_order(t, u) returning a value that constructs
*         strong_ordering.
*     (c) Built-in t <=> u with result castable to strong_ordering.
*     (d) Otherwise: ill-formed.
*
*   The std-mandated FP special case yields a strong_ordering result
* even for floating-point inputs that compare unordered (NaN), by
* imposing a deterministic total order on the bit-pattern. Re_std
* defers this to a future C5 phase — currently FP inputs route through
* path (c), which returns the partial_ordering from built-in <=>;
* that partial_ordering will fail the implicit conversion to
* strong_ordering when the value is `unordered`, surfacing as a
* compile error or runtime mismatch. Users wanting FP strong_order
* on re_std should guard against NaN inputs themselves.
*
*   IMPLEMENTATION:
*   Mirrors the priority<N> + ADL-poison-pill pattern used by the
* ranges:: niebloids (Phase R24). The poison-pill `strong_order` in
* the dispatch namespace forces ADL discovery; user types may
* customise via a friend or namespace-scope strong_order.
*
*   PORTABILITY:
*   Definition gated on RE_STD_LANG_IS_CPP20_OR_HIGHER — the call
* operator's body requires operator<=> at parse time.
*
* HOW TO USE
* ----------
*   Include this header for re_std::strong_order, re_std::priority, re_std::impl
* and re_std::strong_order_fn, part of re_std's <compare>; it needs C++20 or
* later.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/compare/strong_order.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL: PRIORITY-DISPATCH + POISON PILL
    -----------------------------------------
2.  STRONG_ORDER NIEBLOID
    ---------------------
*/

#ifndef RE_STD_COMPARE_STRONG_ORDER_HPP
#define RE_STD_COMPARE_STRONG_ORDER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "./strong_ordering.hpp"  // strong_ordering


namespace re_std
{


//==============================================================================
// 1.  INTERNAL: PRIORITY-DISPATCH + POISON PILL
//==============================================================================

namespace _strong_order_cpo
{

    // priority
    //   struct: overload priority: priority<N> derives from priority<N - 1>, so
    // a call passing priority<N>() prefers the most specific overload that
    // compiles.
    template<int N>
    struct priority
        : priority<N - 1>
    {};

    // priority<0>
    //   struct: the lowest priority, where the chain of bases ends.
    template<>
    struct priority<0>
    {};

    /**
     * @brief Declared deleted: a poison pill, so the unqualified
     *        strong_order(t, u) in the CPO finds only what argument-dependent
     *        lookup finds, not the CPO itself.
     */
    void
    strong_order() = delete;

    /**
     * @brief The CPO's first way: a strong_order(t, u) found by
     *        argument-dependent lookup, converted to strong_ordering.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return the result, as strong_ordering.
     */
    template<typename T,
             typename U>
    constexpr
    auto
    impl(
        priority<2>,
        T&& _t,
        U&& _u
    ) noexcept(noexcept(strong_ordering(strong_order(
                  static_cast<T&&>(_t), static_cast<U&&>(_u)))))
        -> decltype(strong_ordering(strong_order(
                        static_cast<T&&>(_t), static_cast<U&&>(_u))))
    {
        return strong_ordering(strong_order(
                   static_cast<T&&>(_t), static_cast<U&&>(_u)));
    }

    /**
     * @brief The CPO's second way: the built-in <=>, converted to
     *        strong_ordering.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return the result, as strong_ordering.
     */
    template<typename T,
             typename U>
    constexpr
    auto
    impl(
        priority<1>,
        T&& _t,
        U&& _u
    ) noexcept(noexcept(strong_ordering(
                  static_cast<T&&>(_t) <=> static_cast<U&&>(_u))))
        -> decltype(strong_ordering(
                        static_cast<T&&>(_t) <=> static_cast<U&&>(_u)))
    {
        return strong_ordering(
                   static_cast<T&&>(_t) <=> static_cast<U&&>(_u));
    }

}  // namespace _strong_order_cpo


//==============================================================================
// 2.  STRONG_ORDER NIEBLOID
//==============================================================================

namespace _strong_order_cpo_obj
{

    // strong_order_fn
    //   struct: the type of the strong_order customization point object.
    struct strong_order_fn
    {
        /**
         * @brief Orders _t and _u as strong_ordering: by a strong_order(t, u)
         *        found by argument-dependent lookup, else by <=>.
         *
         * @param[in] _t  the left value, forwarded.
         * @param[in] _u  the right value, forwarded.
         * @return the ordering.
         */
        template<typename T,
                 typename U>
        constexpr
        auto operator()(
            T&& _t,
            U&& _u
        ) const
            noexcept(noexcept(_strong_order_cpo::impl(
                _strong_order_cpo::priority<2>{},
                static_cast<T&&>(_t),
                static_cast<U&&>(_u))))
            -> decltype(_strong_order_cpo::impl(
                _strong_order_cpo::priority<2>{},
                static_cast<T&&>(_t),
                static_cast<U&&>(_u)))
        {
            return _strong_order_cpo::impl(
                _strong_order_cpo::priority<2>{},
                static_cast<T&&>(_t),
                static_cast<U&&>(_u));
        }
    };

}  // namespace _strong_order_cpo_obj

// the niebloid instance. Inline-constexpr on C++17+, which is
// already implied by the C++20 outer gate.
inline constexpr _strong_order_cpo_obj::strong_order_fn strong_order = {};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_COMPARE_STRONG_ORDER_HPP
