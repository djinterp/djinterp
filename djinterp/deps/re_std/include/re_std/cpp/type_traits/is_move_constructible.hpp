/*******************************************************************************
* re_std [type_traits]                                 is_move_constructible.hpp
*
* is_move_constructible trait header:
*   Equivalent to is_constructible<Type, Type&&>. Yields true_type if
* Type can be constructed from an rvalue reference to itself.
*
*     is_move_constructible<int>::value           -> true
*     struct A { A(A&&) = default; };
*     is_move_constructible<A>::value             -> true
*
*   PORTABILITY:
*   Requires rvalue references (C++11+). Already required by the
* underlying is_constructible's variadic-template gate.
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_move_constructible and
* re_std::is_move_constructible_v, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_move_constructible.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_MOVE_CONSTRUCTIBLE
    ---------------------
2.  IS_MOVE_CONSTRUCTIBLE_V
    -----------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_MOVE_CONSTRUCTIBLE_HPP
#define RE_STD_TYPE_TRAITS_IS_MOVE_CONSTRUCTIBLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// re_std
#include "./integral_constant.hpp"     // integral_constant
#include "./is_constructible.hpp"      // is_constructible
#include "./add_rvalue_reference.hpp"  // add_rvalue_reference


namespace re_std
{


//==============================================================================
// 1.  IS_MOVE_CONSTRUCTIBLE
//==============================================================================

// is_move_constructible
//   trait: whether a Type can be built from an rvalue of its own type.
template<typename Type>
struct is_move_constructible
    : integral_constant<bool,
          is_constructible<
              Type,
              typename add_rvalue_reference<Type>::type
          >::value>
{};


//==============================================================================
// 2.  IS_MOVE_CONSTRUCTIBLE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    template<typename Type>
    RE_STD_CONSTEXPR bool is_move_constructible_v =
        is_move_constructible<Type>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


#endif  // RE_STD_TYPE_TRAITS_IS_MOVE_CONSTRUCTIBLE_HPP
