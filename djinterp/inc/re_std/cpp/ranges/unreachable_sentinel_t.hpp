/*******************************************************************************
* djinterp [re_std]                                   unreachable_sentinel_t.hpp
*
* forwarding header:
*   unreachable_sentinel_t is defined once, in
* iterator/unreachable_sentinel.hpp, with the rest of <iterator>, where std
* declares it. This header was its first place, and its path keeps working.
*
* HOW TO USE
* ----------
*   Include this header for re_std::unreachable_sentinel_t and
* re_std::unreachable_sentinel; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/unreachable_sentinel_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef RE_STD_RANGES_UNREACHABLE_SENTINEL_T_HPP
#define RE_STD_RANGES_UNREACHABLE_SENTINEL_T_HPP 1

// re_std
#include "../iterator/unreachable_sentinel.hpp"  // unreachable_sentinel_t


#endif  // RE_STD_RANGES_UNREACHABLE_SENTINEL_T_HPP
