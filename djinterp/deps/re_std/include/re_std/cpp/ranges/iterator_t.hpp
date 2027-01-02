/*******************************************************************************
* re_std [ranges]                                                 iterator_t.hpp
*
* iterator_t alias template header:
*   Yields the iterator type of a range: the return type of begin()
* on an lvalue of the range type, after reference-stripping.
*
*   PORTABILITY:
*   Requires alias templates AND decltype. Available C++11+ only. The
* alias is unavailable on C++98/03; in that case use the range type's
* own ::iterator member typedef directly, or include
* <iterator/iterator_traits.hpp> and write iterator_traits<R::iterator>.
*
* HOW TO USE
* ----------
*   Include this header for re_std::iterator_t, part of re_std's <ranges>.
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
* path:      /include/re_std/cpp/ranges/iterator_t.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  ITERATOR_T
    ----------
*/

#ifndef RE_STD_RANGES_ITERATOR_T_HPP
#define RE_STD_RANGES_ITERATOR_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../utility/declval.hpp"  // declval
#include "../iterator/begin.hpp"   // begin


namespace re_std
{


//==============================================================================
// 1.  ITERATOR_T
//==============================================================================

// iterator_t
//   alias: the iterator type of Range, deduced as the return type
// of re_std::begin on an lvalue of Range. Matches C++20
// std::ranges::iterator_t.
// note: takes the begin of an lvalue (declval<Range&>()) rather
// than an rvalue, exactly as the standard prescribes.
template<typename Range>
using iterator_t = decltype(re_std::begin(declval<Range&>()));

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_ITERATOR_T_HPP
