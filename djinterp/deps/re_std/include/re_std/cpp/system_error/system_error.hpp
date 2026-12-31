/*******************************************************************************
* re_std [system_error]                                         system_error.hpp
*
* the system_error exception type (re-export):
*   system_error is the exception thrown for error_code-bearing failures;
*   it derives from std::runtime_error and carries an error_code. re_std
*   re-exports std::system_error so that catch (std::system_error&) catches
*   a re_std-thrown system_error and vice versa, and so it remains catchable
*   as re_std::runtime_error / re_std::exception.
*
* HOW TO USE
* ----------
*   Include this header for re_std::system_error, part of re_std's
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
* path:      /include/re_std/cpp/system_error/system_error.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_SYSTEM_ERROR_HPP
#define RE_STD_SYSTEM_ERROR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <system_error>  // system_error


namespace re_std
{

    // system_error
    //   class: identity-preserving re-export of std::system_error
    // (derives from runtime_error; carries an error_code).
    using ::std::system_error;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_SYSTEM_ERROR_HPP
