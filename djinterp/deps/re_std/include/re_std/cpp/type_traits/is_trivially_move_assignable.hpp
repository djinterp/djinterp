/*******************************************************************************
* re_std [type_traits]                          is_trivially_move_assignable.hpp
*
* is_trivially_move_assignable trait header:
*   Equivalent to is_trivially_assignable<Type&, Type&&>.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_trivially_move_assignable and
* re_std::is_trivially_move_assignable_v, part of re_std's <type_traits>; it
* needs C++11 or later.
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
* path:      /include/re_std/cpp/type_traits/is_trivially_move_assignable.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_TRIVIALLY_MOVE_ASSIGNABLE
    ----------------------------
2.  IS_TRIVIALLY_MOVE_ASSIGNABLE_V
    ------------------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_TRIVIALLY_MOVE_ASSIGNABLE_HPP
#define RE_STD_TYPE_TRAITS_IS_TRIVIALLY_MOVE_ASSIGNABLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./integral_constant.hpp"        // integral_constant
#include "./is_trivially_assignable.hpp"  // is_trivially_assignable
#include "./add_lvalue_reference.hpp"     // add_lvalue_reference
#include "./add_rvalue_reference.hpp"     // add_rvalue_reference


namespace re_std
{


//==============================================================================
// 1.  IS_TRIVIALLY_MOVE_ASSIGNABLE
//==============================================================================

// is_trivially_move_assignable
//   trait: whether assigning a Type from an rvalue of its own type is trivial.
template<typename Type>
struct is_trivially_move_assignable
    : integral_constant<bool,
          is_trivially_assignable<
              typename add_lvalue_reference<Type>::type,
              typename add_rvalue_reference<Type>::type
          >::value>
{};


//==============================================================================
// 2.  IS_TRIVIALLY_MOVE_ASSIGNABLE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    template<typename Type>
    RE_STD_CONSTEXPR bool is_trivially_move_assignable_v =
        is_trivially_move_assignable<Type>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_TYPE_TRAITS_IS_TRIVIALLY_MOVE_ASSIGNABLE_HPP
