/*******************************************************************************
* djinterp [re_std]                                 range_rvalue_reference_t.hpp
*
* range_rvalue_reference_t:
*   The type of what a range's iterators give to be moved from:
* iter_rvalue_reference_t of its iterators.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::range_rvalue_reference_t, part of
* re_std's <ranges>; it needs C++11 or later.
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
* path:      /inc/re_std/cpp/ranges/range_rvalue_reference_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_RANGE_RVALUE_REFERENCE_T_HPP
#define RE_STD_RANGES_RANGE_RVALUE_REFERENCE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../iterator/iter_move.hpp"  // iter_rvalue_reference_t
#include "./iterator_t.hpp"           // iterator_t


namespace re_std
{

namespace ranges
{

    // range_rvalue_reference_t
    //   type: that.
    template<typename Range>
    using range_rvalue_reference_t =
        iter_rvalue_reference_t<iterator_t<Range> >;

}  // ranges

using ranges::range_rvalue_reference_t;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_RANGE_RVALUE_REFERENCE_T_HPP
