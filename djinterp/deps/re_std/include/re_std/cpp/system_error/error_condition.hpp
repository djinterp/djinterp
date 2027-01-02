/*******************************************************************************
* re_std [system_error]                                      error_condition.hpp
*
* the error_condition portable-condition type (re-export):
*   error_condition is the platform-independent counterpart of error_code,
*   also bound to the runtime category singletons, so re_std re-exports
*   std::error_condition (identity preserved). Comparison operators arrive
*   via ADL on the std operand type, exactly as for error_code.
*
* HOW TO USE
* ----------
*   Include this header for re_std::error_condition, part of re_std's
* <system_error>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/system_error/error_condition.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_SYSTEM_ERROR_CONDITION_HPP
#define RE_STD_SYSTEM_ERROR_CONDITION_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <system_error>  // error_condition


namespace re_std
{

    // error_condition
    //   class: identity-preserving re-export of std::error_condition.
    using ::std::error_condition;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_SYSTEM_ERROR_CONDITION_HPP
