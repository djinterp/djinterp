/*******************************************************************************
* djinterp [re_std]                                             strong_order.hpp
*
* strong_order, which orders any two values of one type wholly:
*   The first of these that serves is taken:
*
*     (1) a strong_order(t, u) that argument-dependent lookup finds, made into a
*         strong_ordering if it can be;
*     (2) for floating-point numbers, IEEE 754's totalOrder, in which a NaN has
*         a place and -0 comes before +0 (floating_order.hpp);
*     (3) t <=> u, if that is a strong_ordering.
*
*   Otherwise, and for two values of different types, the call is no candidate,
* so that a program can ask whether there is an order.
*
*   BELOW C++20, where there is no <=>, (3) is for integers, enumerations and
* pointers alone. Below C++17 the values of an ordering are no constant
* expressions (strong_ordering.hpp), and so neither is this.
*
* HOW TO USE
* ----------
*   Include this header for re_std::strong_order, part of re_std's <compare>; it
* needs C++11 or later:
*
*     re_std::sort(v.begin(), v.end(), [](double _a, double _b)
*     {
*         return re_std::strong_order(_a, _b) < 0;   // NaNs and all
*     });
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
* path:      /inc/re_std/cpp/compare/strong_order.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_COMPARE_STRONG_ORDER_HPP
#define RE_STD_COMPARE_STRONG_ORDER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // decay, enable_if,
                                           // is_floating_point
#include "./floating_order.hpp"   // float_total_order
#include "./order_ways.hpp"       // order_rank, built_in_order
#include "./strong_ordering.hpp"  // strong_ordering


namespace re_std
{

namespace internal
{

namespace strong_order_fn
{

    /**
     * @brief Declared and never defined: with it here, an unqualified
     *        strong_order(t, u) finds what argument-dependent lookup finds
     *        alone, and not the object below.
     */
    void
    strong_order();

    /**
     * @brief Orders by the values' own strong_order, which argument-dependent
     *        lookup finds.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return what that gives, as a strong_ordering.
     */
    template<typename T,
             typename U>
    constexpr
    auto
    way(
        T&& _t,
        U&& _u,
        order_rank<3>
    ) RE_STD_RETURNS(
          strong_ordering(strong_order(static_cast<T&&>(_t),
                                       static_cast<U&&>(_u))))

    /**
     * @brief Orders two floating-point numbers, as IEEE 754's totalOrder does.
     *
     * @param[in] _t  the left number.
     * @param[in] _u  the right number.
     * @return less, equal or greater.
     */
    template<typename T,
             typename U>
    RE_STD_CONSTEXPR_CPP17
    typename enable_if<
        is_floating_point<typename decay<T>::type>::value,
        strong_ordering>::type
    way(
        T&& _t,
        U&& _u,
        order_rank<2>
    ) noexcept
    {
        typedef typename decay<T>::type number;

        return strong_order_of(float_total_order<number>(_t, _u));
    }

    /**
     * @brief Orders by <=>, or below C++20 two built-in values as it would.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return what that gives, as a strong_ordering.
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
          strong_ordering(built_in_order()(static_cast<T&&>(_t),
                                           static_cast<U&&>(_u))))

    // object
    //   struct: the type of re_std::strong_order.
    struct object
    {
        /**
         * @brief Orders two values of one type, the first of the ways above
         *        that serves them. Where none does, or the types differ, the
         *        call is no candidate.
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
                        order_rank<3>()))
    };

}  // strong_order_fn

}  // internal

// strong_order
//   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline constexpr internal::strong_order_fn::object strong_order =
    internal::strong_order_fn::object();
#else
static constexpr internal::strong_order_fn::object strong_order =
    internal::strong_order_fn::object();
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_STRONG_ORDER_HPP
