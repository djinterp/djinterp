/*******************************************************************************
* re_std [ranges]                                        borrowed_iterator_t.hpp
*
* borrowed_iterator_t alias template header:
*   Yields iterator_t<Range> when Range is a borrowed_range (i.e.
* an lvalue range OR an rvalue range whose enable_borrowed_range is
* true), and the dangling sentinel type otherwise. Used by range
* algorithms to surface a dangling-iterator at compile time when the
* algorithm's source is an rvalue temporary that would invalidate
* its iterators on return.
*
*   PORTABILITY:
*   Requires alias templates, decltype, conditional. Available C++11+.
*
* HOW TO USE
* ----------
*   Include this header for re_std::borrowed_iterator_t, part of re_std's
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
* path:      /include/re_std/cpp/ranges/borrowed_iterator_t.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BORROWED_ITERATOR_T
    -------------------
*/

#ifndef RE_STD_RANGES_BORROWED_ITERATOR_T_HPP
#define RE_STD_RANGES_BORROWED_ITERATOR_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../type_traits/type_traits.hpp"  // conditional, is_reference,
                                           // remove_cv, remove_reference
#include "./iterator_t.hpp"                // iterator_t
#include "./dangling.hpp"                  // dangling
#include "./enable_borrowed_range.hpp"     // enable_borrowed_range


namespace re_std
{


//==============================================================================
// 1.  BORROWED_ITERATOR_T
//==============================================================================

// borrowed_iterator_t
//   alias: iterator_t<Range> when Range is an lvalue reference
// OR enable_borrowed_range is specialised true for the
// (cv-stripped, ref-stripped) value type; otherwise dangling.
// note: the lvalue-reference branch is detected via is_reference.
// The C++20 standard expresses this via the borrowed_range concept;
// re_std unfolds it manually.
template<typename Range>
using borrowed_iterator_t =
    typename conditional<
        ( (is_reference<Range>::value) ||
          (enable_borrowed_range<
               typename remove_cv<
                   typename remove_reference<Range>::type
               >::type
           >::value) ),
        iterator_t<typename remove_reference<Range>::type>,
        dangling
    >::type;

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_BORROWED_ITERATOR_T_HPP
