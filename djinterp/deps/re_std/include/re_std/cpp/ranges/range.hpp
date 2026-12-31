/*******************************************************************************
* re_std [ranges]                                                      range.hpp
*
* range concept-trait header:
*   Provides the C++20 range concept as a SFINAE-detection trait.
* range<T>::value is true iff re_std::begin and re_std::end are both
* well-formed when applied to an lvalue of type T.
*
*   PORTABILITY:
*   - C++11+: real trait via void_t partial-spec SFINAE on the
*     already-shipped iterator_t / sentinel_t aliases.
*   - C++14+: variable-template alias range_v<T> is also defined.
*   - C++98/03: the underlying iterator_t/sentinel_t require alias
*     templates + decltype, so range itself is unavailable; the
*     header is empty on those tiers.
*
*   NAMING:
*   Matches the C++20 concept name std::ranges::range. On a future
* C++20-enabled re_std build the trait struct will be replaced by an
* actual `concept range = ...` declaration in the same name slot;
* until then user code should prefer the portable variable spelling
* range_v<T> (C++14+) over the trait form range<T>::value.
*
* HOW TO USE
* ----------
*   Include this header for re_std::range and re_std::range_v, part of re_std's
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
* path:      /include/re_std/cpp/ranges/range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  INTERNAL DETECTION
    ------------------
2.  RANGE (CONCEPT-TRAIT)
    ---------------------
3.  RANGE_V (VARIABLE TEMPLATE, C++14+)
    -----------------------------------
*/

#ifndef RE_STD_RANGES_RANGE_HPP
#define RE_STD_RANGES_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../type_traits/type_traits.hpp"  // false_type, void_t, true_type
#include "./iterator_t.hpp"                // iterator_t
#include "./sentinel_t.hpp"                // sentinel_t


namespace re_std
{


//==============================================================================
// 1.  INTERNAL DETECTION
//==============================================================================

namespace internal
{

// range_impl
//   trait: SFINAE-friendly inner. Specialised when the iterator_t /
// sentinel_t aliases are both well-formed for Type.
template<typename Type,
         typename = void>
struct range_impl
    : false_type
{};

// range_impl<Type>
//   struct: true where iterator_t<Type> and sentinel_t<Type> are both well
// formed.
template<typename Type>
struct range_impl<Type,
                  void_t<iterator_t<Type>,
                         sentinel_t<Type> > >
    : true_type
{};

}  // internal


//==============================================================================
// 2.  RANGE (CONCEPT-TRAIT)
//==============================================================================

// range
//   trait: true when re_std::begin and re_std::end are well-formed
// on lvalues of Type. Matches the C++20 ranges::range concept.
template<typename Type>
struct range
    : internal::range_impl<Type>
{};


//==============================================================================
// 3.  RANGE_V (VARIABLE TEMPLATE, C++14+)
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

// range_v
//   variable: portable spelling of range<Type>::value.
template<typename Type>
RE_STD_CONSTEXPR bool range_v = range<Type>::value;

#endif  // variable templates

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_RANGE_HPP
