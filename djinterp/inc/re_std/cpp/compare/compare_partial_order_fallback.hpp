/*******************************************************************************
* djinterp [re_std]                           compare_partial_order_fallback.hpp
*
* compare_partial_order_fallback, which orders a type that has no <=> as far as
* it can be:
*   partial_order(t, u) where that serves; and otherwise equivalent if t == u,
* less if t < u, greater if u < t, and unordered if none of them, as a type of
* before C++20 would have it.
*
*   For two values of different types, and those that cannot be compared so, the
* call is no candidate.
*
* HOW TO USE
* ----------
*   Include this header for re_std::compare_partial_order_fallback, part of
* re_std's <compare>; it needs C++11 or later.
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
* requires:  C++11 <--> C++26
* path:      /inc/re_std/cpp/compare/compare_partial_order_fallback.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_COMPARE_PARTIAL_ORDER_FALLBACK_HPP
#define RE_STD_COMPARE_PARTIAL_ORDER_FALLBACK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if
#include "./order_ways.hpp"                // order_rank, has_equal_and_...
#include "./partial_order.hpp"             // partial_order
#include "./partial_ordering.hpp"          // partial_ordering


namespace re_std
{

namespace internal
{

namespace partial_order_fallback_fn
{

    /**
     * @brief Orders by re_std::partial_order.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return the ordering.
     */
    template<typename T,
             typename U>
    constexpr
    auto
    way(
        T&& _t,
        U&& _u,
        order_rank<1>
    ) RE_STD_RETURNS(
          re_std::partial_order(static_cast<T&&>(_t),
                                static_cast<U&&>(_u)))

    /**
     * @brief Orders by == and <, the latter both ways round.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return the ordering.
     */
    template<typename T,
             typename U>
    RE_STD_CONSTEXPR_CPP17
    typename enable_if<
        has_equal_and_both_less<T, U>::value,
        partial_ordering>::type
    way(
        T&& _t,
        U&& _u,
        order_rank<0>
    ) noexcept(
          ( (noexcept(bool(static_cast<T&&>(_t) ==
                           static_cast<U&&>(_u))))  &&
            (noexcept(bool(static_cast<T&&>(_t) <
                           static_cast<U&&>(_u))))  &&
            (noexcept(bool(static_cast<U&&>(_u) <
                           static_cast<T&&>(_t)))) ) )
    {
        return bool(static_cast<T&&>(_t) == static_cast<U&&>(_u))
                   ? partial_ordering::equivalent
             : bool(static_cast<T&&>(_t) < static_cast<U&&>(_u))
                   ? partial_ordering::less
             : bool(static_cast<U&&>(_u) < static_cast<T&&>(_t))
                   ? partial_ordering::greater
                   : partial_ordering::unordered;
    }

    // object
    //   struct: the type of re_std::compare_partial_order_fallback.
    struct object
    {
        /**
         * @brief Orders two values of one type, by re_std::partial_order where
         *        that serves them. Where neither way does, or the types differ,
         *        the call is no candidate.
         *
         * @param[in] _t  the left value, forwarded.
         * @param[in] _u  the right value, forwarded.
         * @return the ordering.
         */
        template<typename T,
                 typename U,
                 typename = typename enable_if<
                     same_when_decayed<T, U>::value>::type>
        constexpr
        auto operator()(
            T&& _t,
            U&& _u
        ) const RE_STD_RETURNS(
                    way(static_cast<T&&>(_t),
                        static_cast<U&&>(_u),
                        order_rank<1>()))
    };

}  // partial_order_fallback_fn

}  // internal

// compare_partial_order_fallback
//   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline constexpr internal::partial_order_fallback_fn::object
    compare_partial_order_fallback =
        internal::partial_order_fallback_fn::object();
#else
static constexpr internal::partial_order_fallback_fn::object
    compare_partial_order_fallback =
        internal::partial_order_fallback_fn::object();
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_PARTIAL_ORDER_FALLBACK_HPP
