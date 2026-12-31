/*******************************************************************************
* re_std [compare]                                             partial_order.hpp
*
* partial_order customisation point object header:
*   Per [cmp.alg]: a niebloid that produces a partial_ordering result
* for the inputs. Dispatch hierarchy:
*
*     (a) Floating-point special case — implicit on this path since
*         built-in <=> on floating-point already returns
*         partial_ordering.
*     (b) ADL partial_order(t, u) returning a value that constructs
*         partial_ordering.
*     (c) Built-in t <=> u with result castable to partial_ordering.
*     (d) Otherwise: ill-formed.
*
*   partial_order is the most permissive of the three _order
* niebloids in terms of which inputs it accepts — partial_ordering
* is the weakest category and every category converts to it. So a
* user type whose operator<=> returns strong_ordering or
* weak_ordering will still work with partial_order via path (c).
*
*   IMPLEMENTATION:
*   Same priority<N> + ADL-poison-pill pattern as strong_order /
* weak_order.
*
*   PORTABILITY:
*   Definition gated on RE_STD_LANG_IS_CPP20_OR_HIGHER.
*
* HOW TO USE
* ----------
*   Include this header for re_std::partial_order, re_std::priority,
* re_std::impl and re_std::partial_order_fn, part of re_std's <compare>; it
* needs C++20 or later.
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
* path:      /include/re_std/cpp/compare/partial_order.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_COMPARE_PARTIAL_ORDER_HPP
#define RE_STD_COMPARE_PARTIAL_ORDER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "./partial_ordering.hpp"  // partial_ordering


namespace re_std
{

namespace _partial_order_cpo
{

    // priority
    //   struct: overload priority: priority<N> derives from priority<N - 1>, so
    // a call passing priority<N>() prefers the most specific overload that
    // compiles.
    template<int N>
    struct priority : priority<N - 1> {};

    // priority<0>
    //   struct: the lowest priority, where the chain of bases ends.
    template<>
    struct priority<0> {};

    /**
     * @brief Declared deleted: a poison pill, so the unqualified
     *        partial_order(t, u) in the CPO finds only what argument-dependent
     *        lookup finds, not the CPO itself.
     */
    void
    partial_order() = delete;

    /**
     * @brief The CPO's first way: a partial_order(t, u) found by
     *        argument-dependent lookup, converted to partial_ordering.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return the result, as partial_ordering.
     */
    template<typename T,
             typename U>
    constexpr
    auto
    impl(
        priority<2>,
        T&& _t,
        U&& _u
    ) noexcept(noexcept(partial_ordering(partial_order(
                  static_cast<T&&>(_t), static_cast<U&&>(_u)))))
        -> decltype(partial_ordering(partial_order(
                        static_cast<T&&>(_t), static_cast<U&&>(_u))))
    {
        return partial_ordering(partial_order(
                   static_cast<T&&>(_t), static_cast<U&&>(_u)));
    }

    /**
     * @brief The CPO's second way: the built-in <=>, converted to
     *        partial_ordering.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return the result, as partial_ordering.
     */
    template<typename T,
             typename U>
    constexpr
    auto
    impl(
        priority<1>,
        T&& _t,
        U&& _u
    ) noexcept(noexcept(partial_ordering(
                  static_cast<T&&>(_t) <=> static_cast<U&&>(_u))))
        -> decltype(partial_ordering(
                        static_cast<T&&>(_t) <=> static_cast<U&&>(_u)))
    {
        return partial_ordering(
                   static_cast<T&&>(_t) <=> static_cast<U&&>(_u));
    }

}  // namespace _partial_order_cpo

namespace _partial_order_cpo_obj
{

    // partial_order_fn
    //   struct: the type of the partial_order customization point object.
    struct partial_order_fn
    {
        /**
         * @brief Orders _t and _u as partial_ordering: by a partial_order(t, u)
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
            noexcept(noexcept(_partial_order_cpo::impl(
                _partial_order_cpo::priority<2>{},
                static_cast<T&&>(_t),
                static_cast<U&&>(_u))))
            -> decltype(_partial_order_cpo::impl(
                _partial_order_cpo::priority<2>{},
                static_cast<T&&>(_t),
                static_cast<U&&>(_u)))
        {
            return _partial_order_cpo::impl(
                _partial_order_cpo::priority<2>{},
                static_cast<T&&>(_t),
                static_cast<U&&>(_u));
        }
    };

}  // namespace _partial_order_cpo_obj

inline constexpr _partial_order_cpo_obj::partial_order_fn partial_order = {};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_COMPARE_PARTIAL_ORDER_HPP
