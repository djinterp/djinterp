/*******************************************************************************
* djinterp [re_std]                                         const_iterator_t.hpp
*
* const_iterator_t:
*   The type of the iterator that ranges::cbegin gives of a range
* (C++23).
*
* HOW TO USE
* ----------
*   Include this header for re_std::ranges::const_iterator_t, part of re_std's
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
* path:      /inc/re_std/cpp/ranges/const_iterator_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_CONST_ITERATOR_T_HPP
#define RE_STD_RANGES_CONST_ITERATOR_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../utility/declval.hpp"     // declval
#include "./ranges_const_access.hpp"  // ranges::cbegin, cend


namespace re_std
{

namespace ranges
{

    // const_iterator_t
    //   type: the type of the iterator that ranges::cbegin gives of a range.
    template<typename Range>
    using const_iterator_t = decltype(
        ranges::cbegin(re_std::declval<Range&>()));

}  // ranges

using ranges::const_iterator_t;

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CONST_ITERATOR_T_HPP
