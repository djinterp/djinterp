/*******************************************************************************
* re_std [type_traits]                                            is_pointer.hpp
*
* is_pointer trait header:
*   Detects whether a type, ignoring cv-qualifiers, is a pointer type.
* This includes both object pointers and function pointers, but NOT
* references, pointer-to-member, or std::nullptr_t.
*
*     is_pointer<int*>::value         -> true
*     is_pointer<const int*>::value   -> true   (pointee cv does not matter)
*     is_pointer<int* const>::value   -> true   (top-level cv stripped)
*     is_pointer<void(*)(int)>::value -> true   (function pointer)
*     is_pointer<int>::value          -> false
*     is_pointer<int&>::value         -> false  (reference is not pointer)
*     is_pointer<int Foo::*>::value   -> false  (pointer-to-member is
*                                                separate)
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_pointer and re_std::is_pointer_v, part of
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
* path:      /include/re_std/cpp/type_traits/is_pointer.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_POINTER
    ----------
2.  IS_POINTER_V (C++14+ variable)
    ------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_POINTER_HPP
#define RE_STD_TYPE_TRAITS_IS_POINTER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration
#include "./true_type.hpp"   // true_type
#include "./false_type.hpp"  // false_type
#include "./remove_cv.hpp"   // remove_cv


namespace re_std
{


//==============================================================================
// 1.  IS_POINTER
//==============================================================================

namespace internal
{

    // is_pointer_base
    //   trait: false (primary template).
    template<typename Type>
    struct is_pointer_base : false_type
    {};

    // is_pointer_base<Type*>
    //   trait: true for pointer types.
    template<typename Type>
    struct is_pointer_base<Type*> : true_type
    {};

}  // internal

// is_pointer
//   trait: true if Type (cv-stripped) is a pointer.
template<typename Type>
struct is_pointer
    : internal::is_pointer_base<typename remove_cv<Type>::type>
{};


//==============================================================================
// 2.  IS_POINTER_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_pointer_v
    //   variable: convenience for is_pointer<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_pointer_v = is_pointer<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_POINTER_HPP
