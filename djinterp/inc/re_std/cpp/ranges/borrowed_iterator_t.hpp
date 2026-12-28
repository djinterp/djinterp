/*******************************************************************************
* djinterp [re_std]                                      borrowed_iterator_t.hpp
*
* borrowed_iterator_t:
*   The type of an iterator of a range where that outlives the call that it was
* given to, and dangling where not.
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::borrowed_iterator_t, part of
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
* path:      /inc/re_std/cpp/ranges/borrowed_iterator_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_BORROWED_ITERATOR_T_HPP
#define RE_STD_RANGES_BORROWED_ITERATOR_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../type_traits/type_traits.hpp"  // enable_if, is_...
#include "./dangling.hpp"                  // dangling
#include "./iterator_t.hpp"                // iterator_t
#include "./range_checks.hpp"              // is_range and its kin


namespace re_std
{

namespace internal
{

    // borrowed_iterator_t_of
    //   trait: an iterator of a range, of one that outlives the call.
    template<typename Range,
             bool     IsBorrowed = is_borrowed_range<Range>::value>
    struct borrowed_iterator_t_of
    {
        // type
        //   type: that.
        typedef ranges::iterator_t<Range> type;
    };

    // borrowed_iterator_t_of<Range, false>
    //   trait: dangling, of any other range.
    template<typename Range>
    struct borrowed_iterator_t_of<Range, false>
        : enable_if<is_range<Range>::value, ranges::dangling>
    {};

}  // internal

namespace ranges
{

    // borrowed_iterator_t
    //   type: an iterator of a range, or dangling.
    template<typename Range>
    using borrowed_iterator_t =
        typename re_std::internal::borrowed_iterator_t_of<Range>::type;

}  // ranges

using ranges::borrowed_iterator_t;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_BORROWED_ITERATOR_T_HPP
