/*******************************************************************************
* djinterp [re_std]                            compare_strong_order_fallback.hpp
*
* compare_strong_order_fallback, which orders a type that has no <=> strongly:
*   strong_order(t, u) where that serves; and otherwise equal if t == u, less if
* t < u, and greater if neither, as a type of before C++20 would have it. That
* its == and < agree on one whole order is for the type to promise.
*
*   For two values of different types, and those that cannot be compared so, the
* call is no candidate.
*
* HOW TO USE
* ----------
*   Include this header for re_std::compare_strong_order_fallback, part of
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
* path:      /inc/re_std/cpp/compare/compare_strong_order_fallback.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_COMPARE_STRONG_ORDER_FALLBACK_HPP
#define RE_STD_COMPARE_STRONG_ORDER_FALLBACK_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if
#include "./order_ways.hpp"                // order_rank, has_equal_and_...
#include "./strong_order.hpp"              // strong_order
#include "./strong_ordering.hpp"           // strong_ordering


namespace re_std
{

namespace internal
{

namespace strong_order_fallback_fn
{

    /**
     * @brief Orders by re_std::strong_order.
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
          re_std::strong_order(static_cast<T&&>(_t),
                               static_cast<U&&>(_u)))

    /**
     * @brief Orders by == and <.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return the ordering.
     */
    template<typename T,
             typename U>
    RE_STD_CONSTEXPR_CPP17
    typename enable_if<
        has_equal_and_less<T, U>::value,
        strong_ordering>::type
    way(
        T&& _t,
        U&& _u,
        order_rank<0>
    ) noexcept(
          ( (noexcept(bool(static_cast<T&&>(_t) ==
                           static_cast<U&&>(_u)))) &&
            (noexcept(bool(static_cast<T&&>(_t) <
                           static_cast<U&&>(_u)))) ) )
    {
        return bool(static_cast<T&&>(_t) == static_cast<U&&>(_u))
                   ? strong_ordering::equal
             : bool(static_cast<T&&>(_t) < static_cast<U&&>(_u))
                   ? strong_ordering::less
                   : strong_ordering::greater;
    }

    // object
    //   struct: the type of re_std::compare_strong_order_fallback.
    struct object
    {
        /**
         * @brief Orders two values of one type, by re_std::strong_order where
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

}  // strong_order_fallback_fn

}  // internal

// compare_strong_order_fallback
//   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline constexpr internal::strong_order_fallback_fn::object
    compare_strong_order_fallback =
        internal::strong_order_fallback_fn::object();
#else
static constexpr internal::strong_order_fallback_fn::object
    compare_strong_order_fallback =
        internal::strong_order_fallback_fn::object();
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_STRONG_ORDER_FALLBACK_HPP
