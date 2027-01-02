/*******************************************************************************
* djinterp [re_std]                                            forward_range.hpp
*
* forward_range<T>:
*   Whether a type is a range that is read more than once, by a class template
* with a value, which can be asked from C++11 on. The concept of this name, from
* C++20, is re_std::ranges::forward_range.
*
* HOW TO USE
* ----------
*   Include this header for re_std::forward_range and
* re_std::ranges::forward_range, part of re_std's <ranges>.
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
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.10
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_FORWARD_RANGE_HPP
#define RE_STD_RANGES_FORWARD_RANGE_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./range_checks.hpp"  // is_forward_range, and the concept


namespace re_std
{

// forward_range
//   trait: whether a type is a range that is read more than once.
template<typename Type>
struct forward_range
    : internal::is_forward_range<Type>
{};

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

// forward_range_v
//   constant: the same.
template<typename Type>
RE_STD_CONSTEXPR bool forward_range_v = forward_range<Type>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_FORWARD_RANGE_HPP
