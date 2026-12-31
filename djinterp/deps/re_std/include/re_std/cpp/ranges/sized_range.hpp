/*******************************************************************************
* re_std [ranges]                                                sized_range.hpp
*
* sized_range concept-trait header:
*   Provides the C++20 sized_range concept as a SFINAE-detection
* trait. sized_range<T>::value is true iff range<T> AND re_std::size
* is well-formed when applied to an lvalue of type T.
*
*   PORTABILITY:
*   C++11+ (via range + decltype detection on re_std::size).
* C++14+ variable spelling sized_range_v<T>.
*
* HOW TO USE
* ----------
*   Include this header for re_std::sized_range and re_std::sized_range_v, part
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
* path:      /include/re_std/cpp/ranges/sized_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SIZED_RANGE
    -----------
2.  SIZED_RANGE_V
    -------------
*/

#ifndef RE_STD_RANGES_SIZED_RANGE_HPP
#define RE_STD_RANGES_SIZED_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if ( RE_STD_LANG_HAS_ALIAS_TEMPLATES && \
      RE_STD_LANG_IS_CPP11_OR_HIGHER )

#include "../type_traits/type_traits.hpp"  // false_type, void_t, true_type,
                                           // integral_constant
#include "../utility/declval.hpp"          // declval
#include "../iterator/size.hpp"            // size
#include "./range.hpp"                     // range


namespace re_std
{

namespace internal
{

// has_size
//   trait: SFINAE on re_std::size(declval<T&>()).
template<typename Type,
         typename = void>
struct has_size
    : false_type
{};

// has_size<Type>
//   struct: true where re_std::size can be called on a Type lvalue.
template<typename Type>
struct has_size<Type,
                void_t<decltype(re_std::size(declval<Type&>()))> >
    : true_type
{};

}  // internal


//==============================================================================
// 1.  SIZED_RANGE
//==============================================================================

// sized_range
//   trait: range whose ranges::size is well-formed. Matches the
// C++20 ranges::sized_range concept.
template<typename Type>
struct sized_range
    : integral_constant<bool,
                        range<Type>::value &&
                        internal::has_size<Type>::value>
{};


//==============================================================================
// 2.  SIZED_RANGE_V
//==============================================================================

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

template<typename Type>
RE_STD_CONSTEXPR bool sized_range_v = sized_range<Type>::value;

#endif

}  // re_std

#endif  // alias templates + C++11


#endif  // RE_STD_RANGES_SIZED_RANGE_HPP
