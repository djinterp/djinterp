/*******************************************************************************
* re_std [utility]                                                       cmp.hpp
*
* forwarding header:
*   The sign-safe integer comparisons - cmp_equal, cmp_not_equal,
* cmp_less, cmp_greater, cmp_less_equal, cmp_greater_equal and in_range -
* are defined once, in re_std/cpp/utility/intcmp.hpp, which utility.hpp
* includes. This file held a second implementation of the same seven
* functions, so a translation unit that included both redefined them; it
* now forwards to the single definition, and its path keeps working.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <utility> at once: it
* includes each header of its folder, utility/.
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
* path:      /include/re_std/cpp/utility/cmp.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.02
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_UTILITY_CMP_HPP
#define RE_STD_UTILITY_CMP_HPP 1

// re_std
#include "./intcmp.hpp"  // cmp_equal ... in_range


#endif  // RE_STD_UTILITY_CMP_HPP
