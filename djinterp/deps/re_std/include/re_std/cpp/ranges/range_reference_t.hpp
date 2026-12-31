/*******************************************************************************
* re_std [ranges]                                          range_reference_t.hpp
*
* range_reference_t alias template header:
*   Yields the reference type of a range — the type of *it for an
* iterator of that range, which need not name it: one of C++20 that can be read
* once has no iterator_traits.
*
*   PORTABILITY:
*   Requires alias templates. Available C++11+ only.
*
* HOW TO USE
* ----------
*   Include this header for re_std::range_reference_t, part of re_std's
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
* path:      /include/re_std/cpp/ranges/range_reference_t.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RANGE_REFERENCE_T
    -----------------
*/

#ifndef RE_STD_RANGES_RANGE_REFERENCE_T_HPP
#define RE_STD_RANGES_RANGE_REFERENCE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../utility/declval.hpp"  // declval
#include "./iterator_t.hpp"        // iterator_t


namespace re_std
{


//==============================================================================
// 1.  RANGE_REFERENCE_T
//==============================================================================

// range_reference_t
//   alias: the reference type of Range — the type yielded by
// dereferencing an iterator, as std's iter_reference_t<iterator_t<Range>>
// has it.
template<typename Range>
using range_reference_t = decltype(*re_std::declval<iterator_t<Range>&>());

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_RANGE_REFERENCE_T_HPP
