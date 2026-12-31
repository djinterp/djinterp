/*******************************************************************************
* re_std [ratio]                                                 ratio_equal.hpp
*
* ratio_equal header:
*   ratio_equal<R1, R2> is true_type iff the two ratios denote the
* same rational.
*
*   This is a MEMBER COMPARISON, not a cross-multiplication, and that
* is only correct because ratio normalises at definition: num and den
* are always the reduced form with a positive denominator, so equal
* rationals are the same type. ratio_equal<ratio<1,2>, ratio<2,4>> is
* true because ratio<2,4>::num is 1 and ::den is 2 - there is nothing
* left to reduce.
*
*   It costs no multiplication, so it cannot overflow.
*
*   PORTABILITY:
*   C++11 in std. The _v spelling is C++17 in std; re_std exposes it
* from C++14, where variable templates arrive.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ratio_equal and re_std::ratio_equal_v, part
* of re_std's <ratio>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ratio/ratio_equal.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RATIO_EQUAL
    -----------
2.  RATIO_EQUAL_V (C++14+ variable)
    -------------------------------
*/

#ifndef RE_STD_RATIO_EQUAL_HPP
#define RE_STD_RATIO_EQUAL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./ratio.hpp"                           // ratio
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../type_traits/true_type.hpp"          // true_type
#include "../type_traits/false_type.hpp"         // false_type


namespace re_std
{


//==============================================================================
// 1.  RATIO_EQUAL
//==============================================================================

// ratio_equal
//   trait: whether two ratios denote the same rational.
template<typename R1,
         typename R2>
struct ratio_equal
    : integral_constant<bool,
        ( R1::num == R2::num && R1::den == R2::den )>
{};


//==============================================================================
// 2.  RATIO_EQUAL_V (C++14+ variable)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename R1,
         typename R2>
RE_STD_CONSTEXPR bool ratio_equal_v = ratio_equal<R1, R2>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RATIO_EQUAL_HPP
