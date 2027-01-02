/*******************************************************************************
* re_std [system_error]                                     generic_category.hpp
*
* the generic_category() accessor (re-export):
*   returns the reference to the program-wide generic_category singleton
*   (the category for errc / portable conditions). The singleton is a
*   runtime-provided object compared by address, so re_std re-exports
*   std::generic_category to preserve that one true identity.
*
* HOW TO USE
* ----------
*   Include this header for re_std::generic_category, part of re_std's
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
* path:      /include/re_std/cpp/system_error/generic_category.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.05
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_SYSTEM_ERROR_GENERIC_CATEGORY_HPP
#define RE_STD_SYSTEM_ERROR_GENERIC_CATEGORY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// std
#include <system_error>  // generic_category


namespace re_std
{

    // generic_category
    //   function: re-export of std::generic_category (singleton accessor).
    using ::std::generic_category;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_SYSTEM_ERROR_GENERIC_CATEGORY_HPP
