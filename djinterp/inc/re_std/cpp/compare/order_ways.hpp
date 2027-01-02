/*******************************************************************************
* djinterp [re_std]                                               order_ways.hpp
*
* what strong_order, weak_order, partial_order and their fallbacks share:
*   Each of the six goes the first of several ways that serves a pair of values.
* The ways that are not one object's own are here: the comparison by <=>, and,
* where the language has none, that of the types whose < orders them wholly.
*
*   BELOW C++20 the built-in types stand in for <=>: integers, enumerations and
* pointers to objects, each of which <=> orders strongly. A class has no <=>
* there, and is ordered by a function of its own, or by a fallback.
*
* HOW TO USE
* ----------
*   Include it from a re_std header that gives an ordering; a program has no use
* for it.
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
* path:      /inc/re_std/cpp/compare/order_ways.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_COMPARE_ORDER_WAYS_HPP
#define RE_STD_COMPARE_ORDER_WAYS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../concepts/concept_traits.hpp"  // tests_as_bool
#include "../type_traits/type_traits.hpp"  // decay, enable_if, is_...,
                                           // integral_constant
#include "../utility/declval.hpp"  // declval
#include "./strong_ordering.hpp"   // strong_ordering
#include "./weak_ordering.hpp"     // weak_ordering

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    #include "./compare_three_way.hpp"  // compare_three_way
#else
    #include "../cstdint/cstdint.hpp"  // uintptr_t
#endif


namespace re_std
{

namespace internal
{

    // order_rank
    //   struct: an overload's rank: a call that passes order_rank<N>() takes
    // the highest of those that serve.
    template<int N>
    struct order_rank
        : order_rank<N - 1>
    {};

    // order_rank<0>
    //   struct: the lowest rank.
    template<>
    struct order_rank<0>
    {};

    // same_when_decayed
    //   trait: whether two values are of one type, references, const and
    // volatile aside: the six objects refuse any others.
    template<typename T,
             typename U>
    struct same_when_decayed
        : is_same<typename decay<T>::type,
                  typename decay<U>::type>
    {};

    /**
     * @brief Makes a strong ordering from a sign.
     *
     * @param[in] _sign  less than 0, 0, or more.
     * @return less, equal or greater.
     */
    RE_STD_CONSTEXPR_CPP17 RE_STD_INLINE
    strong_ordering
    strong_order_of(
        int _sign
    ) RE_STD_NOEXCEPT
    {
        return (_sign < 0)  ? strong_ordering::less
             : (_sign == 0) ? strong_ordering::equal
                            : strong_ordering::greater;
    }

    /**
     * @brief Makes a weak ordering from a sign.
     *
     * @param[in] _sign  less than 0, 0, or more.
     * @return less, equivalent or greater.
     */
    RE_STD_CONSTEXPR_CPP17 RE_STD_INLINE
    weak_ordering
    weak_order_of(
        int _sign
    ) RE_STD_NOEXCEPT
    {
        return (_sign < 0)  ? weak_ordering::less
             : (_sign == 0) ? weak_ordering::equivalent
                            : weak_ordering::greater;
    }

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

    // built_in_order
    //   type: what orders by the language's own <=>.
    typedef compare_three_way built_in_order;

#else

    // is_ordered_by_itself
    //   trait: whether <=> would order a type strongly, had the language one:
    // an integer, an enumeration, or a pointer to an object.
    template<typename Type>
    struct is_ordered_by_itself
        : integral_constant<bool,
                            ( (is_integral<Type>::value)  ||
                              (is_enum<Type>::value)      ||
                              ( (is_pointer<Type>::value) &&
                                (!is_function<typename remove_pointer<
                                      Type>::type>::value) ) )>
    {};

    // built_in_order
    //   struct: orders two built-in values as C++20's <=> does.
    struct built_in_order
    {
        /**
         * @brief Orders two integers, enumerators or pointers.
         *
         * @param[in] _t  the left value.
         * @param[in] _u  the right value.
         * @return less, equal or greater.
         */
        template<typename Type>
        RE_STD_CONSTEXPR_CPP17
        typename enable_if<( (is_ordered_by_itself<Type>::value) &&
                             (!is_pointer<Type>::value) ),
                           strong_ordering>::type
        operator()(
            const Type& _t,
            const Type& _u
        ) const RE_STD_NOEXCEPT
        {
            return strong_order_of((_t < _u) ? -1 : ((_u < _t) ? 1 : 0));
        }

        /**
         * @brief Orders two pointers by their addresses, those of different
         *        objects too, which < does not promise to.
         *
         * @param[in] _t  the left pointer.
         * @param[in] _u  the right pointer.
         * @return less, equal or greater.
         */
        template<typename Type>
        typename enable_if<( (is_ordered_by_itself<Type>::value) &&
                             (is_pointer<Type>::value) ),
                           strong_ordering>::type
        operator()(
            const Type& _t,
            const Type& _u
        ) const RE_STD_NOEXCEPT
        {
            const uintptr_t t = reinterpret_cast<uintptr_t>(_t);
            const uintptr_t u = reinterpret_cast<uintptr_t>(_u);

            return strong_order_of((t < u) ? -1 : ((u < t) ? 1 : 0));
        }
    };

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

    // has_equal_and_less
    //   trait: whether two values can be compared by == and by <, each giving
    // a condition: what a fallback needs.
    template<typename T,
             typename U,
             typename = void>
    struct has_equal_and_less
        : false_type
    {};

    // has_equal_and_less<T, U, enable_if<...>>
    //   trait: true.
    template<typename T,
             typename U>
    struct has_equal_and_less<
        T,
        U,
        typename enable_if<
            ( (tests_as_bool<decltype(re_std::declval<T>() ==
                                      re_std::declval<U>())>::value) &&
              (tests_as_bool<decltype(re_std::declval<T>() <
                                      re_std::declval<U>())>::value) )>::type>
        : true_type
    {};

    // has_equal_and_both_less
    //   trait: whether they can be compared by < the other way round as well.
    template<typename T,
             typename U,
             typename = void>
    struct has_equal_and_both_less
        : false_type
    {};

    // has_equal_and_both_less<T, U, enable_if<...>>
    //   trait: true.
    template<typename T,
             typename U>
    struct has_equal_and_both_less<
        T,
        U,
        typename enable_if<
            ( (has_equal_and_less<T, U>::value) &&
              (tests_as_bool<decltype(re_std::declval<U>() <
                                      re_std::declval<T>())>::value) )>::type>
        : true_type
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_COMPARE_ORDER_WAYS_HPP
