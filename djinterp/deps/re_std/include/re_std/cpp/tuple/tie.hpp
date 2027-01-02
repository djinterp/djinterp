/*******************************************************************************
* re_std [tuple]                                                         tie.hpp
*
* tie factory header:
*   Creates a tuple of lvalue references to its arguments. Used
* primarily to destructure a tuple into existing variables:
*
*     int a, b;
*     tie(a, b) = make_tuple(42, 17);
*     // now a == 42, b == 17
*
*   tie can also collaborate with the re_std::ignore object to skip
* elements:
*
*     int a, c;
*     tie(a, ignore, c) = some_3_tuple;
*     // middle element discarded
*
*   PORTABILITY:
*   Requires variadic templates and rvalue references (C++11+).
*
* HOW TO USE
* ----------
*   Include this header for re_std::tie, part of re_std's <tuple>.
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
* path:      /include/re_std/cpp/tuple/tie.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.04.30
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TIE
    ---
*/

#ifndef RE_STD_TUPLE_TIE_HPP
#define RE_STD_TUPLE_TIE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_VARIADIC_TEMPLATES &&                            \
      RE_STD_LANG_HAS_RVALUE_REFERENCES )

// re_std
#include "./tuple.hpp"  // tuple


namespace re_std
{


//==============================================================================
// 1.  TIE
//==============================================================================

/**
 * @brief Makes a tuple of lvalue references to the arguments (constexpr from
 *        C++14).
 *
 * @param[in,out] _args  the objects.
 * @return a tuple<Types&...>.
 */
template<typename... Types>
RE_STD_CONSTEXPR
tuple<Types&...>
tie(
    Types&... _args
) RE_STD_NOEXCEPT
{
    return tuple<Types&...>(_args...);
}

}  // re_std

#endif  // variadic templates && rvalue references


#endif  // RE_STD_TUPLE_TIE_HPP
