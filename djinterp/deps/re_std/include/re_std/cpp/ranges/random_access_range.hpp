/*******************************************************************************
* re_std [ranges]                                        random_access_range.hpp
*
* random_access_range concept-trait header:
*   Provides the C++20 random_access_range concept as a SFINAE-
* detection trait. random_access_range<T>::value is true iff range<T>
* AND the iterator says of itself that it is a random access iterator, or
* more; see input_range.hpp.
*
*   PORTABILITY:
*   C++11+. Variable spelling C++14+.
*
* HOW TO USE
* ----------
*   Include this header for re_std::random_access_range and
* re_std::random_access_range_v, part of re_std's <ranges>.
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
* path:      /include/re_std/cpp/ranges/random_access_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  RANDOM_ACCESS_RANGE
    -------------------
2.  RANDOM_ACCESS_RANGE_V
    ---------------------
*/

#ifndef RE_STD_RANGES_RANDOM_ACCESS_RANGE_HPP
#define RE_STD_RANGES_RANDOM_ACCESS_RANGE_HPP 1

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

// random_access_range_impl
//   struct: false: the answer where Type is not a range.
template<typename Type,
         bool IsRange = range<Type>::value>
struct random_access_range_impl
    : false_type
{};

// random_access_range_impl<Type, true>
//   struct: whether a range's iterator is of a kind that derives from
// random_access_iterator_tag.
template<typename Type>
struct random_access_range_impl<Type, true>
    : is_base_of<random_access_iterator_tag,
                 typename iterator_kind<iterator_t<Type> >::type>
{};

}  // internal


//==============================================================================
// 1.  RANDOM_ACCESS_RANGE
//==============================================================================

// random_access_range
//   struct: whether Type is a range whose iterator jumps in constant time, as
// C++20 std::ranges::random_access_range.
template<typename Type>
struct random_access_range
    : internal::random_access_range_impl<Type>
{};


//==============================================================================
// 2.  RANDOM_ACCESS_RANGE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename Type>
RE_STD_CONSTEXPR bool random_access_range_v = random_access_range<Type>::value;

#endif

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_RANDOM_ACCESS_RANGE_HPP
