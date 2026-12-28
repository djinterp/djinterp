/*******************************************************************************
* djinterp [re_std]                                        optional_compares.hpp
*
* Which values an optional's comparisons take:
*   Two optionals compare by an operator where their values do, with a result
* that converts to bool; so the comparison of two that do not is no candidate,
* and does not fail inside. A trait for each of the six operators, asked only
* where the answer is needed: a value that is itself compared by these operators
* would have the question go round.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <optional> instead.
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
* path:      /inc/re_std/cpp/optional/optional_compares.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_OPTIONAL_COMPARES_HPP
#define RE_STD_OPTIONAL_COMPARES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // conjunction, is_convertible
#include "../utility/declval.hpp"          // declval
#include "./optional.hpp"                  // is_optional


namespace re_std
{

namespace internal
{

    // optional_equals
    //   trait: whether == takes a const Type and a const Other, and gives what
    // converts to bool: not here.
    template<typename Type,
             typename Other,
             typename = void>
    struct optional_equals
        : false_type
    {};

    // optional_equals<Type, Other, enable_if<...>>
    //   trait: true.
    template<typename Type,
             typename Other>
    struct optional_equals<
        Type,
        Other,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() ==
                     re_std::declval<const Other&>()),
            bool>::value>::type>
        : true_type
    {};

    // optional_differs
    //   trait: whether != takes a const Type and a const Other, and gives what
    // converts to bool: not here.
    template<typename Type,
             typename Other,
             typename = void>
    struct optional_differs
        : false_type
    {};

    // optional_differs<Type, Other, enable_if<...>>
    //   trait: true.
    template<typename Type,
             typename Other>
    struct optional_differs<
        Type,
        Other,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() !=
                     re_std::declval<const Other&>()),
            bool>::value>::type>
        : true_type
    {};

    // optional_is_less
    //   trait: whether < takes a const Type and a const Other, and gives what
    // converts to bool: not here.
    template<typename Type,
             typename Other,
             typename = void>
    struct optional_is_less
        : false_type
    {};

    // optional_is_less<Type, Other, enable_if<...>>
    //   trait: true.
    template<typename Type,
             typename Other>
    struct optional_is_less<
        Type,
        Other,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() <
                     re_std::declval<const Other&>()),
            bool>::value>::type>
        : true_type
    {};

    // optional_is_greater
    //   trait: whether > takes a const Type and a const Other, and gives what
    // converts to bool: not here.
    template<typename Type,
             typename Other,
             typename = void>
    struct optional_is_greater
        : false_type
    {};

    // optional_is_greater<Type, Other, enable_if<...>>
    //   trait: true.
    template<typename Type,
             typename Other>
    struct optional_is_greater<
        Type,
        Other,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() >
                     re_std::declval<const Other&>()),
            bool>::value>::type>
        : true_type
    {};

    // optional_is_less_or_equal
    //   trait: whether <= takes a const Type and a const Other, and gives what
    // converts to bool: not here.
    template<typename Type,
             typename Other,
             typename = void>
    struct optional_is_less_or_equal
        : false_type
    {};

    // optional_is_less_or_equal<Type, Other, enable_if<...>>
    //   trait: true.
    template<typename Type,
             typename Other>
    struct optional_is_less_or_equal<
        Type,
        Other,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() <=
                     re_std::declval<const Other&>()),
            bool>::value>::type>
        : true_type
    {};

    // optional_is_greater_or_equal
    //   trait: whether >= takes a const Type and a const Other, and gives what
    // converts to bool: not here.
    template<typename Type,
             typename Other,
             typename = void>
    struct optional_is_greater_or_equal
        : false_type
    {};

    // optional_is_greater_or_equal<Type, Other, enable_if<...>>
    //   trait: true.
    template<typename Type,
             typename Other>
    struct optional_is_greater_or_equal<
        Type,
        Other,
        typename enable_if<is_convertible<
            decltype(re_std::declval<const Type&>() >=
                     re_std::declval<const Other&>()),
            bool>::value>::type>
        : true_type
    {};

    // is_derived_optional
    //   trait: whether a type is an optional or derives from one: not here.
    template<typename Type,
             typename = void>
    struct is_derived_optional
        : false_type
    {};

    /**
     * @brief Takes an optional and what derives from one.
     *
     * @note    Declared, never defined: it appears only in unevaluated
     *          operands.
     */
    template<typename Type>
    void
    takes_derived_optional(
        const optional<Type>&
    );

    // is_derived_optional<Type, void_t<...>>
    //   trait: true.
    template<typename Type>
    struct is_derived_optional<
        Type,
        void_t<decltype(takes_derived_optional(
            re_std::declval<const Type&>()))> >
        : true_type
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_OPTIONAL_COMPARES_HPP
