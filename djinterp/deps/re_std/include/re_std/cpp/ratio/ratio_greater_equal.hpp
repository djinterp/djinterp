/*******************************************************************************
* re_std [ratio]                                         ratio_greater_equal.hpp
*
* ratio_greater_equal header:
*   R1 >= R2, i.e. not R1 < R2.
*
*   Defined in terms of ratio_less rather than independently, so
* all four orderings share one overflow-free comparison and cannot
* drift apart.
*
*   PORTABILITY:
*   C++11 in std; the _v spelling is C++17 in std and C++14 here.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ratio_greater_equal and
* re_std::ratio_greater_equal_v, part of re_std's <ratio>; it needs C++11 or
* later.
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
* path:      /include/re_std/cpp/ratio/ratio_greater_equal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RATIO_GREATER_EQUAL
    -------------------
2.  RATIO_GREATER_EQUAL_V (C++14+ variable)
    ---------------------------------------
*/

#ifndef RE_STD_RATIO_GREATER_EQUAL_HPP
#define RE_STD_RATIO_GREATER_EQUAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./ratio.hpp"                           // ratio
#include "./ratio_less.hpp"                      // ratio_less
#include "../type_traits/integral_constant.hpp"  // integral_constant


namespace re_std
{


//==============================================================================
// 1.  RATIO_GREATER_EQUAL
//==============================================================================

// ratio_greater_equal
//   trait: R1 >= R2, i.e. not R1 < R2.
template<typename R1,
         typename R2>
struct ratio_greater_equal
    : integral_constant<bool, !ratio_less<R1, R2>::value>
{};


//==============================================================================
// 2.  RATIO_GREATER_EQUAL_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename R1,
         typename R2>
RE_STD_CONSTEXPR bool ratio_greater_equal_v = ratio_greater_equal<R1, R2>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RATIO_GREATER_EQUAL_HPP
