/*******************************************************************************
* djinterp [re_std]                                              input_range.hpp
*
* input_range<T>:
*   Whether a type is a range that is read, by a class template with a
* value, which can be asked from C++11 on. The concept of this name, from C++20,
* is re_std::ranges::input_range.
*
* HOW TO USE
* ----------
*   Include this header for re_std::input_range and re_std::ranges::input_range,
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
* path:      /inc/re_std/cpp/ranges/input_range.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_INPUT_RANGE_HPP
#define RE_STD_RANGES_INPUT_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./range_checks.hpp"  // is_input_range, and the concept


namespace re_std
{

// input_range
//   trait: whether a type is a range that is read.
template<typename Type>
struct input_range
    : internal::is_input_range<Type>
{};

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

// input_range_v
//   constant: the same.
template<typename Type>
RE_STD_CONSTEXPR bool input_range_v = input_range<Type>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_INPUT_RANGE_HPP
