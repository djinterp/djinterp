/*******************************************************************************
* djinterp [re_std]                                            subrange_kind.hpp
*
* subrange_kind:
*   Whether a subrange knows how many elements it has.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::subrange_kind, part of re_std's
* <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/subrange_kind.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_SUBRANGE_KIND_HPP
#define RE_STD_RANGES_SUBRANGE_KIND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace ranges
{

    // subrange_kind
    //   enum: whether the size is known.
    enum class subrange_kind : bool
    {
        unsized,
        sized
    };

}  // ranges

using ranges::subrange_kind;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_SUBRANGE_KIND_HPP
