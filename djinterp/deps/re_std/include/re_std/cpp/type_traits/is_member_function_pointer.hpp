/*******************************************************************************
* re_std [type_traits]                            is_member_function_pointer.hpp
*
* is_member_function_pointer trait header:
*   Yields true_type if Type (after cv-stripping) is a pointer to a
* member function; false_type otherwise. Distinguished from
* is_member_object_pointer by checking whether the pointee type is a
* function type.
*
*     struct S { void f(); int g(int); };
*     is_member_function_pointer<void (S::*)()>::value     -> true
*     is_member_function_pointer<int  (S::*)(int)>::value  -> true
*     is_member_function_pointer<int   S::*>::value        -> false (object)
*     is_member_function_pointer<int*>::value              -> false
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_member_function_pointer and
* re_std::is_member_function_pointer_v, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_member_function_pointer.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_MEMBER_FUNCTION_POINTER
    --------------------------
2.  IS_MEMBER_FUNCTION_POINTER_V (C++14+ variable template)
    -------------------------------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_MEMBER_FUNCTION_POINTER_HPP
#define RE_STD_TYPE_TRAITS_IS_MEMBER_FUNCTION_POINTER_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./true_type.hpp"          // true_type
#include "./false_type.hpp"         // false_type
#include "./is_function.hpp"        // is_function
#include "./integral_constant.hpp"  // integral_constant
#include "./remove_cv.hpp"          // remove_cv


namespace re_std
{


//==============================================================================
// 1.  IS_MEMBER_FUNCTION_POINTER
//==============================================================================

namespace internal
{

    // is_mem_fn_ptr_base
    //   trait: detects T C::* and forwards is_function on T.
    template<typename Type>
    struct is_mem_fn_ptr_base : false_type
    {};

    // is_mem_fn_ptr_base<Type Class::*>
    //   trait: a pointer to member of Class is a pointer to member function
    // when its Type is a function type.
    template<typename Type,
             typename Class>
    struct is_mem_fn_ptr_base<Type Class::*>
        : integral_constant<bool, is_function<Type>::value>
    {};

}  // internal

// is_member_function_pointer
//   trait: true if Type is a pointer-to-member-function (cv-stripped).
template<typename Type>
struct is_member_function_pointer
    : internal::is_mem_fn_ptr_base<typename remove_cv<Type>::type>
{};


//==============================================================================
// 2.  IS_MEMBER_FUNCTION_POINTER_V (C++14+ variable template)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    // is_member_function_pointer_v
    //   variable: convenience for is_member_function_pointer<Type>::value.
    template<typename Type>
    RE_STD_CONSTEXPR bool is_member_function_pointer_v =
        is_member_function_pointer<Type>::value;

#endif  // RE_STD_LANG_HAS_VARIABLE_TEMPLATES

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_IS_MEMBER_FUNCTION_POINTER_HPP
