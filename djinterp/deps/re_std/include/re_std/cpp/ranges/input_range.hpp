/*******************************************************************************
* re_std [ranges]                                                input_range.hpp
*
* input_range concept-trait header:
*   Provides the C++20 input_range concept as a SFINAE-detection
* trait. input_range<T>::value is true iff range<T> AND the
* iterator says of itself that it is an input iterator, or more: by its
* iterator_concept, where it names one, and otherwise by its category.
*
*   PORTABILITY:
*   C++11+. Variable spelling C++14+.
*
*   SIMPLIFICATION:
*   The C++20 input_range concept binds to the input_iterator concept,
* which checks more than what the iterator says (dereferenceable,
* equality_comparable, ...). Re_std approximates with that alone — a
* conservative check that accepts all well-formed
* input iterators but may also accept malformed types that nominally
* expose input_iterator_tag without satisfying the operational
* requirements. Sufficient for SFINAE constraint use; not a strict
* concept binding.
*
* HOW TO USE
* ----------
*   Include this header for re_std::input_range and re_std::input_range_v, part
* of re_std's <ranges>.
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
* path:      /include/re_std/cpp/ranges/input_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INPUT_RANGE
    -----------
2.  INPUT_RANGE_V
    -------------
*/

#ifndef RE_STD_RANGES_INPUT_RANGE_HPP
#define RE_STD_RANGES_INPUT_RANGE_HPP 1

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

// input_range_impl
//   trait: only instantiates the iterator-category check when
// Type already passes the range trait, avoiding a hard error on
// non-range inputs.
template<typename Type,
         bool IsRange = range<Type>::value>
struct input_range_impl
    : false_type
{};

// input_range_impl<Type, true>
//   struct: whether a range's iterator is of a kind that derives from
// input_iterator_tag.
template<typename Type>
struct input_range_impl<Type, true>
    : is_base_of<input_iterator_tag,
                 typename iterator_kind<iterator_t<Type> >::type>
{};

}  // internal


//==============================================================================
// 1.  INPUT_RANGE
//==============================================================================

// input_range
//   struct: whether Type is a range whose elements can be read, as C++20
// std::ranges::input_range.
template<typename Type>
struct input_range
    : internal::input_range_impl<Type>
{};


//==============================================================================
// 2.  INPUT_RANGE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename Type>
RE_STD_CONSTEXPR bool input_range_v = input_range<Type>::value;

#endif

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_INPUT_RANGE_HPP
