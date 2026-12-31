/*******************************************************************************
* re_std [ranges]                                                 sentinel_t.hpp
*
* sentinel_t alias template header:
*   Yields the sentinel type of a range: the return type of end()
* on an lvalue of the range type. For ranges where end() returns the
* iterator type (common case), sentinel_t and iterator_t coincide.
*
*   PORTABILITY:
*   Requires alias templates AND decltype. Available C++11+ only.
*
* HOW TO USE
* ----------
*   Include this header for re_std::sentinel_t, part of re_std's <ranges>.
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
* path:      /include/re_std/cpp/ranges/sentinel_t.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SENTINEL_T
    ----------
*/

#ifndef RE_STD_RANGES_SENTINEL_T_HPP
#define RE_STD_RANGES_SENTINEL_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../utility/declval.hpp"  // declval
#include "../iterator/end.hpp"     // end


namespace re_std
{


//==============================================================================
// 1.  SENTINEL_T
//==============================================================================

// sentinel_t
//   alias: the sentinel type of Range, deduced as the return type
// of re_std::end on an lvalue of Range.
// note: for legacy ranges (where end() returns the iterator type)
// sentinel_t<R> is the same as iterator_t<R>.
template<typename Range>
using sentinel_t = decltype(re_std::end(declval<Range&>()));

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_SENTINEL_T_HPP
