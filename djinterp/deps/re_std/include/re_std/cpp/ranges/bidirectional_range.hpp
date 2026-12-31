/*******************************************************************************
* re_std [ranges]                                        bidirectional_range.hpp
*
* bidirectional_range concept-trait header:
*   Provides the C++20 bidirectional_range concept as a SFINAE-
* detection trait. bidirectional_range<T>::value is true iff range<T>
* AND the iterator says of itself that it is a bidirectional iterator, or
* more; see input_range.hpp.
*
*   PORTABILITY:
*   C++11+. Variable spelling C++14+.
*
* HOW TO USE
* ----------
*   Include this header for re_std::bidirectional_range and
* re_std::bidirectional_range_v, part of re_std's <ranges>.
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
* path:      /include/re_std/cpp/ranges/bidirectional_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BIDIRECTIONAL_RANGE
    -------------------
2.  BIDIRECTIONAL_RANGE_V
    ---------------------
*/

#ifndef RE_STD_RANGES_BIDIRECTIONAL_RANGE_HPP
#define RE_STD_RANGES_BIDIRECTIONAL_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../type_traits/type_traits.hpp"   // false_type, is_base_of
#include "../iterator/iter_concept.hpp"     // iterator_kind
#include "./range.hpp"                      // range
#include "./iterator_t.hpp"                 // iterator_t


namespace re_std
{

namespace internal
{

// bidirectional_range_impl
//   struct: false: the answer where Type is not a range.
template<typename Type,
         bool IsRange = range<Type>::value>
struct bidirectional_range_impl
    : false_type
{};

// bidirectional_range_impl<Type, true>
//   struct: whether a range's iterator is of a kind that derives from
// bidirectional_iterator_tag.
template<typename Type>
struct bidirectional_range_impl<Type, true>
    : is_base_of<bidirectional_iterator_tag,
                 typename iterator_kind<iterator_t<Type> >::type>
{};

}  // internal


//==============================================================================
// 1.  BIDIRECTIONAL_RANGE
//==============================================================================

// bidirectional_range
//   struct: whether Type is a range whose iterator can step back, as C++20
// std::ranges::bidirectional_range.
template<typename Type>
struct bidirectional_range
    : internal::bidirectional_range_impl<Type>
{};


//==============================================================================
// 2.  BIDIRECTIONAL_RANGE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename Type>
RE_STD_CONSTEXPR bool bidirectional_range_v = bidirectional_range<Type>::value;

#endif

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_BIDIRECTIONAL_RANGE_HPP
