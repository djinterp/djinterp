/*******************************************************************************
* djinterp [re_std]                                                view_base.hpp
*
* view_base:
*   What a type derives from to be a view: a range that is copied or moved in no
* time, whatever it looks at. view_interface says the same.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::view_base, part of re_std's
* <ranges>.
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
* path:      /inc/re_std/cpp/ranges/view_base.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_VIEW_BASE_HPP
#define RE_STD_RANGES_VIEW_BASE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace ranges
{

    // view_base
    //   struct: nothing but its name.
    struct view_base
    {};

}  // ranges

using ranges::view_base;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_VIEW_BASE_HPP
