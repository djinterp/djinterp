/*******************************************************************************
* re_std [type_traits]                              is_default_constructible.hpp
*
* is_default_constructible trait header:
*   Equivalent to is_constructible<Type>. Yields true_type if Type is
* default-constructible (i.e. `Type t;` is well-formed), false_type
* otherwise.
*
*     is_default_constructible<int>::value     -> true
*     struct A { A() = delete; };
*     is_default_constructible<A>::value       -> false
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_default_constructible and
* re_std::is_default_constructible_v, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_default_constructible.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_DEFAULT_CONSTRUCTIBLE
    ------------------------
2.  IS_DEFAULT_CONSTRUCTIBLE_V (C++14+ variable template)
    -----------------------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_DEFAULT_CONSTRUCTIBLE_HPP
#define RE_STD_TYPE_TRAITS_IS_DEFAULT_CONSTRUCTIBLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// gate: depends on is_constructible
#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// re_std
#include "./integral_constant.hpp"  // integral_constant
#include "./is_constructible.hpp"   // is_constructible


namespace re_std
{


//==============================================================================
// 1.  IS_DEFAULT_CONSTRUCTIBLE
//==============================================================================

// is_default_constructible
//   trait: whether a Type can be built with no argument.
template<typename Type>
struct is_default_constructible
    : integral_constant<bool, is_constructible<Type>::value>
{};


//==============================================================================
// 2.  IS_DEFAULT_CONSTRUCTIBLE_V (C++14+ variable template)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    template<typename Type>
    RE_STD_CONSTEXPR bool is_default_constructible_v =
        is_default_constructible<Type>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


#endif  // RE_STD_TYPE_TRAITS_IS_DEFAULT_CONSTRUCTIBLE_HPP
