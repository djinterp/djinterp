/*******************************************************************************
* re_std [ranges]                                             constant_range.hpp
*
* constant_range header:
*   Provides the C++23 constant_range concept as a SFINAE trait.
* A constant_range is an input_range whose reference type is the
* same as its const-projected reference type — i.e. its elements
* are already exposed as const, so as_const_view over it is a
* no-op semantically.
*
*   C++23 spec: constant_range<R> = input_range<R> AND
*               same_as<range_reference_t<R>, range_const_reference_t<R>>.
*
*   PORTABILITY:
*   - C++11+; depends on input_range, range_reference_t and
*     range_const_reference_t.
*
* HOW TO USE
* ----------
*   Include this header for re_std::constant_range and re_std::constant_range_v,
* part of re_std's <ranges>; it needs C++11 or later.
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
* path:      /include/re_std/cpp/ranges/constant_range.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_RANGES_CONSTANT_RANGE_HPP
#define RE_STD_RANGES_CONSTANT_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#include "../type_traits/type_traits.hpp"  // false_type, enable_if, is_same,
                                           // true_type
#include "./input_range.hpp"               // input_range
#include "./range_reference_t.hpp"         // range_reference_t
#include "./range_const_reference_t.hpp"   // range_const_reference_t


namespace re_std
{

// constant_range<R>
//   trait: true iff R is an input_range AND its reference type
// already equals its const-projected reference type.
template<typename R,
         typename = void>
struct constant_range : false_type
{};

// constant_range<R>
//   struct: true where R is an input range whose reference type is its const
// reference type: its elements cannot be written through it.
template<typename R>
struct constant_range<
    R,
    typename enable_if<
        ( (input_range<R>::value) &&
          (is_same<
               range_reference_t<R>,
               range_const_reference_t<R>
           >::value) ),
        void
    >::type
> : true_type
{};

#if RE_STD_LANG_IS_CPP14_OR_HIGHER
template<typename R>
RE_STD_CONSTEXPR bool constant_range_v = constant_range<R>::value;
#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_CONSTANT_RANGE_HPP
