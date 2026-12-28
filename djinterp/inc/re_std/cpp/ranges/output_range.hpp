/*******************************************************************************
* djinterp [re_std]                                             output_range.hpp
*
* output_range<T, V>:
*   Whether a V is written to a range's elements, by a class template with a
* value, which can be asked from C++11 on. The concept of this name, from C++20,
* is re_std::ranges::output_range.
*
* HOW TO USE
* ----------
*   Include this header for re_std::output_range and
* re_std::ranges::output_range, part of re_std's <ranges>.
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
* path:      /inc/re_std/cpp/ranges/output_range.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_OUTPUT_RANGE_HPP
#define RE_STD_RANGES_OUTPUT_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./range_checks.hpp"  // is_output_range, and the concept


namespace re_std
{

// output_range
//   trait: whether a Value is written to a Type's elements.
template<typename Type,
         typename Value>
struct output_range
    : internal::is_output_range<Type, Value>
{};

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

// output_range_v
//   constant: the same.
template<typename Type,
         typename Value>
RE_STD_CONSTEXPR bool output_range_v = output_range<Type, Value>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_OUTPUT_RANGE_HPP
