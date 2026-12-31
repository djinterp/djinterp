/*******************************************************************************
* re_std [type_traits]                                     is_floating_point.hpp
*
* is_floating_point trait header:
*   Detects whether a type, ignoring cv-qualifiers, is one of the
* standard floating-point types: float, double, long double.
*
*     is_floating_point<float>::value        -> true
*     is_floating_point<double>::value       -> true
*     is_floating_point<long double>::value  -> true
*     is_floating_point<const double>::value -> true   (cv stripped)
*     is_floating_point<int>::value          -> false
*
*   Note: extended floating-point types from C++23 (std::float16_t et
* al.) are not specialized here. They can be added behind a tier guard
* when the host compiler supports them.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_floating_point and
* re_std::is_floating_point_v, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_floating_point.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_FLOATING_POINT
    -----------------
2.  IS_FLOATING_POINT_V (C++14+ variable)
    -------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_FLOATING_POINT_HPP
#define RE_STD_TYPE_TRAITS_IS_FLOATING_POINT_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./true_type.hpp"   // true_type
#include "./false_type.hpp"  // false_type
#include "./remove_cv.hpp"   // remove_cv


namespace re_std
{


//==============================================================================
// 1.  IS_FLOATING_POINT
//==============================================================================

namespace internal
{

    // is_floating_point_base
    //   trait: false (primary template).
    template<typename Type>
    struct is_floating_point_base : false_type
    {};

    // is_floating_point_base<float>
    //   trait: float is a floating-point type.
    template<>
    struct is_floating_point_base<float> : true_type {};

    // is_floating_point_base<double>
    //   trait: double is a floating-point type.
    template<>
    struct is_floating_point_base<double> : true_type {};

    // is_floating_point_base<long double>
    //   trait: long double is a floating-point type.
    template<>
    struct is_floating_point_base<long double> : true_type {};

}  // internal

// is_floating_point
//   trait: true if Type is a standard floating-point type (cv-stripped).
template<typename Type>
struct is_floating_point
    : internal::is_floating_point_base<typename remove_cv<Type>::type>
{};


//==============================================================================
// 2.  IS_FLOATING_POINT_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_floating_point_v
    //   variable: convenience for is_floating_point<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_floating_point_v = is_floating_point<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_FLOATING_POINT_HPP
