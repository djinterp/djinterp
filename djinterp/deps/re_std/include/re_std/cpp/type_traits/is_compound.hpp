/*******************************************************************************
* re_std [type_traits]                                           is_compound.hpp
*
* is_compound trait header:
*   Yields true_type if Type is a compound type, false_type otherwise.
* A compound type is any type that is NOT fundamental: arrays, functions,
* pointers, references, classes, unions, enumerations, and pointers-to-
* members. Equivalent to !is_fundamental.
*
*     is_compound<int>::value         -> false  (fundamental)
*     is_compound<int*>::value        -> true   (pointer)
*     is_compound<int[5]>::value      -> true   (array)
*     is_compound<int&>::value        -> true   (reference)
*     is_compound<void()>::value      -> true   (function)
*     is_compound<S>::value           -> true   (class)
*     is_compound<E>::value           -> true   (enum, when intrinsic available)
*     is_compound<void>::value        -> false  (fundamental)
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_compound and re_std::is_compound_v, part
* of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_compound.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_COMPOUND
    -----------
2.  IS_COMPOUND_V (C++14+ variable template)
    ----------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_COMPOUND_HPP
#define RE_STD_TYPE_TRAITS_IS_COMPOUND_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./integral_constant.hpp"  // integral_constant
#include "./is_fundamental.hpp"     // is_fundamental


namespace re_std
{


//==============================================================================
// 1.  IS_COMPOUND
//==============================================================================

// is_compound
//   trait: !is_fundamental.
template<typename Type>
struct is_compound
    : integral_constant<bool, !is_fundamental<Type>::value>
{};


//==============================================================================
// 2.  IS_COMPOUND_V (C++14+ variable template)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_compound_v
    //   variable: convenience for is_compound<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_compound_v = is_compound<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_COMPOUND_HPP
