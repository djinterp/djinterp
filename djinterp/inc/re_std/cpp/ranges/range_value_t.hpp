/*******************************************************************************
* djinterp [re_std]                                            range_value_t.hpp
*
* range_value_t alias template header:
*   Yields the value type of a range: iter_value_t of its iterator. Used
* wherever an algorithm needs the element type of a range without going through
* the iterator type explicitly.
*
*   PORTABILITY:
*   Requires alias templates. Available C++11+ only.
*
* HOW TO USE
* ----------
*   Include this header for re_std::range_value_t, part of re_std's <ranges>.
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
* path:      /inc/re_std/cpp/ranges/range_value_t.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RANGE_VALUE_T
    -------------
*/

#ifndef RE_STD_RANGES_RANGE_VALUE_T_HPP
#define RE_STD_RANGES_RANGE_VALUE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../iterator/iter_value_t.hpp"  // iter_value_t
#include "./iterator_t.hpp"              // iterator_t


namespace re_std
{


//==============================================================================
// 1.  RANGE_VALUE_T
//==============================================================================

// range_value_t
//   alias: the value type of Range, as std's iter_value_t gives it for the
// range's iterator.
template<typename Range>
using range_value_t = iter_value_t<iterator_t<Range> >;

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_RANGE_VALUE_T_HPP
