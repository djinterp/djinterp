/*******************************************************************************
* re_std [type_traits]                                 is_copy_constructible.hpp
*
* is_copy_constructible trait header:
*   Equivalent to is_constructible<Type, Type const&>. Yields true_type
* if Type can be constructed from a const lvalue reference to itself.
*
*     is_copy_constructible<int>::value           -> true
*     struct A { A(const A&) = delete; };
*     is_copy_constructible<A>::value             -> false
*
* HOW TO USE
* ----------
*   Include this header for re_std::is_copy_constructible and
* re_std::is_copy_constructible_v, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/is_copy_constructible.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  IS_COPY_CONSTRUCTIBLE
    ---------------------
2.  IS_COPY_CONSTRUCTIBLE_V
    -----------------------
*/

#ifndef RE_STD_TYPE_TRAITS_IS_COPY_CONSTRUCTIBLE_HPP
#define RE_STD_TYPE_TRAITS_IS_COPY_CONSTRUCTIBLE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_HAS_VARIADIC_TEMPLATES

// re_std
#include "./integral_constant.hpp"     // integral_constant
#include "./is_constructible.hpp"      // is_constructible
#include "./add_const.hpp"             // add_const
#include "./add_lvalue_reference.hpp"  // add_lvalue_reference


namespace re_std
{


//==============================================================================
// 1.  IS_COPY_CONSTRUCTIBLE
//==============================================================================

// is_copy_constructible
//   trait: whether a Type can be built from a const lvalue of its own type.
template<typename Type>
struct is_copy_constructible
    : integral_constant<bool,
          is_constructible<
              Type,
              typename add_lvalue_reference<
                  typename add_const<Type>::type
              >::type
          >::value>
{};


//==============================================================================
// 2.  IS_COPY_CONSTRUCTIBLE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

    template<typename Type>
    RE_STD_CONSTEXPR bool is_copy_constructible_v =
        is_copy_constructible<Type>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_HAS_VARIADIC_TEMPLATES


#endif  // RE_STD_TYPE_TRAITS_IS_COPY_CONSTRUCTIBLE_HPP
