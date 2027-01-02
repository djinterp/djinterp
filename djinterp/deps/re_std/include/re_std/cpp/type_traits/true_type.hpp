/*******************************************************************************
* re_std [type_traits]                                             true_type.hpp
*
* true_type typedef header:
*   Provides the true_type typedef as integral_constant<bool, true>. Used
* as a base class for boolean traits that report true.
*
* HOW TO USE
* ----------
*   Include this header for re_std::true_type, part of re_std's <type_traits>.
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
* path:      /include/re_std/cpp/type_traits/true_type.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.28
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TRUE_TYPE
    ---------
*/

#ifndef RE_STD_TYPE_TRAITS_TRUE_TYPE_HPP
#define RE_STD_TYPE_TRAITS_TRUE_TYPE_HPP 1

// re_std
#include "../../config.hpp"         // RE_STD_* configuration
#include "./integral_constant.hpp"  // integral_constant


namespace re_std
{


//==============================================================================
// 1.  TRUE_TYPE
//==============================================================================

// true_type
//   typedef: integral_constant<bool, true>. Base class for boolean traits
// that report true.
typedef integral_constant<bool, true> true_type;

}  // re_std


#endif  // RE_STD_TYPE_TRAITS_TRUE_TYPE_HPP
