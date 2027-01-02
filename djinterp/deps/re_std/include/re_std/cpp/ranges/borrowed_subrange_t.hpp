/*******************************************************************************
* re_std [ranges]                                        borrowed_subrange_t.hpp
*
* borrowed_subrange_t alias template header:
*   Yields subrange<iterator_t<Range>> when Range is a
* borrowed_range, and dangling otherwise. The companion of
* borrowed_iterator_t for algorithms that return a subrange rather
* than a single iterator.
*
*   PORTABILITY:
*   Requires alias templates, decltype, conditional. Available C++11+.
*
* HOW TO USE
* ----------
*   Include this header for re_std::borrowed_subrange_t, part of re_std's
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
* path:      /include/re_std/cpp/ranges/borrowed_subrange_t.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BORROWED_SUBRANGE_T
    -------------------
*/

#ifndef RE_STD_RANGES_BORROWED_SUBRANGE_T_HPP
#define RE_STD_RANGES_BORROWED_SUBRANGE_T_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../type_traits/type_traits.hpp"  // conditional, is_reference,
                                           // remove_cv, remove_reference
#include "./iterator_t.hpp"                // iterator_t
#include "./dangling.hpp"                  // dangling
#include "./subrange.hpp"                  // subrange, enable_borrowed_range
#include "./enable_borrowed_range.hpp"     // enable_borrowed_range


namespace re_std
{


//==============================================================================
// 1.  BORROWED_SUBRANGE_T
//==============================================================================

// borrowed_subrange_t
//   alias: subrange<iterator_t<Range>> when Range is an lvalue
// reference OR enable_borrowed_range is true for the (cv- and
// ref-stripped) value type; dangling otherwise.
template<typename Range>
using borrowed_subrange_t =
    typename conditional<
        ( (is_reference<Range>::value) ||
          (enable_borrowed_range<
               typename remove_cv<
                   typename remove_reference<Range>::type
               >::type
           >::value) ),
        subrange<iterator_t<typename remove_reference<Range>::type> >,
        dangling
    >::type;

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_BORROWED_SUBRANGE_T_HPP
