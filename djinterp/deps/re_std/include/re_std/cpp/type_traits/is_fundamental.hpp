/*******************************************************************************
* re_std [type_traits]                                        is_fundamental.hpp
*
* is_fundamental trait header:
*   Composite trait. Detects whether a type, ignoring cv-qualifiers, is
* a fundamental type. Fundamental types are: arithmetic types (integral
* + floating-point), void, and (on C++11+) std::nullptr_t.
*
*     is_fundamental<int>::value          -> true
*     is_fundamental<double>::value       -> true
*     is_fundamental<void>::value         -> true
*     is_fundamental<bool>::value         -> true
*     is_fundamental<int*>::value         -> false
*     is_fundamental<int&>::value         -> false
*     is_fundamental<std::nullptr_t>::value -> true   (C++11+)
*
*   PORTABILITY:
*   On C++98/03, std::nullptr_t does not exist; the trait reports based
* on arithmetic + void only. On C++11+, nullptr_t is also recognized.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_fundamental and re_std::is_fundamental_v,
* part of re_std's <type_traits>.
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
* requires:  C++98 <--> C++26
* path:      /include/re_std/cpp/type_traits/is_fundamental.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_FUNDAMENTAL
    --------------
2.  IS_FUNDAMENTAL_V (C++14+ variable)
    ----------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_FUNDAMENTAL_HPP
#define RE_STD_TYPE_TRAITS_IS_FUNDAMENTAL_HPP 1

// std
//
#include <cstddef>  // nullptr_t
// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./integral_constant.hpp"  // integral_constant
#include "./is_arithmetic.hpp"      // is_arithmetic
#include "./is_void.hpp"            // is_void
#include "./is_same.hpp"            // is_same
#include "./remove_cv.hpp"          // remove_cv


namespace re_std
{


//==============================================================================
// 1.  IS_FUNDAMENTAL
//==============================================================================

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

    // is_fundamental
    //   trait: true if Type is arithmetic, void, or std::nullptr_t.
    template<typename Type>
    struct is_fundamental
        : integral_constant<bool,
            ( is_arithmetic<Type>::value  ||
              is_void<Type>::value        ||
              is_same<typename remove_cv<Type>::type,
                      std::nullptr_t>::value )>
    {};

#else  // C++98/03 - no std::nullptr_t

    // is_fundamental
    //   trait: true if Type is arithmetic or void (C++98/03 has no
    // nullptr_t).
    template<typename Type>
    struct is_fundamental
        : integral_constant<bool,
            ( is_arithmetic<Type>::value ||
              is_void<Type>::value )>
    {};

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


//==============================================================================
// 2.  IS_FUNDAMENTAL_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_fundamental_v
    //   variable: convenience for is_fundamental<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_fundamental_v = is_fundamental<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_FUNDAMENTAL_HPP
