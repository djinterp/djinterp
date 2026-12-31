/*******************************************************************************
* re_std [type_traits]                              is_member_object_pointer.hpp
*
* is_member_object_pointer trait header:
*   Yields true_type if Type is a pointer to a non-function member
* (i.e. a data member); false_type otherwise. Equivalent to
* is_member_pointer && !is_member_function_pointer.
*
*     struct S { int m; void f(); };
*     is_member_object_pointer<int   S::*>::value          -> true
*     is_member_object_pointer<void (S::*)()>::value       -> false (function)
*     is_member_object_pointer<int*>::value                -> false
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_member_object_pointer and
* re_std::is_member_object_pointer_v, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_member_object_pointer.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_MEMBER_OBJECT_POINTER
    ------------------------
2.  IS_MEMBER_OBJECT_POINTER_V (C++14+ variable template)
    -----------------------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_MEMBER_OBJECT_POINTER_HPP
#define RE_STD_TYPE_TRAITS_IS_MEMBER_OBJECT_POINTER_HPP 1

// re_std
#include "../../config.hpp"                  // RE_STD_* configuration
#include "./integral_constant.hpp"           // integral_constant
#include "./is_member_pointer.hpp"           // is_member_pointer
#include "./is_member_function_pointer.hpp"  // is_member_function_pointer


namespace re_std
{


//==============================================================================
// 1.  IS_MEMBER_OBJECT_POINTER
//==============================================================================

// is_member_object_pointer
//   trait: composite (member pointer that is NOT a function pointer).
template<typename Type>
struct is_member_object_pointer
    : integral_constant<bool,
          ( is_member_pointer<Type>::value &&
            !is_member_function_pointer<Type>::value )>
{};


//==============================================================================
// 2.  IS_MEMBER_OBJECT_POINTER_V (C++14+ variable template)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_member_object_pointer_v
    //   variable: convenience for is_member_object_pointer<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_member_object_pointer_v =
        is_member_object_pointer<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_MEMBER_OBJECT_POINTER_HPP
