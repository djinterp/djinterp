/*******************************************************************************
* djinterp [re_std]                                                     view.hpp
*
* view<T>:
*   Whether a type is a view, by a class template with a
* value, which can be asked from C++11 on. The concept of this name, from C++20,
* is re_std::ranges::view.
*
* HOW TO USE
* ----------
*   Include this header for re_std::view and re_std::ranges::view, part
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
* path:      /inc/re_std/cpp/ranges/view.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.11
*                                                            revised: 2026.12.27
*******************************************************************************/

#ifndef RE_STD_RANGES_VIEW_HPP
#define RE_STD_RANGES_VIEW_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./range_checks.hpp"  // is_view, and the concept


namespace re_std
{

// view
//   trait: whether a type is a view.
template<typename Type>
struct view
    : internal::is_view<Type>
{};

#if RE_STD_LANG_HAS_VARIABLE_TEMPLATES

// view_v
//   constant: the same.
template<typename Type>
RE_STD_CONSTEXPR bool view_v = view<Type>::value;

#endif

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_RANGES_VIEW_HPP
