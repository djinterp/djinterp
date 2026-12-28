/*******************************************************************************
* djinterp [re_std]                                             range_size_t.hpp
*
* range_size_t:
*   The type of a range's size: what ranges::size gives.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::range_size_t, part of re_std's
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
* path:      /inc/re_std/cpp/ranges/range_size_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_RANGE_SIZE_T_HPP
#define RE_STD_RANGES_RANGE_SIZE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../utility/declval.hpp"  // declval
#include "./ranges_access.hpp"     // ranges::begin, end, size


namespace re_std
{

namespace ranges
{

    // range_size_t
    //   type: the size's.
    template<typename Range>
    using range_size_t = decltype(ranges::size(re_std::declval<Range&>()));

}  // ranges

using ranges::range_size_t;

namespace internal
{

    // range_hint_t
    //   type: that of about how many elements a range has.
    template<typename Range>
    using range_hint_t = decltype(ranges::reserve_hint(
        re_std::declval<Range&>()));

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_SIZE_T_HPP
