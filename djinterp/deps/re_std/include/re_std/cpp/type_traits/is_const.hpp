/*******************************************************************************
* re_std [type_traits]                                              is_const.hpp
*
* is_const trait header:
*   Detects whether a type has a top-level const qualifier. Note that
* references are never const-qualified at the top level (the referent
* may be).
*
*     is_const<const int>::value       -> true
*     is_const<int>::value             -> false
*     is_const<int* const>::value      -> true   (pointer is const)
*     is_const<const int*>::value      -> false  (pointee is const, not
*                                                pointer)
*     is_const<const int&>::value      -> false  (references are never
*                                                const at top level)
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_const and re_std::is_const_v, part of
* re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_const.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_CONST
    --------
2.  IS_CONST_V (C++14+ variable)
    ----------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_CONST_HPP
#define RE_STD_TYPE_TRAITS_IS_CONST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./true_type.hpp"   // true_type
#include "./false_type.hpp"  // false_type


namespace re_std
{


//==============================================================================
// 1.  IS_CONST
//==============================================================================

// is_const
//   trait: false (primary template).
template<typename Type>
struct is_const : false_type
{};

// is_const<const Type>
//   trait: true for top-level const-qualified types.
template<typename Type>
struct is_const<const Type> : true_type
{};


//==============================================================================
// 2.  IS_CONST_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_const_v
    //   variable: convenience for is_const<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_const_v = is_const<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_CONST_HPP
