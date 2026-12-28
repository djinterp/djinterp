/*******************************************************************************
* djinterp [re_std]                                             made_by_call.hpp
*
* made_by_call:
*   A tag of the constructors that make a value of what a call gives, for
* transform of re_std's optional and expected: from C++17 on the value is what
* the function returns, and is not moved.
*
* HOW TO USE
* ----------
*   Internal to re_std: include re_std's <optional> or <expected> instead.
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
* path:      /inc/re_std/cpp/utility/made_by_call.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_UTILITY_MADE_BY_CALL_HPP
#define RE_STD_UTILITY_MADE_BY_CALL_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace internal
{

    // made_by_call
    //   struct: a tag: the value is what a call gives, which is not moved.
    struct made_by_call
    {};

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_UTILITY_MADE_BY_CALL_HPP
