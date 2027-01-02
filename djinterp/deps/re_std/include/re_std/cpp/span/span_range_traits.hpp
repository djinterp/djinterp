/*******************************************************************************
* re_std [span]                                            span_range_traits.hpp
*
* forwarding header:
*   span's opt-in to the ranges customisation points -
* enable_borrowed_range<span<T, E>> and enable_view<span<T, E>>, both true
* - is defined once, in re_std/cpp/span/span_range_opt_in.hpp, whose banner
* explains why it is a header of its own. This file held a second copy,
* so a translation unit that included both redefined both
* specialisations; it now forwards to the single definition, and its
* path keeps working.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <span> at once: it
* includes each header of its folder, span/.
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
* path:      /include/re_std/cpp/span/span_range_traits.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_SPAN_RANGE_TRAITS_HPP
#define RE_STD_SPAN_RANGE_TRAITS_HPP 1

// re_std
#include "./span_range_opt_in.hpp"  // span's opt-in


#endif  // RE_STD_SPAN_RANGE_TRAITS_HPP
