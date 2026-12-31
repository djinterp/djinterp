/*******************************************************************************
* re_std [compare]                                                weak_order.hpp
*
* weak_order customisation point object header:
*   Per [cmp.alg]: a niebloid that produces a weak_ordering result
* for the inputs. Dispatch hierarchy:
*
*     (a) Floating-point special case — NOT YET SHIPPED in re_std
*         (deferred; same scope notes as strong_order).
*     (b) ADL weak_order(t, u) returning a value that constructs
*         weak_ordering.
*     (c) Built-in t <=> u with result castable to weak_ordering.
*     (d) Otherwise: ill-formed.
*
*   IMPLEMENTATION:
*   Same priority<N> + ADL-poison-pill pattern as strong_order.
* See strong_order.hpp for an extended commentary; this file mirrors
* it with weak_ordering as the result-cast target.
*
*   PORTABILITY:
*   Definition gated on RE_STD_LANG_IS_CPP20_OR_HIGHER.
*
* HOW TO USE
* ----------
*   Include this header for re_std::weak_order, re_std::priority, re_std::impl
* and re_std::weak_order_fn, part of re_std's <compare>; it needs C++20 or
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
* path:      /include/re_std/cpp/compare/weak_order.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_COMPARE_WEAK_ORDER_HPP
#define RE_STD_COMPARE_WEAK_ORDER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "./weak_ordering.hpp"  // weak_ordering


namespace re_std
{

namespace _weak_order_cpo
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
     * @brief Declared deleted: a poison pill, so the unqualified weak_order(t,
     *        u) in the CPO finds only what argument-dependent lookup finds, not
     *        the CPO itself.
     */
    void
    weak_order() = delete;

    /**
     * @brief The CPO's first way: a weak_order(t, u) found by
     *        argument-dependent lookup, converted to weak_ordering.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return the result, as weak_ordering.
     */
    template<typename T,
             typename U>
    constexpr
    auto
    impl(
        priority<2>,
        T&& _t,
        U&& _u
    ) noexcept(noexcept(weak_ordering(weak_order(
                  static_cast<T&&>(_t), static_cast<U&&>(_u)))))
        -> decltype(weak_ordering(weak_order(
                        static_cast<T&&>(_t), static_cast<U&&>(_u))))
    {
        return weak_ordering(weak_order(
                   static_cast<T&&>(_t), static_cast<U&&>(_u)));
    }

    /**
     * @brief The CPO's second way: the built-in <=>, converted to
     *        weak_ordering.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return the result, as weak_ordering.
     */
    template<typename T,
             typename U>
    constexpr
    auto
    impl(
        priority<1>,
        T&& _t,
        U&& _u
    ) noexcept(noexcept(weak_ordering(
                  static_cast<T&&>(_t) <=> static_cast<U&&>(_u))))
        -> decltype(weak_ordering(
                        static_cast<T&&>(_t) <=> static_cast<U&&>(_u)))
    {
        return weak_ordering(
                   static_cast<T&&>(_t) <=> static_cast<U&&>(_u));
    }

}  // namespace _weak_order_cpo

namespace _weak_order_cpo_obj
{

    // weak_order_fn
    //   struct: the type of the weak_order customization point object.
    struct weak_order_fn
    {
        /**
         * @brief Orders _t and _u as weak_ordering: by a weak_order(t, u) found
         *        by argument-dependent lookup, else by <=>.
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
            noexcept(noexcept(_weak_order_cpo::impl(
                _weak_order_cpo::priority<2>{},
                static_cast<T&&>(_t),
                static_cast<U&&>(_u))))
            -> decltype(_weak_order_cpo::impl(_weak_order_cpo::priority<2>{},
                                              static_cast<T&&>(_t),
                                              static_cast<U&&>(_u)))
        {
            return _weak_order_cpo::impl(
                _weak_order_cpo::priority<2>{},
                static_cast<T&&>(_t),
                static_cast<U&&>(_u));
        }
    };

}  // namespace _weak_order_cpo_obj

inline constexpr _weak_order_cpo_obj::weak_order_fn weak_order = {};

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_COMPARE_WEAK_ORDER_HPP
