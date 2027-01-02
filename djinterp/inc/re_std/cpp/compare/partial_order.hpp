/*******************************************************************************
* djinterp [re_std]                                            partial_order.hpp
*
* partial_order, which orders two values of one type as far as they can be:
*   The first of these that serves is taken:
*
*     (1) a partial_order(t, u) that argument-dependent lookup finds, made into
*         a partial_ordering if it can be;
*     (2) t <=> u, whichever ordering that is: for a floating-point number
*         beside a NaN, unordered;
*     (3) weak_order(t, u).
*
*   Otherwise, and for two values of different types, the call is no candidate.
*
*   BELOW C++20, where there is no <=>, (2) is for integers, enumerations and
* pointers alone; there floating-point numbers are compared by <, > and ==, for
* the same result. Below C++17 the values of an ordering are no constant
* expressions (partial_ordering.hpp), and so neither is this.
*
* HOW TO USE
* ----------
*   Include this header for re_std::partial_order, part of re_std's <compare>;
* it needs C++11 or later.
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
* path:      /inc/re_std/cpp/compare/partial_order.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_COMPARE_PARTIAL_ORDER_HPP
#define RE_STD_COMPARE_PARTIAL_ORDER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // decay, enable_if,
                                           // is_floating_point
#include "./order_ways.hpp"        // order_rank, built_in_order
#include "./partial_ordering.hpp"  // partial_ordering
#include "./weak_order.hpp"        // weak_order


namespace re_std
{

namespace internal
{

namespace partial_order_fn
{

    /**
     * @brief Declared and never defined: with it here, an unqualified
     *        partial_order(t, u) finds what argument-dependent lookup finds
     *        alone, and not the object below.
     */
    void
    partial_order();

    /**
     * @brief Orders by the values' own partial_order, which argument-dependent
     *        lookup finds.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return what that gives, as a partial_ordering.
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
          partial_ordering(partial_order(static_cast<T&&>(_t),
                                         static_cast<U&&>(_u))))

#if !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders two floating-point numbers as <=> would.
     *
     * @param[in] _t  the left number.
     * @param[in] _u  the right number.
     * @return less, equivalent or greater, or unordered beside a NaN.
     */
    template<typename T,
             typename U>
    RE_STD_CONSTEXPR_CPP17
    typename enable_if<
        is_floating_point<typename decay<T>::type>::value,
        partial_ordering>::type
    way(
        T&& _t,
        U&& _u,
        order_rank<2>
    ) noexcept
    {
        return (_t < _u)  ? partial_ordering::less
             : (_t > _u)  ? partial_ordering::greater
             : (_t == _u) ? partial_ordering::equivalent
                          : partial_ordering::unordered;
    }

#endif  // !RE_STD_LANG_IS_CPP20_OR_HIGHER

    /**
     * @brief Orders by <=>, or below C++20 two built-in values as it would.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return what that gives, as a partial_ordering.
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
          partial_ordering(built_in_order()(static_cast<T&&>(_t),
                                            static_cast<U&&>(_u))))

    /**
     * @brief Orders by re_std::weak_order, which says as much or more.
     *
     * @param[in] _t  the left value, forwarded.
     * @param[in] _u  the right value, forwarded.
     * @return what that gives, as a partial_ordering.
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
          partial_ordering(re_std::weak_order(static_cast<T&&>(_t),
                                              static_cast<U&&>(_u))))

    // object
    //   struct: the type of re_std::partial_order.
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

}  // partial_order_fn

}  // internal

// partial_order
//   constant: the object itself.
#if RE_STD_LANG_IS_CPP17_OR_HIGHER
inline constexpr internal::partial_order_fn::object partial_order =
    internal::partial_order_fn::object();
#else
static constexpr internal::partial_order_fn::object partial_order =
    internal::partial_order_fn::object();
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_PARTIAL_ORDER_HPP
