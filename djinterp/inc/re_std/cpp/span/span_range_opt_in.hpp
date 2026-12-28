/*******************************************************************************
* djinterp [re_std]                                        span_range_opt_in.hpp
*
* forwarding header:
*   That a span is a view, and that its iterators outlive it, is known to
* re_std's ranges by themselves: ranges/known_views.hpp says so. This header
* brings span and the two questions, and its path keeps working.
*
* HOW TO USE
* ----------
*   Include this header for re_std::enable_borrowed_range and
* re_std::enable_view, part of re_std's <span>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/span/span_range_opt_in.hpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_SPAN_RANGE_OPT_IN_HPP
#define RE_STD_SPAN_RANGE_OPT_IN_HPP 1

// re_std
#include "../ranges/enable_borrowed_range.hpp"  // enable_borrowed_range
#include "../ranges/enable_view.hpp"            // enable_view
#include "./span.hpp"                           // span


#endif  // RE_STD_SPAN_RANGE_OPT_IN_HPP
