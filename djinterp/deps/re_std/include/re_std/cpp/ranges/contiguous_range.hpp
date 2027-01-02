/*******************************************************************************
* re_std [ranges]                                           contiguous_range.hpp
*
* contiguous_range concept-trait header:
*   Provides the C++20 contiguous_range concept as a SFINAE-detection
* trait. contiguous_range<T>::value is true iff range<T> AND the
* iterator says of itself that it is a contiguous iterator.
*
*   PORTABILITY:
*   - Requires contiguous_iterator_tag which is shipped C++20+ in
*     re_std's <iterator>. The trait itself is therefore gated on
*     C++20+ language tier; below C++20 the header is empty.
*   - Variable spelling C++14+ (which combined with the C++20 gate
*     means: only ever present on C++20+).
*
*   WHAT AN ITERATOR SAYS OF ITSELF:
*   Its iterator_concept, as those of std's containers have one on C++20; a raw
* pointer is one too.
*
* HOW TO USE
* ----------
*   Include this header for re_std::contiguous_range and
* re_std::contiguous_range_v, part of re_std's <ranges>; it needs C++20 or
* later.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/ranges/contiguous_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CONTIGUOUS_RANGE
    ----------------
2.  CONTIGUOUS_RANGE_V
    ------------------
*/

#ifndef RE_STD_RANGES_CONTIGUOUS_RANGE_HPP
#define RE_STD_RANGES_CONTIGUOUS_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

#include "../type_traits/type_traits.hpp"   // false_type, is_base_of
#include "../iterator/iter_concept.hpp"     // iterator_kind
#include "./range.hpp"                      // range
#include "./iterator_t.hpp"                 // iterator_t


namespace re_std
{

namespace internal
{

// contiguous_range_impl
//   struct: false: the answer where Type is not a range.
template<typename Type,
         bool IsRange = range<Type>::value>
struct contiguous_range_impl
    : false_type
{};

// contiguous_range_impl<Type, true>
//   struct: whether a range's iterator is of a kind that derives from
// contiguous_iterator_tag.
template<typename Type>
struct contiguous_range_impl<Type, true>
    : is_base_of<contiguous_iterator_tag,
                 typename iterator_kind<iterator_t<Type> >::type>
{};

}  // internal


//==============================================================================
// 1.  CONTIGUOUS_RANGE
//==============================================================================

// contiguous_range
//   struct: whether Type is a range whose elements are contiguous in memory, as
// C++20 std::ranges::contiguous_range.
template<typename Type>
struct contiguous_range
    : internal::contiguous_range_impl<Type>
{};


//==============================================================================
// 2.  CONTIGUOUS_RANGE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename Type>
RE_STD_CONSTEXPR bool contiguous_range_v = contiguous_range<Type>::value;

#endif

}  // re_std

#endif  // C++20+


#endif  // RE_STD_RANGES_CONTIGUOUS_RANGE_HPP
