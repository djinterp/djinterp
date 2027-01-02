/*******************************************************************************
* djinterp [re_std]                                               weak_order.hpp
*
* weak_order, which orders any two values of one type, equivalent ones together:
*   The first of these that serves is taken:
*
*     (1) a weak_order(t, u) that argument-dependent lookup finds, made into a
*         weak_ordering if it can be;
*     (2) for floating-point numbers, their own order with both zeros in one
*         place, the NaNs with a minus sign before all, and the others after all
*         (floating_order.hpp);
*     (3) t <=> u, if that is a weak_ordering or a strong_ordering;
*     (4) strong_order(t, u).
*
*   Otherwise, and for two values of different types, the call is no candidate.
*
*   BELOW C++20, where there is no <=>, (3) is for integers, enumerations and
* pointers alone. Below C++17 the values of an ordering are no constant
* expressions (weak_ordering.hpp), and so neither is this.
*
* HOW TO USE
* ----------
*   Include this header for re_std::weak_order, part of re_std's <compare>; it
* needs C++11 or later:
*
*     re_std::weak_order(-0.0, 0.0) == 0   // and strong_order's is < 0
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
* path:      /inc/re_std/cpp/compare/weak_order.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_COMPARE_WEAK_ORDER_HPP
#define RE_STD_COMPARE_WEAK_ORDER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // decay, enable_if,
                                           // is_floating_point
#include "./floating_order.hpp"  // float_weak_order
#include "./order_ways.hpp"      // order_rank, built_in_order
#include "./strong_order.hpp"    // strong_order
#include "./weak_ordering.hpp"   // weak_ordering


namespace re_std
{

namespace internal
{

namespace weak_order_fn
{

    /**
     * @brief Declared and never defined: with it here, an unqualified
     *        weak_order(t, u) finds what argument-dependent lookup finds
     *        alone, and not the object below.
     */
    void
    weak_order();

    /**
     * @brief Orders by the values' own weak_order, which argument-dependent
     *        lookup finds.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return what that gives, as a weak_ordering.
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
          weak_ordering(weak_order(static_cast<T&&>(_t),
                                   static_cast<U&&>(_u))))

    /**
     * @brief Orders two floating-point numbers, both zeros in one place
     *        and all the NaNs of one sign.
     *
     * @param[in] _t  the left number.
     * @param[in] _u  the right number.
     * @return less, equivalent or greater.
     */
    template<typename T,
             typename U>
    RE_STD_CONSTEXPR_CPP17
    typename enable_if<
        is_floating_point<typename decay<T>::type>::value,
        weak_ordering>::type
    way(
        T&& _t,
        U&& _u,
        order_rank<2>
    ) noexcept
    {
        typedef typename decay<T>::type number;

        return weak_order_of(float_weak_order<number>(_t, _u));
    }

    /**
     * @brief Orders by <=>, or below C++20 two built-in values as it would.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return what that gives, as a weak_ordering.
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
          weak_ordering(built_in_order()(static_cast<T&&>(_t),
                                         static_cast<U&&>(_u))))

    /**
     * @brief Orders by re_std::strong_order, which says as much or more.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return what that gives, as a weak_ordering.
     */
    template<typename T,
             typename U>
    constexpr
    auto
    way(
        T&& _t,
        U&& _u,
        order_rank<0>
    ) RE_STD_RETURNS(
          weak_ordering(re_std::strong_order(static_cast<T&&>(_t),
                                             static_cast<U&&>(_u))))

    // object
    //   struct: the type of re_std::weak_order.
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

}  // weak_order_fn

}  // internal

// weak_order
//   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline constexpr internal::weak_order_fn::object weak_order =
    internal::weak_order_fn::object();
#else
static constexpr internal::weak_order_fn::object weak_order =
    internal::weak_order_fn::object();
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_WEAK_ORDER_HPP
