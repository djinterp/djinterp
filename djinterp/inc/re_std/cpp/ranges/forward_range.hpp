/*******************************************************************************
* djinterp [re_std]                                            forward_range.hpp
*
* forward_range concept-trait header:
*   Provides the C++20 forward_range concept as a SFINAE-detection
* trait. forward_range<T>::value is true iff range<T> AND the
* iterator type's iterator_category derives from forward_iterator_tag.
*
*   PORTABILITY:
*   C++11+. Variable spelling C++14+.
*
*   SIMPLIFICATION:
*   See input_range.hpp — the same iterator_category-based check
* is used here, accepting iterator types that may not formally model
* the C++20 forward_iterator concept beyond category derivation.
*
* HOW TO USE
* ----------
*   Include this header for re_std::forward_range and re_std::forward_range_v,
* part of re_std's <ranges>.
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
* path:      /inc/re_std/cpp/ranges/forward_range.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  FORWARD_RANGE
    -------------
2.  FORWARD_RANGE_V
    ---------------
*/

#ifndef RE_STD_RANGES_FORWARD_RANGE_HPP
#define RE_STD_RANGES_FORWARD_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES &&                               \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../type_traits/type_traits.hpp"   // false_type, is_base_of
#include "../iterator/iterator_traits.hpp"  // iterator_traits
#include "./range.hpp"                      // range
#include "./iterator_t.hpp"                 // iterator_t


namespace re_std
{

namespace internal
{

// forward_range_helper
//   struct: false: the answer where Type is not a range.
template<typename Type,
         bool     IsRange = range<Type>::value>
struct forward_range_helper
    : false_type
{};

// forward_range_helper<Type, true>
//   struct: whether a range's iterator category derives from
// forward_iterator_tag.
template<typename Type>
struct forward_range_helper<Type, true>
    : is_base_of<forward_iterator_tag,
                 typename iterator_traits<iterator_t<Type> >::iterator_category>
{};

}  // internal


//==============================================================================
// 1.  FORWARD_RANGE
//==============================================================================

// forward_range
//   struct: whether Type is a range that can be walked more than once, as C++20
// std::ranges::forward_range.
template<typename Type>
struct forward_range
    : internal::forward_range_helper<Type>
{};


//==============================================================================
// 2.  FORWARD_RANGE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename Type>
RE_STD_CONSTEXPR bool forward_range_v = forward_range<Type>::value;

#endif

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_FORWARD_RANGE_HPP
